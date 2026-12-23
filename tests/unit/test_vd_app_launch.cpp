/**
 * @file tests/unit/test_vd_app_launch.cpp
 * @brief Tests for launching single-instance apps on a virtual display (own profile, private D-Bus).
 */
// test includes
#include "../tests_common.h"

// standard includes
#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <thread>

#ifndef _WIN32
  #include <cstdlib>
  #include <sys/socket.h>
  #include <sys/un.h>
  #include <sys/wait.h>
  #include <unistd.h>
#endif

// local includes
#include <src/vd_app_launch.h>

using namespace std::chrono_literals;
using vd_app_launch::kind_e;
namespace fs = std::filesystem;

namespace {
  const fs::path config_dir {"/home/ayush/.config/nova-host"};
  const fs::path home {"/home/ayush"};

  bool no_electron(const std::string &) {
    return false;
  }

  std::string adapt(const std::string &cmd) {
    return vd_app_launch::adapt(cmd, config_dir, home, no_electron).cmd;
  }
}  // namespace

TEST(VdAppLaunch, ChromeGetsTheVirtualDesktopBrowserProfile) {
  // The owner's Library entry. With DISPLAY=:20 alone, Chrome handed the window to the copy on :0.
  const auto a = vd_app_launch::adapt("google-chrome-stable --start-maximized", config_dir, home, no_electron);
  EXPECT_EQ(a.kind, kind_e::chromium);
  EXPECT_TRUE(a.changed());
  EXPECT_EQ(a.cmd, "google-chrome-stable --user-data-dir=/home/ayush/.config/nova-host/virtual-display-browser --no-first-run --start-maximized");
  EXPECT_EQ(a.profile, config_dir / "virtual-display-browser") << "the same profile as nova-vd-session's browser: sign in once";
}

TEST(VdAppLaunch, EveryChromiumBrowserGetsAProfileOfItsFamily) {
  EXPECT_EQ(adapt("/usr/bin/google-chrome https://example.com"),
            "/usr/bin/google-chrome --user-data-dir=/home/ayush/.config/nova-host/virtual-display-browser --no-first-run https://example.com");
  EXPECT_EQ(adapt("chromium"), "chromium --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/chromium --no-first-run");
  EXPECT_EQ(adapt("chromium-browser"), "chromium-browser --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/chromium --no-first-run");
  EXPECT_EQ(adapt("brave-browser"), "brave-browser --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/brave --no-first-run");
  EXPECT_EQ(adapt("microsoft-edge-stable"), "microsoft-edge-stable --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/microsoft-edge --no-first-run");
  EXPECT_EQ(adapt("vivaldi-stable"), "vivaldi-stable --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/vivaldi --no-first-run");
  EXPECT_EQ(adapt("opera"), "opera --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/opera --no-first-run");
}

TEST(VdAppLaunch, ElectronAppsGetAProfileOfTheirOwn) {
  EXPECT_EQ(adapt("code --new-window"), "code --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/code --new-window");
  EXPECT_EQ(adapt("discord"), "discord --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/discord");
  EXPECT_EQ(adapt("/usr/bin/slack -u"), "/usr/bin/slack --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/slack -u");
  // An Electron app Nova doesn't know by name is found by its files.
  const auto a = vd_app_launch::adapt("/opt/SomeApp/someapp", config_dir, home, [](const std::string &p) {
    return p == "/opt/SomeApp/someapp";
  });
  EXPECT_EQ(a.kind, kind_e::electron);
  EXPECT_EQ(a.cmd, "/opt/SomeApp/someapp --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/someapp");
}

TEST(VdAppLaunch, FirefoxRunsAsASeparateInstanceWithItsOwnProfile) {
  const auto a = vd_app_launch::adapt("firefox https://example.com", config_dir, home, no_electron);
  EXPECT_EQ(a.kind, kind_e::firefox);
  EXPECT_EQ(a.cmd, "firefox --no-remote --profile /home/ayush/.config/nova-host/virtual-display-profiles/firefox https://example.com");
  EXPECT_EQ(adapt("firefox-esr"), "firefox-esr --no-remote --profile /home/ayush/.config/nova-host/virtual-display-profiles/firefox-esr");
}

TEST(VdAppLaunch, ACommandThatPicksItsOwnProfileIsLeftAlone) {
  for (const auto *cmd : {
         "google-chrome-stable --user-data-dir=/tmp/x",
         "google-chrome-stable --user-data-dir /tmp/x",
         "code --user-data-dir=/tmp/code",
       }) {
    const auto a = vd_app_launch::adapt(cmd, config_dir, home, no_electron);
    EXPECT_EQ(a.cmd, cmd);
    EXPECT_FALSE(a.changed());
    EXPECT_NE(a.note.find("user-data-dir"), std::string::npos) << a.note;
  }
  for (const auto *cmd : {"firefox -P work", "firefox --profile /tmp/p", "firefox --new-instance", "firefox -no-remote"}) {
    EXPECT_EQ(adapt(cmd), cmd);
  }
}

TEST(VdAppLaunch, OtherProgramsAreLeftAlone) {
  for (const auto *cmd : {
         "\"/usr/lib/x86_64-linux-gnu/nova-host/nova-proton-run\" \"/DATA/blue/Games/Grand Theft Auto V/GTA5.exe\"",
         "/opt/nuvio/bin/Nuvio",
         "steam steam://rungameid/1091500",
         "gnome-terminal",
         "sh -c \"google-chrome-stable\"",
         "",
       }) {
    const auto a = vd_app_launch::adapt(cmd, config_dir, home, no_electron);
    EXPECT_EQ(a.cmd, cmd);
    EXPECT_FALSE(a.changed());
    EXPECT_EQ(a.kind, kind_e::other) << cmd;
  }
}

TEST(VdAppLaunch, WrappersAndEnvironmentAreSkipped) {
  EXPECT_EQ(adapt("env GDK_SCALE=2 google-chrome-stable"),
            "env GDK_SCALE=2 google-chrome-stable --user-data-dir=/home/ayush/.config/nova-host/virtual-display-browser --no-first-run");
  EXPECT_EQ(adapt("gamemoderun nice -n 5 discord"), "gamemoderun nice -n 5 discord --user-data-dir=/home/ayush/.config/nova-host/virtual-display-profiles/discord");
}

TEST(VdAppLaunch, QuotedProgramsAndPathsWithSpaces) {
  EXPECT_EQ(adapt("\"/opt/google/chrome/google-chrome\" --kiosk"),
            "\"/opt/google/chrome/google-chrome\" --user-data-dir=/home/ayush/.config/nova-host/virtual-display-browser --no-first-run --kiosk");
  const auto a = vd_app_launch::adapt("google-chrome-stable", "/home/a b/.config/nova-host", "/home/a b", no_electron);
  EXPECT_EQ(a.cmd, "google-chrome-stable \"--user-data-dir=/home/a b/.config/nova-host/virtual-display-browser\" --no-first-run")
    << "Nova splits on spaces outside double quotes";
}

TEST(VdAppLaunch, FlatpakAppsKeepTheProfileInsideTheirSandbox) {
  const auto a = vd_app_launch::adapt("flatpak run --branch=stable com.google.Chrome --incognito", config_dir, home, no_electron);
  EXPECT_EQ(a.kind, kind_e::chromium);
  EXPECT_EQ(a.cmd, "flatpak run --branch=stable com.google.Chrome --user-data-dir=/home/ayush/.var/app/com.google.Chrome/nova-virtual-display --no-first-run --incognito");
  EXPECT_EQ(adapt("flatpak run org.mozilla.firefox"), "flatpak run org.mozilla.firefox --no-remote --profile /home/ayush/.var/app/org.mozilla.firefox/nova-virtual-display");
  EXPECT_EQ(adapt("flatpak run com.discordapp.Discord"), "flatpak run com.discordapp.Discord --user-data-dir=/home/ayush/.var/app/com.discordapp.Discord/nova-virtual-display");
  EXPECT_EQ(adapt("flatpak run org.gnome.Calculator"), "flatpak run org.gnome.Calculator");
}

TEST(VdAppLaunch, GamesKeepTheUsersBus) {
  // Proton and Steam aren't single-instance over D-Bus, and GameMode lives on the user's bus.
  EXPECT_FALSE(vd_app_launch::uses_session_bus("\"/usr/lib/x86_64-linux-gnu/nova-host/nova-proton-run\" \"/games/GTA5.exe\""));
  EXPECT_FALSE(vd_app_launch::uses_session_bus("umu-run /games/x.exe"));
  EXPECT_FALSE(vd_app_launch::uses_session_bus("steam steam://rungameid/1091500"));
  EXPECT_FALSE(vd_app_launch::uses_session_bus("wine /games/x.exe"));
  EXPECT_FALSE(vd_app_launch::uses_session_bus("gamemoderun umu-run /games/x.exe"));
  // Desktop programs join the virtual desktop's bus, so gnome-terminal and nemo open there.
  EXPECT_TRUE(vd_app_launch::uses_session_bus("gnome-terminal"));
  EXPECT_TRUE(vd_app_launch::uses_session_bus("nemo /home/ayush"));
  EXPECT_TRUE(vd_app_launch::uses_session_bus("lutris"));
  EXPECT_TRUE(vd_app_launch::uses_session_bus("google-chrome-stable --start-maximized"));
}

TEST(VdAppLaunch, ElectronFilesAreRecognised) {
  const auto dir = fs::temp_directory_path() / ("nova-electron-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
  fs::remove_all(dir);
  fs::create_directories(dir / "app" / "resources");
  fs::create_directories(dir / "plain");
  std::ofstream {dir / "app" / "resources.pak"} << "pak";
  std::ofstream {dir / "app" / "resources" / "app.asar"} << "asar";
  std::ofstream {dir / "app" / "myapp"} << "#!/bin/sh\n";
  std::ofstream {dir / "plain" / "tool"} << "#!/bin/sh\n";
  // VS Code style: a bin/ script one level below the Electron files.
  fs::create_directories(dir / "app" / "bin");
  std::ofstream {dir / "app" / "bin" / "myapp"} << "#!/bin/sh\n";
  EXPECT_TRUE(vd_app_launch::looks_electron((dir / "app" / "myapp").string()));
  EXPECT_TRUE(vd_app_launch::looks_electron((dir / "app" / "bin" / "myapp").string()));
  EXPECT_FALSE(vd_app_launch::looks_electron((dir / "plain" / "tool").string()));
  EXPECT_FALSE(vd_app_launch::looks_electron((dir / "missing").string()));
  fs::remove_all(dir);
}

namespace {
  /**
   * @brief A unix socket listening at path (a stand-in for a D-Bus daemon), or -1.
   */
  int listen_unix(const fs::path &path) {
    const int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un sa {};
    sa.sun_family = AF_UNIX;
    const auto p = path.string();
    std::copy(p.begin(), p.end(), sa.sun_path);
    if (fd < 0 || ::bind(fd, reinterpret_cast<sockaddr *>(&sa), sizeof(sa)) != 0 || ::listen(fd, 4) != 0) {
      return -1;
    }
    return fd;
  }
}  // namespace

TEST(VdAppLaunch, BusReachableOnlyWhenADaemonListens) {
  const auto dir = fs::temp_directory_path() / ("nova-bus-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
  fs::remove_all(dir);
  fs::create_directories(dir);
  const auto address = "unix:path=" + (dir / "bus").string();
  EXPECT_FALSE(vd_app_launch::bus_reachable(""));
  EXPECT_FALSE(vd_app_launch::bus_reachable(address)) << "no socket";
  const int fd = listen_unix(dir / "bus");
  ASSERT_GE(fd, 0);
  EXPECT_TRUE(vd_app_launch::bus_reachable(address + ",guid=abc"));
  EXPECT_TRUE(vd_app_launch::bus_reachable("unix:path=/nonexistent/bus;" + address)) << "one alternative that works is enough";
  ::close(fd);
  EXPECT_FALSE(vd_app_launch::bus_reachable(address)) << "the socket file is left, the daemon is gone";
  EXPECT_TRUE(vd_app_launch::bus_reachable("tcp:host=localhost,port=1")) << "not a unix socket: not judged";
  fs::remove_all(dir);
}

TEST(VdAppLaunch, SessionEnvironmentComesFromTheSessionsFile) {
  const auto dir = fs::temp_directory_path() / ("nova-vd-session-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
  fs::remove_all(dir);
  fs::create_directories(dir);
  EXPECT_TRUE(vd_app_launch::session_env("", 0ms).empty()) << "no desktop session: nothing to join";
  EXPECT_TRUE(vd_app_launch::session_env(dir.string(), 100ms).empty()) << "the file never came";
  const auto bus = "unix:path=" + (dir / "bus").string() + ",guid=1";
  std::ofstream {dir / "app-env.json"} << R"({"DBUS_SESSION_BUS_ADDRESS": ")" << bus << R"(", "DCONF_PROFILE": "/s/dconf-profile",
    "GIO_USE_VFS": "local", "PATH": "/evil", "LD_PRELOAD": "/evil.so"})";
  EXPECT_TRUE(vd_app_launch::session_env(dir.string(), 0ms).empty()) << "a stale file: its bus is gone";
  const int listener = listen_unix(dir / "bus");
  ASSERT_GE(listener, 0);
  const auto env = vd_app_launch::session_env(dir.string(), 0ms);
  ::close(listener);
  ASSERT_EQ(env.size(), 3u) << "only the session's own variables are taken";
  EXPECT_EQ(env[0], (std::pair<std::string, std::string> {"DBUS_SESSION_BUS_ADDRESS", bus}));
  EXPECT_EQ(env[1].first, "DCONF_PROFILE");
  EXPECT_EQ(env[2].first, "GIO_USE_VFS");
  // Without a bus address the rest would only half-isolate the app.
  std::ofstream {dir / "app-env.json", std::ios::trunc} << R"({"DCONF_PROFILE": "/s/dconf-profile"})";
  EXPECT_TRUE(vd_app_launch::session_env(dir.string(), 0ms).empty());
  // The session ended after publishing its bus: the socket is gone, so don't hand it out.
  fs::remove(dir / "bus");
  std::ofstream {dir / "app-env.json", std::ios::trunc} << R"({"DBUS_SESSION_BUS_ADDRESS": ")" << bus << R"("})";
  EXPECT_TRUE(vd_app_launch::session_env(dir.string(), 0ms).empty());
  std::ofstream {dir / "app-env.json", std::ios::trunc} << R"({"DBUS_SESSION_BUS_ADDRESS": "unix:abstract=/tmp/dbus-y"})";
  EXPECT_TRUE(vd_app_launch::session_env(dir.string(), 0ms).empty()) << "nobody listens on the abstract socket";
  std::ofstream {dir / "app-env.json", std::ios::trunc} << "not json";
  EXPECT_TRUE(vd_app_launch::session_env(dir.string(), 0ms).empty());
  fs::remove_all(dir);
}

TEST(VdAppLaunch, SteamCommandsAreRecognised) {
  EXPECT_EQ(vd_app_launch::steam_prefix("steam steam://rungameid/620"), "steam");
  EXPECT_EQ(vd_app_launch::steam_prefix("/usr/games/steam -applaunch 620"), "/usr/games/steam");
  EXPECT_EQ(vd_app_launch::steam_prefix("env A=1 gamemoderun steam steam://rungameid/620"), "env A=1 gamemoderun steam");
  EXPECT_EQ(vd_app_launch::steam_prefix("flatpak run com.valvesoftware.Steam steam://rungameid/620"), "flatpak run com.valvesoftware.Steam");
  EXPECT_EQ(vd_app_launch::steam_prefix("lutris lutris:rungameid/3"), "");
  EXPECT_EQ(vd_app_launch::steam_prefix("steamcmd +login anonymous"), "");
  EXPECT_EQ(vd_app_launch::steam_prefix(""), "");
}

namespace {
  void fake_process(const fs::path &proc, const std::string &pid, const std::string &comm, char state, const std::string &cmdline, const std::string &environ_text = {}) {
    fs::create_directories(proc / pid);
    std::ofstream {proc / pid / "comm"} << comm << '\n';
    std::ofstream {proc / pid / "stat"} << pid << " (" << comm << ") " << state << " 1 1 1";
    std::ofstream {proc / pid / "cmdline", std::ios::binary} << cmdline;
    std::ofstream {proc / pid / "environ", std::ios::binary} << environ_text;
  }
}  // namespace

TEST(VdAppLaunch, FindsTheUsersSteamAndItsDisplay) {
  const auto proc = fs::temp_directory_path() / ("nova-fake-proc-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
  fs::remove_all(proc);
  fs::create_directories(proc / "self");
  EXPECT_FALSE(vd_app_launch::find_steam(proc)) << "Steam isn't running";
  using namespace std::string_literals;
  fake_process(proc, "100", "bash", 'S', "bash\0"s);
  fake_process(proc, "150", "steam", 'Z', "");  // exited, waiting for its parent
  fake_process(proc, "200", "steam", 'S', "/home/u/.local/share/Steam/ubuntu12_32/steam\0-silent\0"s, "HOME=/home/u\0DISPLAY=:0\0XAUTHORITY=/x\0"s);
  auto steam = vd_app_launch::find_steam(proc);
  ASSERT_TRUE(steam);
  EXPECT_EQ(steam->pid, 200);
  EXPECT_EQ(steam->display, ":0");
  EXPECT_FALSE(steam->game_running);
  fake_process(proc, "300", "reaper", 'S', "/home/u/.local/share/Steam/ubuntu12_32/reaper\0SteamLaunch\0AppId=620\0--\0/g/portal2\0"s);
  steam = vd_app_launch::find_steam(proc);
  ASSERT_TRUE(steam);
  EXPECT_TRUE(steam->game_running) << "a game Steam started runs: Nova must not close Steam under it";
  fs::remove_all(proc);
}

TEST(VdAppLaunch, WaitsUntilAProcessHasExited) {
  const auto proc = fs::temp_directory_path() / ("nova-fake-proc-wait-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
  fs::remove_all(proc);
  fake_process(proc, "200", "steam", 'S', "");
  EXPECT_FALSE(vd_app_launch::wait_exited(proc, 200, 50ms));
  fake_process(proc, "200", "steam", 'Z', "");
  EXPECT_TRUE(vd_app_launch::wait_exited(proc, 200, 0ms)) << "a zombie has exited";
  fs::remove_all(proc / "200");
  EXPECT_TRUE(vd_app_launch::wait_exited(proc, 200, 0ms));
  fs::remove_all(proc);
}

#ifndef _WIN32
namespace {
  /**
   * @brief Start the fake Steam with a DISPLAY, like the user's Steam on the desktop.
   */
  pid_t start_fake_steam(const fs::path &script, const char *display_env) {
    const pid_t pid = ::fork();
    if (pid == 0) {
      char path[] = "PATH=/usr/bin:/bin";
      char *envp[] = {const_cast<char *>(display_env), path, nullptr};
      ::execle(script.c_str(), "steam", "steam://rungameid/620", static_cast<char *>(nullptr), envp);
      ::_exit(127);
    }
    return pid;
  }

  std::optional<vd_app_launch::steam_client_t> wait_for_steam(const std::string &display) {
    for (int i = 0; i < 100; ++i) {
      if (auto steam = vd_app_launch::find_steam("/proc"); steam && steam->display == display) {
        return steam;
      }
      std::this_thread::sleep_for(20ms);
    }
    return std::nullopt;
  }
}  // namespace

TEST(VdAppLaunch, MovesAFakeSteamFromTheDesktopToTheVirtualDisplay) {
  // The hand-off Nova performs, against a stand-in `steam` script (never the user's Steam): it runs
  // until `steam -shutdown` asks it to close, like the real client.
  if (vd_app_launch::find_steam("/proc")) {
    GTEST_SKIP() << "a Steam client is running for this user; not touching it";
  }
  const auto dir = fs::temp_directory_path() / ("nova-fake-steam-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
  fs::remove_all(dir);
  fs::create_directories(dir);
  const auto script = dir / "steam";
  std::ofstream {script} << "#!/bin/sh\n"
                            "d=$(dirname \"$0\")\n"
                            "if [ \"$1\" = -shutdown ]; then touch \"$d/shutdown\"; exit 0; fi\n"
                            "echo \"$DISPLAY $*\" >> \"$d/started\"\n"
                            "while [ ! -e \"$d/shutdown\" ]; do sleep 0.05; done\n"
                            "rm -f \"$d/shutdown\"\n";
  fs::permissions(script, fs::perms::owner_all);
  const auto app_cmd = script.string() + " steam://rungameid/620";
  const auto steam_cmd = vd_app_launch::steam_prefix(app_cmd);
  ASSERT_EQ(steam_cmd, script.string());

  // Steam runs on the desktop.
  const pid_t desktop = start_fake_steam(script, "DISPLAY=:77");
  ASSERT_GT(desktop, 0);
  auto steam = wait_for_steam(":77");
  ASSERT_TRUE(steam);
  EXPECT_EQ(steam->pid, desktop);
  EXPECT_FALSE(steam->game_running);
  EXPECT_FALSE(vd_app_launch::wait_exited("/proc", desktop, 0ms));

  // Nova closes it the way the real client is closed, and waits for it to go.
  ASSERT_EQ(std::system((steam_cmd + " -shutdown").c_str()), 0);
  EXPECT_TRUE(vd_app_launch::wait_exited("/proc", desktop, 5s)) << "exited (a zombie until reaped) counts as gone";
  ::waitpid(desktop, nullptr, 0);
  EXPECT_FALSE(vd_app_launch::find_steam("/proc"));

  // The launch then starts it on the virtual display; afterwards it is closed there too.
  const pid_t vd = start_fake_steam(script, "DISPLAY=:88");
  steam = wait_for_steam(":88");
  ASSERT_TRUE(steam);
  ASSERT_EQ(std::system((steam_cmd + " -shutdown").c_str()), 0);
  EXPECT_TRUE(vd_app_launch::wait_exited("/proc", vd, 5s));
  ::waitpid(vd, nullptr, 0);
  std::ifstream started {dir / "started"};
  std::string line1, line2;
  std::getline(started, line1);
  std::getline(started, line2);
  EXPECT_EQ(line1, ":77 steam://rungameid/620");
  EXPECT_EQ(line2, ":88 steam://rungameid/620");
  fs::remove_all(dir);
}
#endif
