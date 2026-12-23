/**
 * @file tests/unit/test_crash_reports.cpp
 * @brief Tests for client crash report storage, pruning and rate limiting.
 */
#include "../tests_common.h"

// standard includes
#include <filesystem>
#include <stdexcept>
#include <string>

// local includes
#include <src/crash_reports.h>

namespace fs = std::filesystem;

namespace {
  struct temp_dir_t {
    fs::path path = fs::temp_directory_path() / ("nova-crash-reports-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()) + "-" + ::testing::UnitTest::GetInstance()->current_test_info()->name());

    temp_dir_t() {
      fs::remove_all(path);
    }

    ~temp_dir_t() {
      std::error_code ec;
      fs::remove_all(path, ec);
    }
  };

  std::chrono::system_clock::time_point at(int seconds) {
    return std::chrono::sys_days {std::chrono::year {2026} / 10 / 17} + std::chrono::seconds {seconds};
  }
}  // namespace

TEST(CrashReportsTest, StoresStampsAndLists) {
  temp_dir_t t;
  const auto name = crash_reports::store(t.path, R"({"kind":"crash","app_version":"0.4.4","device":"Pixel 7","message":"boom\nat x","client_name":"spoof"})", "Tablet", at(5));
  EXPECT_TRUE(name.starts_with("20261017-000005-000-"));

  const auto list = crash_reports::list(t.path);
  ASSERT_EQ(list.size(), 1u);
  EXPECT_EQ(list[0]["file"], name);
  EXPECT_EQ(list[0]["client_name"], "Tablet");  // the host's name, not the client's claim
  EXPECT_EQ(list[0]["message"], "boom");  // first line only
  EXPECT_EQ(list[0]["received_at"], "2026-10-17T00:00:05.000Z");

  const auto full = crash_reports::read(t.path, name);
  ASSERT_TRUE(full);
  EXPECT_NE(full->find("at x"), std::string::npos);
}

TEST(CrashReportsTest, CutsLongMessagesBetweenCharacters) {
  temp_dir_t t;
  // 199 letters, then a two-byte character across the 200-byte limit.
  crash_reports::store(t.path, R"({"message":")" + std::string(199, 'a') + "\u00e9 tail\"}", "d", at(0));
  const auto list = crash_reports::list(t.path);
  ASSERT_EQ(list.size(), 1u);
  EXPECT_EQ(list[0]["message"], std::string(199, 'a'));
  EXPECT_NO_THROW(static_cast<void>(list.dump()));
}

TEST(CrashReportsTest, RejectsBadBodiesAndNames) {
  temp_dir_t t;
  EXPECT_THROW(crash_reports::store(t.path, "[1,2]", "d", at(0)), std::invalid_argument);
  EXPECT_THROW(crash_reports::store(t.path, "not json", "d", at(0)), std::invalid_argument);
  EXPECT_THROW(crash_reports::store(t.path, std::string(crash_reports::kMaxBytes + 1, ' '), "d", at(0)), std::invalid_argument);
  EXPECT_FALSE(crash_reports::read(t.path, "../nova-host.conf"));
  EXPECT_FALSE(crash_reports::read(t.path, "20261017-000005-000-abcdef.json"));
  EXPECT_TRUE(crash_reports::list(t.path).empty());
}

TEST(CrashReportsTest, KeepsOnlyTheNewest) {
  temp_dir_t t;
  for (int i = 0; i < static_cast<int>(crash_reports::kKeepFiles) + 3; ++i) {
    crash_reports::store(t.path, R"({"kind":"error"})", "d", at(i));
  }
  const auto list = crash_reports::list(t.path);
  ASSERT_EQ(list.size(), crash_reports::kKeepFiles);
  EXPECT_TRUE(list[0]["file"].get<std::string>().starts_with("20261017-000142-"));  // newest first (102 s)
  EXPECT_TRUE(list.back()["file"].get<std::string>().starts_with("20261017-000003-"));  // 0..2 pruned
}

TEST(CrashReportsTest, RateLimitsPerDevice) {
  const auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < crash_reports::kPerWindow; ++i) {
    EXPECT_TRUE(crash_reports::allow("rate-a", t0));
  }
  EXPECT_FALSE(crash_reports::allow("rate-a", t0));
  EXPECT_TRUE(crash_reports::allow("rate-b", t0));
  EXPECT_TRUE(crash_reports::allow("rate-a", t0 + crash_reports::kWindow));
}
