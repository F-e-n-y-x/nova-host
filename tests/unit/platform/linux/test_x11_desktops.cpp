/**
 * @file tests/unit/platform/linux/test_x11_desktops.cpp
 * @brief Tests for src/platform/linux/x11_desktops.*.
 */
#if defined(__linux__) && defined(SUNSHINE_BUILD_X11)
  #include "../../../tests_common.h"

  #include <src/platform/linux/nic.h>
  #include <src/platform/linux/x11_desktops.h>

  #include <cstdlib>
  #include <fstream>
  #include <string>
  #include <sys/socket.h>
  #include <sys/un.h>
  #include <unistd.h>

namespace {
  namespace fs = std::filesystem;
  using namespace platf::x11_desktops;

  struct temp_dir_t {
    fs::path path;

    temp_dir_t() {
      std::string name = (fs::temp_directory_path() / "nova-x11.XXXXXX").string();
      path = mkdtemp(name.data());
    }

    ~temp_dir_t() {
      std::error_code ec;
      fs::remove_all(path, ec);
    }
  };

  std::string entry(const std::string &address, const std::string &number, const std::string &name, const std::string &data) {
    std::string out {'\1', '\0'};
    for (const auto &field : {address, number, name, data}) {
      out += static_cast<char>(field.size() >> 8);
      out += static_cast<char>(field.size() & 0xff);
      out += field;
    }
    return out;
  }
}  // namespace

TEST(X11Desktops, ReadsDisplayNumbers) {
  EXPECT_EQ(display_number(":1"), 1);
  EXPECT_EQ(display_number(":20.0"), 20);
  EXPECT_FALSE(display_number("HDMI-0"));
  EXPECT_FALSE(display_number(":"));
  EXPECT_FALSE(display_number(":1x"));
  EXPECT_FALSE(display_number("host:1"));
}

TEST(X11Desktops, FindsTheCookieOfItsDisplay) {
  const std::string kind = "MIT-MAGIC-COOKIE-1";
  const auto file = entry("old-name", "1", kind, "stale") + entry("pc", "0", kind, "zero") + entry("pc", "1", "OTHER", "x") + entry("pc", "1", kind, "one");
  EXPECT_EQ(find_cookie(file, 1, "pc"), "one");
  EXPECT_EQ(find_cookie(file, 0, "pc"), "zero");
  EXPECT_EQ(find_cookie(file, 1, "renamed"), "stale");
  EXPECT_EQ(find_cookie(file, 2, "pc"), "");
  // A cut-off file must not be read past its end.
  for (std::size_t length = 0; length < file.size(); ++length) {
    find_cookie(std::string_view {file}.substr(0, length), 1, "pc");
  }
}

TEST(X11Desktops, ListsOnlySocketsOfThisUser) {
  const temp_dir_t dir;
  std::ofstream {dir.path / "X5"} << "not a socket";
  for (const auto *name : {"X12", "X3", "Xfoo"}) {
    const int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un address {};
    address.sun_family = AF_UNIX;
    const auto path = (dir.path / name).string();
    path.copy(address.sun_path, sizeof(address.sun_path) - 1);
    ASSERT_EQ(bind(fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)), 0);
    close(fd);
  }
  EXPECT_EQ(server_numbers(dir.path, geteuid()), (std::vector {3, 12}));
  EXPECT_TRUE(server_numbers(dir.path, geteuid() + 1).empty());
  EXPECT_TRUE(server_numbers(dir.path / "missing", geteuid()).empty());
}

TEST(X11Desktops, AMissingServerIsNotAnError) {
  EXPECT_FALSE(describe(":4093"));
  EXPECT_FALSE(capture(":4093"));
}

TEST(X11Desktops, TakesAPictureOfARunningDesktop) {
  const auto *display = std::getenv("DISPLAY");
  if (!display || !display_number(display)) {
    GTEST_SKIP() << "needs an X server";
  }
  const auto desktop = describe(display);
  ASSERT_TRUE(desktop);
  const auto frame = capture(display);
  ASSERT_TRUE(frame);
  EXPECT_EQ(frame->width, desktop->width);
  EXPECT_EQ(frame->height, desktop->height);
  EXPECT_EQ(frame->bgra.size(), static_cast<std::size_t>(desktop->width) * desktop->height * 4);
}

TEST(NicWakeup, ReadsTheKernelSwitchWithoutRoot) {
  const temp_dir_t dir;
  fs::create_directories(dir.path / "eth0/device/power");
  EXPECT_FALSE(platf::nic::wakeup_enabled(dir.path, "eth0").has_value());
  std::ofstream {dir.path / "eth0/device/power/wakeup"} << "enabled\n";
  EXPECT_EQ(platf::nic::wakeup_enabled(dir.path, "eth0"), true);
  std::ofstream {dir.path / "eth0/device/power/wakeup"} << "disabled\n";
  EXPECT_EQ(platf::nic::wakeup_enabled(dir.path, "eth0"), false);
}
#endif
