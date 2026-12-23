/**
 * @file tests/unit/platform/linux/test_misc.cpp
 * @brief Tests for Linux platform utility functions.
 */

#ifdef __linux__

  // standard includes
  #include <array>
  #include <cstdlib>
  #include <optional>
  #include <string>

  // platform includes
  #include <csignal>
  #include <sys/wait.h>
  #include <unistd.h>

  // lib includes
  #include <gtest/gtest.h>

  // local includes
  #include "src/logging.h"
  #include "src/platform/common.h"
  #include "src/platform/linux/misc.h"

namespace {
  /**
   * @brief Restore one environment variable when a test scope ends.
   */
  class environment_guard_t {
  public:
    /**
     * @brief Save the current value of an environment variable.
     *
     * @param name Environment variable name to restore.
     */
    explicit environment_guard_t(const char *name):
        name_ {name} {
      if (const char *value = std::getenv(name)) {
        value_ = value;
      }
    }

    /**
     * @brief Restore the saved value or remove the variable when it was originally absent.
     */
    ~environment_guard_t() {
      if (value_) {
        setenv(name_.c_str(), value_->c_str(), 1);
      } else {
        unsetenv(name_.c_str());
      }
    }

  private:
    std::string name_;  ///< Environment variable name.
    std::optional<std::string> value_;  ///< Value present before the test changed the environment.
  };

  constexpr std::array unsafe_environment_variables {
    "GDK_PIXBUF_MODULEDIR",
    "GDK_PIXBUF_MODULE_FILE",
    "GIO_EXTRA_MODULES",
    "GTK3_MODULES",
    "GTK_EXE_PREFIX",
    "GTK_IM_MODULE_FILE",
    "GTK_MODULES",
    "GTK_PATH",
    "QML2_IMPORT_PATH",
    "QML_IMPORT_PATH",
    "QT_PLUGIN_PATH",
    "QT_QPA_PLATFORM_PLUGIN_PATH",
  };

  /**
   * @brief Synchronize asynchronous test logging before changing the process environment.
   *
   * GoogleTest emits test-start records before fixture setup. Draining those records prevents the logging formatter
   * from reading environment-dependent state concurrently with `setenv()` or `unsetenv()` on older glibc releases.
   */
  class ProcessEnvironmentSecurity: public testing::Test {
  protected:
    /**
     * @brief Wait for pending test-start log records to finish formatting.
     */
    void SetUp() override {
      logging::log_flush();
    }
  };
}  // namespace

TEST_F(ProcessEnvironmentSecurity, RemovesModuleLoaders) {
  std::array<std::optional<environment_guard_t>, unsafe_environment_variables.size()> guards;
  for (std::size_t index = 0; index < unsafe_environment_variables.size(); ++index) {
    const auto *variable = unsafe_environment_variables[index];
    guards[index].emplace(variable);
    ASSERT_EQ(setenv(variable, "/tmp/untrusted-module", 1), 0);
  }

  ASSERT_TRUE(platf::sanitize_process_environment());
  for (const auto *variable : unsafe_environment_variables) {
    EXPECT_EQ(std::getenv(variable), nullptr) << variable;
  }
}

TEST_F(ProcessEnvironmentSecurity, PreservesTraySessionVariables) {
  environment_guard_t platform_theme_guard {"QT_QPA_PLATFORMTHEME"};
  environment_guard_t wayland_display_guard {"WAYLAND_DISPLAY"};
  ASSERT_EQ(setenv("QT_QPA_PLATFORMTHEME", "gtk3", 1), 0);
  ASSERT_EQ(setenv("WAYLAND_DISPLAY", "wayland-test", 1), 0);

  ASSERT_TRUE(platf::sanitize_process_environment());
  EXPECT_STREQ(std::getenv("QT_QPA_PLATFORMTHEME"), "gtk3");
  EXPECT_STREQ(std::getenv("WAYLAND_DISPLAY"), "wayland-test");
}

TEST(EncoderReenumeration, AnUnchangedGpuNeverAsksForAReprobe) {
  // The startup probe already ran on this GPU; the first stream must not probe again.
  EXPECT_FALSE(platf::needs_encoder_reenumeration());
  EXPECT_FALSE(platf::needs_encoder_reenumeration());
}

namespace {
  /**
   * @brief Exit status of a child that installs the logout hook for @p display and then exit(1)s
   *        the way Qt's xcb does when its X connection breaks.
   */
  int exit_status_after_toolkit_exit(const std::string &display) {
    const pid_t pid = fork();
    if (pid == 0) {
      platf::exit_cleanly_when_display_lost(display, []() {
        return false;
      });
      std::exit(1);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  }
}  // namespace

TEST(DesktopLogout, ToolkitExitAfterTheDisplayIsGoneIsClean) {
  // No X server listens on this number: the desktop session ended.
  EXPECT_EQ(exit_status_after_toolkit_exit(":4093"), 0);
}

TEST(DesktopLogout, ToolkitExitWithTheDisplayStillUpKeepsItsFailure) {
  if (std::system("command -v Xvfb >/dev/null") != 0) {
    GTEST_SKIP() << "Xvfb not installed";
  }
  int fds[2];
  ASSERT_EQ(pipe(fds), 0);
  const pid_t xvfb = fork();
  if (xvfb == 0) {
    close(fds[0]);
    const auto fd = std::to_string(fds[1]);
    execlp("Xvfb", "Xvfb", "-displayfd", fd.c_str(), "-nolisten", "tcp", "-screen", "0", "64x64x24", nullptr);
    _exit(127);
  }
  close(fds[1]);
  char number[16] {};
  const auto n = read(fds[0], number, sizeof(number) - 1);
  close(fds[0]);
  ASSERT_GT(n, 0) << "Xvfb didn't start";
  const std::string display = ":" + std::string {number, static_cast<std::size_t>(n)}.substr(0, std::string {number}.find('\n'));

  EXPECT_TRUE(platf::x_display_reachable(display));
  EXPECT_EQ(exit_status_after_toolkit_exit(display), 1) << "a real failure still lets systemd restart Nova";

  kill(xvfb, SIGTERM);
  waitpid(xvfb, nullptr, 0);
  EXPECT_FALSE(platf::x_display_reachable(display));
}

#endif  // __linux__
