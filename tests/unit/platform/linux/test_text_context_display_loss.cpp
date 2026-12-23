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
  #include "../../../tests_child_process.h"
  #include "../../../tests_common.h"

  // standard includes
  #include <cstdlib>
  #include <string>

  // platform includes
  #include <unistd.h>

  // local includes
  #include <src/text_context.h>

namespace {
  using child_process::start;
  using child_process::stop;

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

// A plain fixture: the shared one captures stderr, and gtest aborts when a death test needs it too.
struct TextContextDisplayLoss: testing::Test {};

TEST_F(TextContextDisplayLoss, NovaSurvivesTheDisplayGoingAwayFirst) {
  if (std::system("command -v Xvfb >/dev/null && command -v dbus-daemon >/dev/null") != 0) {
    GTEST_SKIP() << "needs Xvfb and dbus-daemon";
  }
  GTEST_FLAG_SET(death_test_style, "threadsafe");
  EXPECT_EXIT(lose_display_while_watching(), testing::ExitedWithCode(0), "");
}

#endif
