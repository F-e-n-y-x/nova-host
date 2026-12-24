/**
 * @file tests/unit/platform/linux/test_still_frames.cpp
 * @brief Test which frames of a still screen are sent.
 */
#ifdef __linux__
  // test includes
  #include "../../../tests_common.h"

  // local includes
  #include <src/platform/linux/still_frames.h>

using namespace std::literals;

namespace {
  const std::chrono::steady_clock::time_point start {1h};
}  // namespace

TEST(StillFramesTest, SendsTheFirstFrameEvenWhenItIsNotNew) {
  platf::still_frames_t frames;
  EXPECT_TRUE(frames.wanted(false, start));
}

TEST(StillFramesTest, SendsEveryChangedFrame) {
  platf::still_frames_t frames;
  for (int i = 0; i < 120; ++i) {
    EXPECT_TRUE(frames.wanted(true, start + i * 8ms));
  }
}

TEST(StillFramesTest, SendsAStillScreenFourTimesASecond) {
  platf::still_frames_t frames;
  int sent = 0;
  for (int i = 0; i < 1000; ++i) {
    sent += frames.wanted(false, start + i * 1ms);
  }
  EXPECT_EQ(sent, 4);
}

TEST(StillFramesTest, AChangeRestartsTheRefreshTimer) {
  platf::still_frames_t frames;
  EXPECT_TRUE(frames.wanted(false, start));
  EXPECT_TRUE(frames.wanted(true, start + 200ms));
  EXPECT_FALSE(frames.wanted(false, start + 449ms));
  EXPECT_TRUE(frames.wanted(false, start + 450ms));
}

TEST(StillFramesTest, ResetSendsTheNextFrame) {
  platf::still_frames_t frames;
  EXPECT_TRUE(frames.wanted(true, start));
  EXPECT_FALSE(frames.wanted(false, start + 1ms));
  frames.reset();
  EXPECT_TRUE(frames.wanted(false, start + 2ms));
}
#endif
