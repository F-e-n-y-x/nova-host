/**
 * @file src/stream.h
 * @brief Declarations for the streaming protocols.
 */
#pragma once

// standard includes
#include <chrono>
#include <memory>
#include <utility>

// lib includes
#include <boost/asio.hpp>

// local includes
#include "audio.h"
#include "client_permissions.h"
#include "crypto.h"
#include "video.h"

namespace rtsp_stream {
  struct launch_session_t;
}  // namespace rtsp_stream

namespace stream {
  constexpr auto VIDEO_STREAM_PORT = 9;  ///< GameStream base-port offset used for the video UDP stream.
  constexpr auto CONTROL_PORT = 10;  ///< GameStream base-port offset used for the control channel.
  constexpr auto AUDIO_STREAM_PORT = 11;  ///< GameStream base-port offset used for the audio UDP stream.
  constexpr auto MIC_STREAM_PORT = 12;  ///< Nova base-port offset for the remote microphone UDP stream (Foundation-compatible).

  struct session_t;

  /**
   * @brief Nova: let the control loop send queued messages now instead of at its next turn.
   *
   * Without it, rumble waits until the client sends something or the loop's pause of up to 150 ms ends.
   * Safe from any thread, also while nothing streams.
   */
  void wake_control();

  constexpr std::chrono::milliseconds INPUT_RELEASE_SILENCE {1500};  ///< Nova: client silence after which its held input is released.

  /**
   * @brief Nova: whether the client has been silent long enough to release its held input.
   *
   * @param now Current time.
   * @param ping_deadline The session's ping deadline (last client packet + @p ping_timeout).
   * @param ping_timeout Configured ping timeout; one no longer than the silence threshold disables this.
   * @return True once INPUT_RELEASE_SILENCE has passed since the last client packet.
   */
  inline bool input_silence_exceeded(std::chrono::steady_clock::time_point now, std::chrono::steady_clock::time_point ping_deadline, std::chrono::steady_clock::duration ping_timeout) {
    return ping_timeout > INPUT_RELEASE_SILENCE && now > ping_deadline - ping_timeout + INPUT_RELEASE_SILENCE;
  }

  /**
   * @brief Stream configuration shared by capture and network senders.
   */
  struct config_t {
    audio::config_t audio;  ///< Audio capture configuration for the stream.
    video::config_t monitor;  ///< Video capture and encoder configuration for the selected monitor.

    int packetsize;  ///< Maximum payload size for network packets.
    int minRequiredFecPackets;  ///< Minimum recovery packets required before FEC is emitted.
    int mlFeatureFlags;  ///< Moonlight feature flags negotiated for this session.
    int controlProtocolType;  ///< GameStream control protocol variant selected by the client.
    int audioQosType;  ///< Audio QoS type.
    int videoQosType;  ///< Video QoS type.

    uint32_t encryptionFlagsEnabled;  ///< Bitmask of GameStream encryption features enabled for the session.

    std::optional<int> gcmap;  ///< Optional game-controller mapping override from the launch request.

    int configuredBitrateKbps = 0;  ///< Bitrate the client's slider asked for (`x-ml-video.configuredBitrateKbps`); 0 when it sent none and `monitor.bitrate` is used as is.
  };

  namespace session {
    /**
     * @brief Enumerates supported state options.
     */
    enum class state_e : int {
      STOPPED,  ///< The session is stopped
      STOPPING,  ///< The session is stopping
      STARTING,  ///< The session is starting
      RUNNING,  ///< The session is running
    };

    /**
     * @brief Allocate and initialize platform input state for a stream.
     *
     * @param config Configuration values to apply.
     * @param launch_session Launch session.
     * @return Allocated object or identifier, or an error value on failure.
     */
    std::shared_ptr<session_t> alloc(config_t &config, rtsp_stream::launch_session_t &launch_session);
    /**
     * @brief Start a streaming session for the supplied peer address.
     *
     * @param session Active streaming or pairing session for the request.
     * @param addr_string Addr string.
     * @return Start status.
     */
    int start(session_t &session, const std::string &addr_string);
    /**
     * @brief Stop a streaming session and prevent more packets from being queued.
     *
     * @param session Active streaming or pairing session for the request.
     */
    void stop(session_t &session);
    /**
     * @brief Wait for worker threads owned by the session to exit.
     *
     * @param session Active streaming or pairing session for the request.
     */
    void join(session_t &session);
    /**
     * @brief Platform handle returned from stream setup.
     *
     * @param session Active streaming or pairing session for the request.
     * @return Current lifecycle state for the stream session.
     */
    state_e state(session_t &session);
    /**
     * @brief Return the paired client certificate for a stream session.
     *
     * @param session Active streaming or pairing session for the request.
     * @return PEM certificate associated with the session's client.
     */
    const std::string &client_cert(session_t &session);
    /**
     * @brief Whether the session's client is streaming (its first video ping arrived and it isn't stopping).
     *
     * @param session Stream session.
     * @return False for a session still waiting for its client, or one that is ending.
     */
    bool streaming(session_t &session);
    /**
     * @brief Current permissions of a stream session's client.
     *
     * @param session Active streaming session.
     * @return Permission mask applied to its input and clipboard traffic.
     */
    client_permissions::mask_t permissions(session_t &session);
    /**
     * @brief Replace a stream session's permissions; takes effect on the next packet.
     *
     * @param session Active streaming session.
     * @param permissions New permission mask.
     */
    void set_permissions(session_t &session, client_permissions::mask_t permissions);
    /**
     * @brief Ask the session's encoder to change bitrate; applied on the next encoded frame.
     *
     * @p bitrate_kbps is the client-facing value (what the client's slider shows). When the client
     * set its bitrate that way at launch, the encoder gets the same FEC, audio and overhead
     * allowance the stream started with. Asking for the current value again does nothing.
     *
     * @param session Active streaming session.
     * @param bitrate_kbps New bitrate in kilobits per second.
     * @return True when the encoder was asked to change, false when the value was already in use.
     */
    bool request_bitrate(session_t &session, int bitrate_kbps);
    /**
     * @brief Client-facing bitrate the session currently runs at.
     *
     * @param session Active streaming session.
     * @return Kilobits per second: the launch value, or the last value given to `request_bitrate()`.
     */
    int client_bitrate(session_t &session);
  }  // namespace session
}  // namespace stream
