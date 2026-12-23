/**
 * @file tests/unit/test_rtsp_launch.cpp
 * @brief Which /launch or /resume may replace a launch session still waiting for its RTSP handshake.
 */
// standard includes
#include <chrono>
#include <memory>
#include <optional>

// lib includes
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/read.hpp>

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

namespace rtsp_stream {
  void test_accept_error(const boost::system::error_code &ec, void (*probe)(boost::asio::io_context &, boost::asio::ip::tcp::endpoint));
}  // namespace rtsp_stream

/**
 * @brief After an accept failure the idle server must accept and close successive clients.
 */
TEST(RtspAcceptTest, ResumesAcceptingAfterInvalidArgument) {
  using namespace std::chrono_literals;
  using boost::asio::ip::tcp;
  rtsp_stream::test_accept_error(boost::asio::error::invalid_argument, [](boost::asio::io_context &io, tcp::endpoint endpoint) {
    ASSERT_FALSE(io.stopped());
    for (int i = 0; i < 2; ++i) {
      tcp::socket client {io};
      client.connect(endpoint);
      char byte {};
      std::optional<boost::system::error_code> result;
      client.async_read_some(boost::asio::buffer(&byte, 1), [&result](auto ec, auto) {
        result = ec;
      });
      const auto deadline = std::chrono::steady_clock::now() + 2s;
      while (!result) {
        ASSERT_EQ(io.run_one_until(deadline), 1u);
      }
      EXPECT_EQ(*result, boost::asio::error::eof);
    }
  });
}

/**
 * @brief Cancelling an accept during shutdown must not schedule a retry.
 */
TEST(RtspAcceptTest, DoesNotRetryCancelledAccept) {
  rtsp_stream::test_accept_error(boost::asio::error::operation_aborted, [](boost::asio::io_context &io, boost::asio::ip::tcp::endpoint) {
    EXPECT_EQ(io.run_one_for(std::chrono::seconds(1)), 0u);
    EXPECT_TRUE(io.stopped());
  });
}

/**
 * @brief A delayed control connection cannot consume a resume after the first handshake expires.
 */
TEST(RtspLaunchTest, ExpiredLaunchCannotClearResume) {
  using namespace std::chrono_literals;
  boost::asio::io_context io;
  rtsp_stream::pending_launch_t pending {io};
  auto first = std::make_shared<rtsp_stream::launch_session_t>();
  first->id = 1;
  auto resume = std::make_shared<rtsp_stream::launch_session_t>();
  resume->id = 2;

  pending.raise(first, 0ms);
  const auto accepted = pending.current();
  ASSERT_EQ(accepted, first);
  ASSERT_EQ(io.run_one_for(1s), 1U);
  EXPECT_FALSE(pending.current());
  EXPECT_FALSE(pending.clear(accepted->id));

  io.restart();
  pending.raise(resume, 0ms);
  EXPECT_FALSE(pending.clear(accepted->id));
  EXPECT_EQ(pending.current(), resume);
  ASSERT_EQ(io.run_one_for(1s), 1U);
  EXPECT_FALSE(pending.current());
}

/**
 * @brief A canceled wait cannot expire the next launch when its callback runs later.
 */
TEST(RtspLaunchTest, CanceledTimeoutLeavesResumePending) {
  using namespace std::chrono_literals;
  boost::asio::io_context io;
  rtsp_stream::pending_launch_t pending {io};
  auto first = std::make_shared<rtsp_stream::launch_session_t>();
  first->id = 1;
  auto resume = std::make_shared<rtsp_stream::launch_session_t>();
  resume->id = 2;

  pending.raise(first, 1min);
  pending.raise(resume, 0ms);
  EXPECT_EQ(pending.current(), first);
  ASSERT_EQ(pending.clear(first->id), first);
  pending.raise(resume, 1min);
  ASSERT_EQ(io.run_one_for(1s), 1U);
  EXPECT_EQ(pending.current(), resume);
  EXPECT_EQ(pending.clear(resume->id), resume);
  EXPECT_FALSE(pending.current());

  // The final wait must complete promptly even without another launch to reset the timer.
  EXPECT_EQ(io.run_one_for(1s), 1U);
}
