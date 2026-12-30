/**
 * @file tests/unit/test_stream.cpp
 * @brief Test src/stream.*
 */

// test includes
#include "../tests_common.h"

// standard includes
#include <array>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// local includes
#include <src/config.h>
#include <src/network.h>
#include <src/rtsp.h>
#include <src/stream.h>
#include <src/utility.h>

namespace stream {
  std::vector<uint8_t> concat_and_insert(uint64_t insert_size, uint64_t slice_size, const std::string_view &data1, const std::string_view &data2);
  std::optional<std::pair<std::uint16_t, std::string_view>> parse_control_packet(const ENetPacket &packet);
  bool test_receive_ping_endpoints(bool session_id_pings);
  std::optional<std::pair<std::uint32_t, std::uint32_t>> test_accepted_peer_timeout();
  std::optional<std::chrono::milliseconds> test_control_turn(std::chrono::milliseconds timeout, std::optional<std::chrono::milliseconds> wake_after);
  std::optional<std::string_view> encrypted_control_body(std::string_view payload);
  std::optional<std::string_view> encrypted_input_body(std::string_view payload);
}  // namespace stream

TEST(StreamPingTests, KeepsLegacyAudioAndVideoSenderEndpointsSeparate) {
  for (int attempt = 0; attempt < 20; ++attempt) {
    ASSERT_TRUE(stream::test_receive_ping_endpoints(false)) << "Attempt " << attempt;
  }
}

TEST(StreamPingTests, KeepsSessionIdAudioAndVideoSenderEndpointsSeparate) {
  for (int attempt = 0; attempt < 20; ++attempt) {
    ASSERT_TRUE(stream::test_receive_ping_endpoints(true)) << "Attempt " << attempt;
  }
}

/**
 * @brief The accepted control peer's ENet retry window is extended to ping_timeout but never shortened below
 * ENet's default minimum and maximum.
 */
TEST(StreamControlTests, ConfiguresPeerTimeoutOnConnect) {
  using namespace std::chrono_literals;
  const auto original = config::stream.ping_timeout;
  auto restore = util::fail_guard([original] {
    config::stream.ping_timeout = original;
  });

  struct expected_t {
    std::chrono::milliseconds ping_timeout;
    std::uint32_t minimum;
    std::uint32_t maximum;
  };

  for (const auto &[ping_timeout, minimum, maximum] : {
         expected_t {1000ms, 5000, 30000},
         expected_t {10000ms, 10000, 30000},
         expected_t {45000ms, 45000, 45000},
       }) {
    SCOPED_TRACE(ping_timeout.count());
    config::stream.ping_timeout = ping_timeout;
    const auto timeout = stream::test_accepted_peer_timeout();
    config::stream.ping_timeout = original;
    ASSERT_TRUE(timeout.has_value());
    EXPECT_EQ(timeout->first, minimum);
    EXPECT_EQ(timeout->second, maximum);
  }
}

namespace {
  std::string control_packet(std::uint16_t length, std::size_t body) {
    std::string packet {static_cast<char>(length & 0xFF), static_cast<char>(length >> 8)};
    return packet + std::string(4, 's') + std::string(body, 'c');
  }

  std::string input_packet(std::uint32_t length, std::size_t body) {
    std::string packet;
    for (int shift = 24; shift >= 0; shift -= 8) {
      packet += static_cast<char>(length >> shift & 0xFF);
    }
    return packet + std::string(body, 'c');
  }
}  // namespace

TEST(ControlPacketLength, AcceptsWhatThePacketHolds) {
  EXPECT_EQ(stream::encrypted_control_body(control_packet(4 + 20, 20)), std::string(20, 'c'));
  EXPECT_EQ(stream::encrypted_control_body(control_packet(4 + 20, 30)), std::string(20, 'c'));
  EXPECT_EQ(stream::encrypted_input_body(input_packet(16, 16)), std::string(16, 'c'));
  EXPECT_EQ(stream::encrypted_input_body(input_packet(40, 40)), std::string(40, 'c'));
}

TEST(ControlPacketLength, RefusesMoreThanThePacketHolds) {
  EXPECT_FALSE(stream::encrypted_control_body(control_packet(4 + 21, 20)));
  EXPECT_FALSE(stream::encrypted_control_body(control_packet(0xFFFF, 20)));
  EXPECT_FALSE(stream::encrypted_input_body(input_packet(17, 16)));
  EXPECT_FALSE(stream::encrypted_input_body(input_packet(0xFFFFFFFF, 16)));
}

TEST(ControlPacketLength, RefusesTooShortPackets) {
  EXPECT_FALSE(stream::encrypted_control_body(""));
  EXPECT_FALSE(stream::encrypted_control_body("a"));
  EXPECT_FALSE(stream::encrypted_control_body(control_packet(23, 40)));
  EXPECT_FALSE(stream::encrypted_input_body(""));
  EXPECT_FALSE(stream::encrypted_input_body("abc"));
  EXPECT_FALSE(stream::encrypted_input_body(input_packet(15, 16)));
}

TEST(ConcatAndInsertTests, ConcatNoInsertionTest) {
  char b1[] = {'a', 'b'};
  char b2[] = {'c', 'd', 'e'};
  auto res = stream::concat_and_insert(0, 2, std::string_view {b1, sizeof(b1)}, std::string_view {b2, sizeof(b2)});
  auto expected = std::vector<uint8_t> {'a', 'b', 'c', 'd', 'e'};
  ASSERT_EQ(res, expected);
}

TEST(ConcatAndInsertTests, ConcatLargeStrideTest) {
  char b1[] = {'a', 'b'};
  char b2[] = {'c', 'd', 'e'};
  auto res = stream::concat_and_insert(1, sizeof(b1) + sizeof(b2) + 1, std::string_view {b1, sizeof(b1)}, std::string_view {b2, sizeof(b2)});
  auto expected = std::vector<uint8_t> {0, 'a', 'b', 'c', 'd', 'e'};
  ASSERT_EQ(res, expected);
}

TEST(ConcatAndInsertTests, ConcatSmallStrideTest) {
  char b1[] = {'a', 'b'};
  char b2[] = {'c', 'd', 'e'};
  auto res = stream::concat_and_insert(1, 1, std::string_view {b1, sizeof(b1)}, std::string_view {b2, sizeof(b2)});
  auto expected = std::vector<uint8_t> {0, 'a', 0, 'b', 0, 'c', 0, 'd', 0, 'e'};
  ASSERT_EQ(res, expected);
}

TEST(ControlPacketTests, RejectsZeroLengthPacket) {
  net::packet_t packet {enet_packet_create(nullptr, 0, 0)};

  ASSERT_NE(packet, nullptr);
  EXPECT_EQ(packet->data, nullptr);
  EXPECT_EQ(stream::parse_control_packet(*packet), std::nullopt);
}

TEST(ControlPacketTests, RejectsOneBytePacket) {
  const std::uint8_t data {0x06};
  net::packet_t packet {enet_packet_create(&data, sizeof(data), 0)};

  ASSERT_NE(packet, nullptr);
  EXPECT_EQ(stream::parse_control_packet(*packet), std::nullopt);
}

TEST(ControlPacketTests, AcceptsTypeWithoutPayload) {
  const std::array<std::uint8_t, 2> data {0x06, 0x02};
  net::packet_t packet {enet_packet_create(data.data(), data.size(), 0)};

  ASSERT_NE(packet, nullptr);
  auto message = stream::parse_control_packet(*packet);
  ASSERT_TRUE(message);
  EXPECT_EQ(message->first, 0x0206);
  EXPECT_TRUE(message->second.empty());
}

TEST(ControlPacketTests, AcceptsTypeAndPayload) {
  const std::array<std::uint8_t, 5> data {0x06, 0x02, 'a', 'b', 'c'};
  net::packet_t packet {enet_packet_create(data.data(), data.size(), 0)};

  ASSERT_NE(packet, nullptr);
  auto message = stream::parse_control_packet(*packet);
  ASSERT_TRUE(message);
  EXPECT_EQ(message->first, 0x0206);
  EXPECT_EQ(message->second, "abc");
}

TEST(StreamInputRelease, HeldInputIsReleasedAfterShortClientSilenceNotAtThePingTimeout) {
  using namespace std::chrono_literals;
  const auto t0 = std::chrono::steady_clock::now();  // last packet from the client
  const auto deadline = t0 + 10s;  // ping_timeout = 10 s
  EXPECT_FALSE(stream::input_silence_exceeded(t0 + 1s, deadline, 10s));
  EXPECT_TRUE(stream::input_silence_exceeded(t0 + 1600ms, deadline, 10s));
  // A ping timeout no longer than the threshold leaves it to the timeout.
  EXPECT_FALSE(stream::input_silence_exceeded(t0 + 1600ms, t0 + 1s, 1s));
}

#ifdef __linux__
TEST(StreamControlTests, RumbleDoesNotWaitForTheNextTurn) {
  using namespace std::chrono_literals;
  const auto quiet = stream::test_control_turn(150ms, std::nullopt);
  ASSERT_TRUE(quiet.has_value());
  EXPECT_GE(*quiet, 145ms);
  const auto woken = stream::test_control_turn(5s, 20ms);
  ASSERT_TRUE(woken.has_value());
  EXPECT_LT(*woken, 1s);
}
#endif
