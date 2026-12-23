/**
 * @file src/platform/linux/x11_desktops.h
 * @brief Other X11 desktops on this PC (Nova's Virtual display, VNC desktops): list them and take a picture.
 *
 * Uses XCB only: an X server that goes away is an error here, while Xlib would end Nova.
 */
#pragma once

// standard includes
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// local includes
#include "src/platform/common.h"

namespace platf::x11_desktops {
  /**
   * @brief Size of a desktop.
   */
  struct desktop_t {
    std::string display;  ///< DISPLAY value, e.g. ":1".
    int width = 0;  ///< Width in pixels.
    int height = 0;  ///< Height in pixels.
  };

  /**
   * @brief Display number of a DISPLAY value.
   * @param display DISPLAY value, e.g. ":1" or ":1.0".
   * @return The number, or std::nullopt when it isn't a local display.
   */
  std::optional<int> display_number(std::string_view display);

  /**
   * @brief Display numbers of the X servers a user runs, lowest first.
   * @param socket_dir Directory with the `X<number>` sockets (/tmp/.X11-unix).
   * @param uid Only servers of this user: Nova must not look at anyone else's desktop.
   * @return Display numbers.
   */
  std::vector<int> server_numbers(const std::filesystem::path &socket_dir, unsigned uid);

  /**
   * @brief Find a display's MIT-MAGIC-COOKIE-1 in the contents of an Xauthority file.
   * @param file File contents.
   * @param number Display number.
   * @param host This PC's name; its entry wins over one left by another name.
   * @return The cookie, empty when there is none.
   */
  std::string find_cookie(std::string_view file, int number, std::string_view host = {});

  /**
   * @brief Size of a desktop.
   * @param display DISPLAY value.
   * @param xauthority Cookie file; empty for the user's own.
   * @return The desktop, or std::nullopt when its server doesn't answer or refuses Nova.
   */
  std::optional<desktop_t> describe(const std::string &display, const std::string &xauthority = {});

  /**
   * @brief Desktops of this user besides the ones in @p skip.
   * @param skip DISPLAY values to leave out.
   * @return Desktops that answer.
   */
  std::vector<desktop_t> others(const std::vector<std::string> &skip);

  /**
   * @brief Take one picture of a whole desktop.
   * @param display DISPLAY value.
   * @param xauthority Cookie file; empty for the user's own.
   * @return The picture, or std::nullopt.
   */
  std::optional<preview_frame_t> capture(const std::string &display, const std::string &xauthority = {});
}  // namespace platf::x11_desktops
