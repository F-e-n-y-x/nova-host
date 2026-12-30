/**
 * @file tests/unit/test_cbs.cpp
 * @brief Test src/cbs.*.
 */
// test includes
#include "../tests_common.h"

// standard includes
#include <algorithm>
#include <array>
#include <memory>
#include <span>

// lib includes
extern "C" {
#include <libavcodec/avcodec.h>
}

// local includes
#include <src/cbs.h>

namespace {
  struct free_packet {
    void operator()(AVPacket *packet) const {
      av_packet_free(&packet);
    }
  };

  struct free_context {
    void operator()(AVCodecContext *context) const {
      avcodec_free_context(&context);
    }
  };

  std::unique_ptr<AVPacket, free_packet> make_packet(std::span<const std::uint8_t> bytes) {
    std::unique_ptr<AVPacket, free_packet> packet {av_packet_alloc()};
    if (packet && av_new_packet(packet.get(), static_cast<int>(bytes.size())) == 0) {
      std::ranges::copy(bytes, packet->data);
    }
    return packet;
  }
}  // namespace

// An access unit delimiter alone is a valid packet without any parameter set.
TEST(CodedBitstreamTest, AnHevcPacketWithoutParameterSetsIsLeftAlone) {
  constexpr std::array<std::uint8_t, 7> delimiter {0, 0, 0, 1, 0x46, 0x01, 0x10};
  const auto packet = make_packet(delimiter);
  const std::unique_ptr<AVCodecContext, free_context> context {avcodec_alloc_context3(nullptr)};
  EXPECT_FALSE(cbs::validate_sps(packet.get(), AV_CODEC_ID_H265));
  const auto result = cbs::make_sps_hevc(context.get(), packet.get());
  EXPECT_EQ(result.vps._new.size(), 0U);
  EXPECT_EQ(result.sps._new.size(), 0U);
}

TEST(CodedBitstreamTest, AnH264PacketWithoutParameterSetsIsLeftAlone) {
  constexpr std::array<std::uint8_t, 6> delimiter {0, 0, 0, 1, 0x09, 0x10};
  const auto packet = make_packet(delimiter);
  const std::unique_ptr<AVCodecContext, free_context> context {avcodec_alloc_context3(nullptr)};
  EXPECT_FALSE(cbs::validate_sps(packet.get(), AV_CODEC_ID_H264));
  EXPECT_EQ(cbs::make_sps_h264(context.get(), packet.get()).sps._new.size(), 0U);
}
