/**
 * @file tests/unit/platform/linux/test_audio_reconnect.cpp
 * @brief Nova's PulseAudio/PipeWire control surviving a sound-server restart.
 *
 * Runs a private PipeWire + pipewire-pulse in a fresh temp runtime directory (never the
 * desktop's sound server) and restarts it under a live audio control. Skipped when the
 * binaries are not installed.
 */
#ifdef __linux__

  // standard includes
  #include <chrono>
  #include <csignal>
  #include <cstdio>
  #include <cstdlib>
  #include <filesystem>
  #include <future>
  #include <memory>
  #include <optional>
  #include <string>
  #include <thread>

  // platform includes
  #include <fcntl.h>
  #include <sys/wait.h>
  #include <unistd.h>

  // local includes
  #include "../../../tests_common.h"

namespace fs = std::filesystem;
using namespace std::literals;

namespace {
  /**
   * @brief A throwaway PipeWire daemon with its PulseAudio server, in its own runtime dir.
   */
  class private_pipewire_t {
  public:
    explicit private_pipewire_t(fs::path dir):
        dir_ {std::move(dir)} {}

    ~private_pipewire_t() {
      stop();
    }

    bool start() {
      pw_ = spawn("pipewire");
      pulse_ = spawn("pipewire-pulse");
      for (int i = 0; i < 100; ++i) {
        if (fs::exists(socket())) {
          return true;
        }
        std::this_thread::sleep_for(50ms);
      }
      return false;
    }

    void stop() {
      for (pid_t *pid : {&pulse_, &pw_}) {
        if (*pid > 0) {
          kill(*pid, SIGKILL);  // a crash or restart: no goodbye to the clients
          waitpid(*pid, nullptr, 0);
          *pid = -1;
        }
      }
      std::error_code ec;
      fs::remove(socket(), ec);
    }

    fs::path socket() const {
      return dir_ / "pulse" / "native";
    }

    /**
     * @brief Whether a node with this name shows up in the private instance within 2 s.
     */
    bool has_node(const std::string &name) const {
      for (int i = 0; i < 20; ++i) {
        if (list_nodes().find('"' + name + '"') != std::string::npos) {
          return true;
        }
        std::this_thread::sleep_for(100ms);
      }
      return false;
    }

  private:
    std::string list_nodes() const {
      const auto cmd = "PIPEWIRE_RUNTIME_DIR='" + dir_.string() + "' pw-cli ls Node 2>/dev/null";
      FILE *pipe = popen(cmd.c_str(), "r");
      std::string out;
      char buf[512];
      while (pipe && fgets(buf, sizeof(buf), pipe)) {
        out += buf;
      }
      if (pipe) {
        pclose(pipe);
      }
      return out;
    }

    pid_t spawn(const char *program) const {
      const pid_t pid = fork();
      if (pid == 0) {
        setenv("XDG_RUNTIME_DIR", dir_.c_str(), 1);
        setenv("PIPEWIRE_RUNTIME_DIR", dir_.c_str(), 1);
        unsetenv("DBUS_SESSION_BUS_ADDRESS");
        const int null = open("/dev/null", O_RDWR);
        dup2(null, 1);
        dup2(null, 2);
        execlp(program, program, nullptr);
        _exit(127);
      }
      return pid;
    }

    fs::path dir_;
    pid_t pw_ = -1;
    pid_t pulse_ = -1;
  };

  /**
   * @brief Run f on its own thread and give up after a timeout instead of hanging the suite.
   */
  template<class F>
  auto within(std::chrono::seconds timeout, F f) -> std::optional<decltype(f())> {
    auto task = std::make_shared<std::packaged_task<decltype(f())()>>(std::move(f));
    auto result = task->get_future();
    std::thread {[task]() {
      (*task)();
    }}.detach();
    if (result.wait_for(timeout) != std::future_status::ready) {
      return std::nullopt;
    }
    return result.get();
  }

  class AudioReconnectTest: public ::testing::Test {
  protected:
    void SetUp() override {
      if (std::system("command -v pipewire >/dev/null && command -v pipewire-pulse >/dev/null && command -v pw-cli >/dev/null") != 0) {
        GTEST_SKIP() << "pipewire, pipewire-pulse or pw-cli not installed";
      }
      std::string tmpl = (fs::temp_directory_path() / "nova-audio-reconnect-XXXXXX").string();
      ASSERT_NE(mkdtemp(tmpl.data()), nullptr);
      dir = tmpl;
      // Only ever talk to the private instance.
      setenv("PULSE_SERVER", ("unix:" + (dir / "pulse" / "native").string()).c_str(), 1);
      setenv("PIPEWIRE_RUNTIME_DIR", dir.c_str(), 1);
      server = std::make_unique<private_pipewire_t>(dir);
      ASSERT_TRUE(server->start()) << "private PipeWire didn't come up";
    }

    void TearDown() override {
      server.reset();
      unsetenv("PULSE_SERVER");
      unsetenv("PIPEWIRE_RUNTIME_DIR");
      std::error_code ec;
      fs::remove_all(dir, ec);
    }

    /**
     * @brief Destroy the control, failing (and leaking it) when that hangs.
     */
    void destroy(std::unique_ptr<platf::audio_control_t> &control) {
      auto *raw = control.release();
      EXPECT_TRUE(within(10s, [raw]() {
                    delete raw;
                    return true;
                  }))
        << "destroying the audio control hung";
    }

    fs::path dir;
    std::unique_ptr<private_pipewire_t> server;
  };
}  // namespace

TEST_F(AudioReconnectTest, ControlReconnectsAndRecreatesTheSinksAfterARestart) {
  auto control = platf::audio_control();
  ASSERT_TRUE(control);
  auto sink = control->sink_info();
  ASSERT_TRUE(sink && sink->null);

  server->stop();
  auto *raw = control.get();
  const auto dead = within(10s, [raw]() {
    return raw->sink_info().has_value();
  });
  ASSERT_TRUE(dead.has_value()) << "sink_info() hung on a dead sound server";
  EXPECT_FALSE(*dead);

  ASSERT_TRUE(server->start());
  const auto again = within(10s, [raw]() {
    auto info = raw->sink_info();
    return info && info->null;
  });
  ASSERT_TRUE(again.has_value()) << "sink_info() hung after the restart";
  EXPECT_TRUE(*again) << "the control reconnects and recreates Nova's virtual sinks";
  EXPECT_TRUE(server->has_node("sink-sunshine-stereo"));

  destroy(control);
}

TEST_F(AudioReconnectTest, DestroyingTheControlOnADeadServerDoesNotHang) {
  auto control = platf::audio_control();
  ASSERT_TRUE(control);
  ASSERT_TRUE(control->sink_info());
  server->stop();
  std::this_thread::sleep_for(200ms);
  destroy(control);
}

TEST_F(AudioReconnectTest, CaptureAsksForReinitWhenTheServerGoes) {
  auto control = platf::audio_control();
  ASSERT_TRUE(control);
  ASSERT_TRUE(control->sink_info());
  control->set_capture_sink("sink-sunshine-stereo");
  std::shared_ptr<platf::mic_t> mic = control->microphone(platf::speaker::map_stereo.data(), 2, 48000, 240, false, false);
  ASSERT_TRUE(mic);

  auto result = std::async(std::launch::async, [mic]() {
    std::vector<float> buffer(480);
    platf::capture_e status;
    do {
      status = mic->sample(buffer);
    } while (status == platf::capture_e::ok || status == platf::capture_e::timeout);
    return status;
  });
  std::this_thread::sleep_for(300ms);
  server->stop();
  ASSERT_EQ(result.wait_for(10s), std::future_status::ready) << "capture kept blocking on a dead server";
  EXPECT_EQ(result.get(), platf::capture_e::reinit) << "the capture loop rebuilds the microphone instead of dropping audio";

  ASSERT_TRUE(server->start());
  const auto again = within(10s, [raw = control.get()]() {
    return raw->microphone(platf::speaker::map_stereo.data(), 2, 48000, 240, false, false) != nullptr;
  });
  ASSERT_TRUE(again.has_value()) << "microphone() hung after the restart";
  EXPECT_TRUE(*again);
  mic.reset();
  destroy(control);
}

TEST_F(AudioReconnectTest, RemoteMicSourceComesBackAfterARestart) {
  auto control = platf::audio_control();
  ASSERT_TRUE(control);
  const char packet[] = {0x08};  // any datagram makes the source exist; decoding is not under test
  control->write_mic_data(packet, sizeof(packet), 0);
  ASSERT_TRUE(server->has_node("nova-mic"));

  server->stop();
  std::this_thread::sleep_for(300ms);
  ASSERT_TRUE(server->start());
  for (int i = 1; i <= 5; ++i) {
    control->write_mic_data(packet, sizeof(packet), static_cast<std::uint16_t>(i));
    std::this_thread::sleep_for(100ms);
  }
  EXPECT_TRUE(server->has_node("nova-mic")) << "the Nova Mic source is recreated on the new server";
  destroy(control);
}

#endif
