/**
 * @file src/platform/linux/input/virtualhid.cpp
 * @brief Definitions for libvirtualhid Unix input handling.
 */

// standard includes
#include <memory>
#include <utility>

// local includes
#include "src/platform/virtualhid_input.h"
#include "src/virtual_display.h"
#ifdef SUNSHINE_BUILD_X11
  #include "src/platform/linux/xcb_display.h"
#endif

using namespace std::literals;

namespace platf {
  platform_caps::caps_t get_capabilities() {
    platform_caps::caps_t caps = 0;
    const auto runtime = virtualhid::create_runtime();
    if (!runtime) {
      return caps;
    }

    if (const auto &capabilities = runtime->capabilities(); config::input.native_pen_touch && (capabilities.supports_touchscreen || capabilities.supports_pen_tablet)) {
      caps |= platform_caps::pen_touch;
    }
    if (virtualhid::configured_gamepad_supports_controller_extensions()) {
      caps |= platform_caps::controller_touch;
    }

    return caps;
  }

  std::optional<util::point_t> get_mouse_loc(input_t & /*input*/) {
#ifdef SUNSHINE_BUILD_X11
    // The pointer that matters is the one on the display being streamed.
    const auto display = x_display::display_t::open(virtual_display::capture_target());
    const auto at = display ? display->pointer() : std::nullopt;
    if (!at) {
      return std::nullopt;
    }
    return util::point_t {static_cast<double>(at->x), static_cast<double>(at->y)};
#else
    return std::nullopt;
#endif
  }

  std::vector<supported_gamepad_t> &supported_gamepads(input_t *input) {
    static std::vector<supported_gamepad_t> gamepads;
    if (!input || !input->get()) {
      gamepads = virtualhid::static_supported_gamepads();
      return gamepads;
    }

    gamepads = virtualhid::supported_gamepads(virtualhid::get_input_context(*input).runtime.get());
    return gamepads;
  }
}  // namespace platf
