/**
 * @file tests/unit/platform/linux/test_x11grab.cpp
 * @brief Tests for X11 capture setup when RandR queries fail.
 */

#ifdef SUNSHINE_BUILD_X11

  // test includes
  #include "../../../tests_child_process.h"
  #include "../../../tests_common.h"

  // standard includes
  #include <cstdlib>
  #include <memory>
  #include <string>
  #include <vector>

  // platform includes
  #include <unistd.h>

  // local includes
  #include "src/platform/linux/x11grab.h"
  #include "src/video.h"

namespace platf {
  std::vector<std::string> x11_display_names();
  std::shared_ptr<display_t> x11_display(mem_type_e hwdevice_type, const std::string &display_name, const ::video::config_t &config);
}  // namespace platf

namespace {
  const video::config_t capture_config {.width = 1920, .height = 1080, .framerate = 60};

  struct X11GrabTest: PlatformTestSuite {
    void SetUp() override {
      PlatformTestSuite::SetUp();
      if (platf::x11_display_names().empty()) {
        GTEST_SKIP() << "No X11 display with RandR outputs is available";
      }
    }

    void TearDown() override {
      if (!IsSkipped()) {
        EXPECT_EQ(platf::x11::fail_randr_for_testing(0, false), 0);
      }
      PlatformTestSuite::TearDown();
    }
  };
}  // namespace

TEST_F(X11GrabTest, DisplayNamesRetryTransientScreenResourcesFailure) {
  ASSERT_EQ(platf::x11::fail_randr_for_testing(2, false), 0);
  EXPECT_FALSE(platf::x11_display_names().empty());
}

TEST_F(X11GrabTest, DisplayNamesEmptyWhenScreenResourcesKeepFailing) {
  ASSERT_EQ(platf::x11::fail_randr_for_testing(-1, false), 0);
  EXPECT_TRUE(platf::x11_display_names().empty());
}

TEST_F(X11GrabTest, DisplaySucceedsForFirstMonitor) {
  EXPECT_TRUE(platf::x11_display(platf::mem_type_e::system, "0", capture_config));
}

TEST_F(X11GrabTest, DisplayFailsWhenScreenResourcesUnavailable) {
  ASSERT_EQ(platf::x11::fail_randr_for_testing(-1, false), 0);
  EXPECT_FALSE(platf::x11_display(platf::mem_type_e::system, "0", capture_config));
}

TEST_F(X11GrabTest, DisplayFailsWhenCrtcInfoUnavailable) {
  ASSERT_EQ(platf::x11::fail_randr_for_testing(0, true), 0);
  EXPECT_FALSE(platf::x11_display(platf::mem_type_e::system, "0", capture_config));
}

namespace {
  /**
   * @brief Capture a display, end its X server and carry on. Exits 0 when the process survives.
   */
  void lose_display_while_capturing() {
    const auto x = child_process::start({"Xvfb", "-displayfd", "@FD@", "-nolisten", "tcp", "-screen", "0", "640x480x24"});
    if (x.line.empty()) {
      _exit(77);
    }
    setenv("DISPLAY", (":" + x.line).c_str(), 1);
    unsetenv("WAYLAND_DISPLAY");
    const auto platform = platf::init();
    const auto display = platf::x11_display(platf::mem_type_e::system, "", capture_config);
    if (!display) {
      _exit(78);
    }

    int frames = 0;
    const auto push = [&](std::shared_ptr<platf::img_t> &&, bool captured) {
      if (captured && ++frames == 1) {
        child_process::stop(x);
      }
      return frames < 100;
    };
    const auto pull = [&](std::shared_ptr<platf::img_t> &img) {
      img = display->alloc_img();
      return true;
    };
    bool cursor = true;
    const auto status = display->capture(push, pull, &cursor);
    if (frames == 0) {
      _exit(79);
    }
    // Asking again must fail too, not end Nova.
    _exit(status == platf::capture_e::reinit && platf::x11_display_names().empty() ? 0 : 80);
  }
}  // namespace

// A plain fixture: the shared one captures stderr, and gtest aborts when a death test needs it too.
struct X11DisplayLoss: testing::Test {};

TEST_F(X11DisplayLoss, NovaSurvivesTheCapturedDisplayGoingAway) {
  if (std::system("command -v Xvfb >/dev/null") != 0) {
    GTEST_SKIP() << "needs Xvfb";
  }
  GTEST_FLAG_SET(death_test_style, "threadsafe");
  EXPECT_EXIT(lose_display_while_capturing(), testing::ExitedWithCode(0), "");
}

#endif
