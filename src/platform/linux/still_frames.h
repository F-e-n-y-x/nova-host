/**
 * @file src/platform/linux/still_frames.h
 * @brief Decides which captured frames are worth sending while the screen stands still.
 */
#pragma once

// standard includes
#include <chrono>
#include <optional>

namespace platf {
  /**
   * @brief Drops repeats of an unchanged screen, except for a regular refresh.
   *
   * The encoder repeats its last picture by itself (see `minimum_fps_target`), so capturing the same
   * picture again only costs power. The refresh gives a device that joins a still screen its first picture.
   */
  class still_frames_t {
  public:
    static constexpr std::chrono::milliseconds REFRESH {250};  ///< Longest time without a captured frame.

    /**
     * @brief Decide whether to pass a grabbed frame on.
     *
     * @param changed Whether the capture API says the frame is new.
     * @param now Time of the grab.
     * @return True when the frame should be sent to the encoder.
     */
    bool wanted(bool changed, std::chrono::steady_clock::time_point now) {
      if (!changed && last && now - *last < REFRESH) {
        return false;
      }
      last = now;
      return true;
    }

    /**
     * @brief Pass the next frame on whether it changed or not.
     */
    void reset() {
      last.reset();
    }

  private:
    std::optional<std::chrono::steady_clock::time_point> last;
  };
}  // namespace platf
