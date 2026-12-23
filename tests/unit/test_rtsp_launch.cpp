/**
 * @file tests/unit/test_rtsp_launch.cpp
 * @brief Which /launch or /resume may replace a launch session still waiting for its RTSP handshake.
 */
// test includes
#include "../tests_common.h"

// local includes
#include <src/rtsp.h>

namespace {
  rtsp_stream::launch_session_t session(const std::string &cert, const std::string &unique_id = "0123456789ABCDEF") {
    rtsp_stream::launch_session_t s {};
    s.client_cert = cert;
    s.unique_id = unique_id;
    return s;
  }
}  // namespace

// Nebula's live resolution switch: an attempt that timed out left its launch session pending,
// and the reconnect from the same phone (new rikey) must take its place, or its encrypted RTSP
// handshake fails with "Failed to verify RTSP message tag".
TEST(RtspPendingLaunch, TheSameDeviceReplacesItsAbandonedAttempt) {
  EXPECT_TRUE(rtsp_stream::replaces_pending_launch(session("PHONE-CERT"), session("PHONE-CERT")));
}

TEST(RtspPendingLaunch, AnotherDeviceNeverTakesTheSlot) {
  EXPECT_FALSE(rtsp_stream::replaces_pending_launch(session("PHONE-CERT"), session("TABLET-CERT")));
  EXPECT_FALSE(rtsp_stream::replaces_pending_launch(session("PHONE-CERT"), session("")));
  EXPECT_FALSE(rtsp_stream::replaces_pending_launch(session(""), session("TABLET-CERT")));
}

TEST(RtspPendingLaunch, WithoutCertificatesTheUniqueIdDecides) {
  EXPECT_TRUE(rtsp_stream::replaces_pending_launch(session("", "AAAA"), session("", "AAAA")));
  EXPECT_FALSE(rtsp_stream::replaces_pending_launch(session("", "AAAA"), session("", "BBBB")));
  EXPECT_FALSE(rtsp_stream::replaces_pending_launch(session("", ""), session("", "")));
}

// The Pi 5 pattern: a device reconnects while its first session still streams. That session must
// end, or the reconnect runs next to it as "another device" (no display resize) until the ping timeout.
TEST(RtspReconnect, TheSameDeviceReplacesItsSessionEvenWhileItStreams) {
  EXPECT_TRUE(rtsp_stream::replaced_by_reconnect("PHONE-CERT", "PHONE-CERT"));
}

TEST(RtspReconnect, AnotherDevicesSessionIsLeftAlone) {
  EXPECT_FALSE(rtsp_stream::replaced_by_reconnect("TABLET-CERT", "PHONE-CERT"));
  EXPECT_FALSE(rtsp_stream::replaced_by_reconnect("", "")) << "no certificate, no way to tell it is the same device";
  EXPECT_FALSE(rtsp_stream::replaced_by_reconnect("PHONE-CERT", ""));
}
