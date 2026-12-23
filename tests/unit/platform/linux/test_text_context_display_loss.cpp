/**
 * @file tests/unit/platform/linux/test_text_context_display_loss.cpp
 * @brief The text field watcher must outlive the X server it watches.
 *
 * Stopping a Virtual display ends its X server up to a second before the watcher notices and
 * closes its own connection. Xlib answers a dead connection by exiting the process, which took
 * Nova down on 4 of 6 Virtual display stops. Needs Xvfb and dbus-daemon; never touches $DISPLAY.
 */
#if defined(__linux__) && defined(SUNSHINE_BUILD_X11)

  // test includes
  #include "../../../tests_common.h"

  // standard includes
  #include <csignal>
  #include <cstdlib>
  #include <string>

  // platform includes
  #include <sys/wait.h>
  #include <unistd.h>

  // local includes
  #include <src/text_context.h>

namespace {
  struct child_t {
    pid_t pid = -1;
    std::string line;  ///< First line the program printed: its display number or bus address.
  };

  /**
   * @brief Start a program that reports readiness by printing one line to a descriptor.
   * @param args Program and arguments; "@FD@" becomes the descriptor number.
   * @return The process and its line, empty when it could not start.
   */
  child_t start(std::vector<std::string> args) {
    int fds[2];
    if (pipe(fds) != 0) {
      return {};
    }
    const std::string fd = std::to_string(fds[1]);
    std::vector<char *> argv;
    for (auto &arg : args) {
      if (const auto at = arg.find("@FD@"); at != std::string::npos) {
        arg.replace(at, 4, fd);
      }
      argv.push_back(arg.data());
    }
    argv.push_back(nullptr);
    child_t child;
    child.pid = fork();
    if (child.pid == 0) {
      close(fds[0]);
      execvp(argv[0], argv.data());
      _exit(127);
    }
    close(fds[1]);
    for (char c; read(fds[0], &c, 1) == 1 && c != '\n';) {
      child.line += c;
    }
    close(fds[0]);
    return child;
  }

  void stop(const child_t &child) {
    if (child.pid > 0) {
      kill(child.pid, SIGTERM);
      waitpid(child.pid, nullptr, 0);
    }
  }

  /**
   * @brief Watch a display, end its X server, then stop watching. Exits 0 when the process survives.
   */
  void lose_display_while_watching() {
    const auto x = start({"Xvfb", "-displayfd", "@FD@", "-nolisten", "tcp", "-screen", "0", "640x480x24"});
    const auto bus = start({"dbus-daemon", "--session", "--nofork", "--print-address=@FD@"});
    if (x.line.empty() || bus.line.empty()) {
      _exit(77);
    }
    setenv("AT_SPI_BUS_ADDRESS", bus.line.c_str(), 1);

    auto source = text_context::make_platform_source({":" + x.line, "", ""});
    const bool watching = source->start([](const auto &) {}) && source->pointer().has_value();
    stop(x);
    source->stop();
    stop(bus);
    _exit(watching ? 0 : 78);
  }
}  // namespace

TEST(TextContextDisplayLoss, NovaSurvivesTheDisplayGoingAwayFirst) {
  if (std::system("command -v Xvfb >/dev/null && command -v dbus-daemon >/dev/null") != 0) {
    GTEST_SKIP() << "needs Xvfb and dbus-daemon";
  }
  GTEST_FLAG_SET(death_test_style, "threadsafe");
  EXPECT_EXIT(lose_display_while_watching(), testing::ExitedWithCode(0), "");
}

#endif
