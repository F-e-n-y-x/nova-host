/**
 * @file src/platform/linux/x11_desktops.cpp
 * @brief Other X11 desktops on this PC: list them and take a picture.
 */
// class header include
#include "x11_desktops.h"

// standard includes
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <format>
#include <fstream>
#include <iterator>
#include <memory>

// platform includes
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include <xcb/xcb.h>
#include <xcb/xcbext.h>

using namespace std::literals;

namespace platf::x11_desktops {
  namespace {
    constexpr auto SOCKET_DIR = "/tmp/.X11-unix"sv;
    constexpr auto COOKIE_NAME = "MIT-MAGIC-COOKIE-1"sv;

    using connection_t = std::unique_ptr<xcb_connection_t, decltype(&xcb_disconnect)>;

    template<class T>
    using reply_t = std::unique_ptr<T, decltype(&std::free)>;

    /**
     * @brief Whether an X server answers at all. A frozen one accepts connections and then keeps
     *        libxcb waiting forever, so ask with a timeout first (any answer will do, also a refusal).
     */
    bool answers(const int number) {
      const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
      if (fd < 0) {
        return false;
      }
      const timeval timeout {.tv_sec = 0, .tv_usec = 300'000};
      setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
      setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

      sockaddr_un address {};
      address.sun_family = AF_UNIX;
      const auto path = std::format("{}/X{}", SOCKET_DIR, number);
      std::memcpy(address.sun_path, path.c_str(), std::min(path.size(), sizeof(address.sun_path) - 1));

      // Connection setup: little endian, protocol 11.0, no authorization.
      constexpr std::array<unsigned char, 12> hello {'l', 0, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      char answer = 0;
      const bool ok = connect(fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) == 0 &&
                      send(fd, hello.data(), hello.size(), MSG_NOSIGNAL) == static_cast<ssize_t>(hello.size()) &&
                      recv(fd, &answer, 1, 0) == 1;
      close(fd);
      return ok;
    }

    /**
     * @brief The user's own cookie file. Read once: capture points XAUTHORITY elsewhere for moments.
     */
    const std::string own_xauthority = [] {
      if (const auto *file = std::getenv("XAUTHORITY"); file && *file) {
        return std::string {file};
      }
      const auto *home = std::getenv("HOME");
      return home ? std::string {home} + "/.Xauthority" : std::string {};
    }();

    connection_t open(const std::string &display, const std::string &xauthority) {
      connection_t none {nullptr, &xcb_disconnect};
      const auto number = display_number(display);
      if (!number || !answers(*number)) {
        return none;
      }

      std::ifstream file {xauthority.empty() ? own_xauthority : xauthority, std::ios::binary};
      const std::string contents {std::istreambuf_iterator<char> {file}, {}};
      char host[256] {};
      gethostname(host, sizeof(host) - 1);
      auto cookie = find_cookie(contents, *number, host);
      std::string name {COOKIE_NAME};
      // Always given, also when empty: without it libxcb goes by the environment, see own_xauthority.
      xcb_auth_info_t auth {
        .namelen = cookie.empty() ? 0 : static_cast<int>(name.size()),
        .name = name.data(),
        .datalen = static_cast<int>(cookie.size()),
        .data = cookie.data(),
      };
      connection_t connection {xcb_connect_to_display_with_auth_info(display.c_str(), &auth, nullptr), &xcb_disconnect};
      return connection && !xcb_connection_has_error(connection.get()) ? std::move(connection) : std::move(none);
    }

    /**
     * @brief Wait for a reply, but not forever.
     */
    void *wait_for_reply(xcb_connection_t *connection, const unsigned sequence) {
      const auto deadline = std::chrono::steady_clock::now() + 2s;
      xcb_flush(connection);
      while (true) {
        void *reply = nullptr;
        xcb_generic_error_t *error = nullptr;
        if (xcb_poll_for_reply(connection, sequence, &reply, &error)) {
          std::free(error);
          return reply;
        }
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
        if (left <= 0 || xcb_connection_has_error(connection)) {
          return nullptr;
        }
        pollfd fd {.fd = xcb_get_file_descriptor(connection), .events = POLLIN, .revents = 0};
        poll(&fd, 1, static_cast<int>(left));
      }
    }

    /**
     * @brief The root window's current size (the setup data keeps the size from when the client connected).
     */
    std::optional<desktop_t> size_of(xcb_connection_t *connection, const xcb_window_t root, const std::string &display) {
      const auto cookie = xcb_get_geometry(connection, root);
      const reply_t<xcb_get_geometry_reply_t> reply {static_cast<xcb_get_geometry_reply_t *>(wait_for_reply(connection, cookie.sequence)), &std::free};
      if (!reply || !reply->width || !reply->height) {
        return std::nullopt;
      }
      return desktop_t {display, reply->width, reply->height};
    }

    const xcb_screen_t *first_screen(xcb_connection_t *connection) {
      const auto *setup = xcb_get_setup(connection);
      const auto screens = xcb_setup_roots_iterator(setup);
      return screens.rem > 0 ? screens.data : nullptr;
    }
  }  // namespace

  std::optional<int> display_number(std::string_view display) {
    if (!display.starts_with(':')) {
      return std::nullopt;
    }
    display.remove_prefix(1);
    display = display.substr(0, display.find('.'));
    int number = 0;
    const auto [end, error] = std::from_chars(display.data(), display.data() + display.size(), number);
    if (error != std::errc {} || end != display.data() + display.size() || number < 0) {
      return std::nullopt;
    }
    return number;
  }

  std::vector<int> server_numbers(const std::filesystem::path &socket_dir, const unsigned uid) {
    std::vector<int> numbers;
    std::error_code ec;
    for (std::filesystem::directory_iterator it {socket_dir, ec}, end; !ec && it != end; it.increment(ec)) {
      const auto name = it->path().filename().string();
      struct stat info {};
      if (!name.starts_with('X') || lstat(it->path().c_str(), &info) != 0 || !S_ISSOCK(info.st_mode) || info.st_uid != uid) {
        continue;
      }
      if (const auto number = display_number(":" + name.substr(1))) {
        numbers.push_back(*number);
      }
    }
    std::ranges::sort(numbers);
    return numbers;
  }

  std::string find_cookie(const std::string_view file, const int number, const std::string_view host) {
    std::size_t pos = 0;
    bool ok = true;
    // Every field is a big-endian 16-bit length and that many bytes.
    const auto u16 = [&]() -> std::size_t {
      if (pos + 2 > file.size()) {
        ok = false;
        return 0;
      }
      const auto value = static_cast<std::size_t>(static_cast<unsigned char>(file[pos])) << 8 | static_cast<unsigned char>(file[pos + 1]);
      pos += 2;
      return value;
    };
    const auto field = [&]() -> std::string_view {
      const auto length = u16();
      if (!ok || pos + length > file.size()) {
        ok = false;
        return {};
      }
      const auto value = file.substr(pos, length);
      pos += length;
      return value;
    };

    const auto wanted = std::to_string(number);
    std::string fallback;
    while (ok && pos < file.size()) {
      u16();  // address family
      const auto address = field();
      const auto display = field();
      const auto name = field();
      const auto data = field();
      if (ok && name == COOKIE_NAME && (display.empty() || display == wanted)) {
        if (address == host) {
          return std::string {data};
        }
        if (fallback.empty()) {
          fallback = data;
        }
      }
    }
    return fallback;
  }

  std::optional<desktop_t> describe(const std::string &display, const std::string &xauthority) {
    const auto connection = open(display, xauthority);
    const auto *screen = connection ? first_screen(connection.get()) : nullptr;
    return screen ? size_of(connection.get(), screen->root, display) : std::nullopt;
  }

  std::vector<desktop_t> others(const std::vector<std::string> &skip) {
    std::vector<int> skipped;
    for (const auto &display : skip) {
      if (const auto number = display_number(display)) {
        skipped.push_back(*number);
      }
    }
    std::vector<desktop_t> desktops;
    for (const auto number : server_numbers(SOCKET_DIR, geteuid())) {
      if (std::ranges::contains(skipped, number)) {
        continue;
      }
      if (auto desktop = describe(":" + std::to_string(number))) {
        desktops.push_back(std::move(*desktop));
      }
    }
    return desktops;
  }

  std::optional<preview_frame_t> capture(const std::string &display, const std::string &xauthority) {
    const auto connection = open(display, xauthority);
    const auto *screen = connection ? first_screen(connection.get()) : nullptr;
    const auto size = screen ? size_of(connection.get(), screen->root, display) : std::nullopt;
    if (!size) {
      return std::nullopt;
    }

    const auto cookie = xcb_get_image(connection.get(), XCB_IMAGE_FORMAT_Z_PIXMAP, screen->root, 0, 0, size->width, size->height, ~0U);
    const reply_t<xcb_get_image_reply_t> image {static_cast<xcb_get_image_reply_t *>(wait_for_reply(connection.get(), cookie.sequence)), &std::free};
    const auto bytes = static_cast<std::size_t>(size->width) * size->height * 4;
    // Only the usual layout (32 bits per pixel, blue first); anything else would show wrong colours.
    if (!image || screen->root_depth < 24 || xcb_get_setup(connection.get())->image_byte_order != XCB_IMAGE_ORDER_LSB_FIRST ||
        static_cast<std::size_t>(xcb_get_image_data_length(image.get())) < bytes) {
      return std::nullopt;
    }
    preview_frame_t frame;
    frame.width = size->width;
    frame.height = size->height;
    const auto *data = xcb_get_image_data(image.get());
    frame.bgra.assign(data, data + bytes);
    return frame;
  }
}  // namespace platf::x11_desktops
