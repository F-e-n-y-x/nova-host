/**
 * @file src/platform/linux/xcb_display.h
 * @brief Short, read-only questions to an X display that may disappear at any moment.
 *
 * Stopping a Virtual display ends its X server while Nova may still hold a connection to it. Xlib
 * exits the whole process when it touches such a connection, even in XCloseDisplay(), and libX11's
 * per-display exit handler does not help: the default error handler has already called exit().
 * XCB only marks the connection as broken, so every call here fails quietly instead.
 */
#pragma once

// standard includes
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// platform includes
#include <xcb/xcb.h>

// local includes
#include "src/virtual_display.h"

namespace platf::x_display {
  /**
   * @brief Releases a reply allocated by XCB.
   */
  struct free_t {
    void operator()(void *reply) const {
      std::free(reply);
    }
  };

  template<class T>
  using reply_t = std::unique_ptr<T, free_t>;  ///< Reply owned by the caller.

  /**
   * @brief Pointer position on the root window.
   */
  struct position_t {
    int x;  ///< Horizontal position in pixels.
    int y;  ///< Vertical position in pixels.
  };

  /**
   * @brief Connection to one X display.
   */
  class display_t {
  public:
    /**
     * @brief Connect to a display.
     * @param target Display to connect to, or std::nullopt for Nova's own `$DISPLAY`.
     * @return The connection, or null when the display cannot be reached.
     */
    static std::unique_ptr<display_t> open(const std::optional<virtual_display::target_t> &target) {
      int screen = 0;
      std::unique_ptr<display_t> display {new display_t};
      {
        // XCB reads the cookie path from the environment while connecting.
        virtual_display::scoped_x_env_t scope {target};
        display->connection_ = xcb_connect(target ? target->display.c_str() : nullptr, &screen);
      }
      if (xcb_connection_has_error(display->connection_)) {
        return nullptr;
      }
      auto roots = xcb_setup_roots_iterator(xcb_get_setup(display->connection_));
      for (; screen > 0 && roots.rem; --screen) {
        xcb_screen_next(&roots);
      }
      if (!roots.rem) {
        return nullptr;
      }
      display->root_ = roots.data->root;
      return display;
    }

    ~display_t() {
      xcb_disconnect(connection_);
    }

    display_t(const display_t &) = delete;
    display_t &operator=(const display_t &) = delete;

    /**
     * @brief Read the pointer position.
     * @return The position, or std::nullopt when the pointer is on another screen or the display is gone.
     */
    std::optional<position_t> pointer() const {
      const reply_t<xcb_query_pointer_reply_t> reply {xcb_query_pointer_reply(connection_, xcb_query_pointer(connection_, root_), nullptr)};
      if (!reply || !reply->same_screen) {
        return std::nullopt;
      }
      return position_t {reply->root_x, reply->root_y};
    }

    /**
     * @brief Read a STRING property of the root window.
     * @param name Property name.
     * @return The value, or empty when it is missing, has another type or the display is gone.
     */
    std::string root_string(std::string_view name) const {
      const reply_t<xcb_intern_atom_reply_t> atom {xcb_intern_atom_reply(connection_, xcb_intern_atom(connection_, 1, name.size(), name.data()), nullptr)};
      if (!atom || atom->atom == XCB_ATOM_NONE) {
        return {};
      }
      const reply_t<xcb_get_property_reply_t> value {xcb_get_property_reply(connection_, xcb_get_property(connection_, 0, root_, atom->atom, XCB_ATOM_STRING, 0, 1024), nullptr)};
      if (!value || value->type != XCB_ATOM_STRING || value->format != 8) {
        return {};
      }
      return {static_cast<const char *>(xcb_get_property_value(value.get())), static_cast<std::size_t>(xcb_get_property_value_length(value.get()))};
    }

  private:
    display_t() = default;

    xcb_connection_t *connection_ = nullptr;
    xcb_window_t root_ = XCB_WINDOW_NONE;
  };
}  // namespace platf::x_display
