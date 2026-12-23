/**
 * @file tests/unit/test_config.cpp
 * @brief Tests for Sunshine configuration persistence helpers.
 */

// test includes
#include "../tests_common.h"

// standard includes
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

// local includes
#include <src/config.h>
#include <src/file_handler.h>

using namespace std::literals;

using NvencPresetNameParam = std::pair<int, std::string_view>;

/**
 * @brief Parameterized coverage for FFmpeg's symbolic NVENC preset names.
 */
struct NvencPresetNameTest: testing::TestWithParam<NvencPresetNameParam> {};

TEST_P(NvencPresetNameTest, UsesStableSymbolicName) {
  const auto &[quality_preset, expected] = GetParam();

  EXPECT_EQ(expected, config::nv::ffmpeg_preset_from_quality(quality_preset));
}

INSTANTIATE_TEST_SUITE_P(
  NvencQualityPresets,
  NvencPresetNameTest,
  testing::Values(
    NvencPresetNameParam {1, "p1"sv},
    NvencPresetNameParam {2, "p2"sv},
    NvencPresetNameParam {3, "p3"sv},
    NvencPresetNameParam {4, "p4"sv},
    NvencPresetNameParam {5, "p5"sv},
    NvencPresetNameParam {6, "p6"sv},
    NvencPresetNameParam {7, "p7"sv}
  )
);

namespace {

  /**
   * @brief Fixture that redirects configuration persistence to a temporary file.
   */
  class ConfigPersistenceTest: public testing::Test {
  protected:
    /**
     * @brief Preserve the active config path and prepare an empty temporary path.
     */
    void SetUp() override {
      original_config_file_ = config::sunshine.config_file;
      original_gamepad_driver_ = config::input.gamepad_driver;
      config_file_ = std::filesystem::temp_directory_path() / "sunshine_test_config_persistence.conf";  // NOSONAR(cpp:S5443): safe for tests
      std::filesystem::remove(config_file_);
      config::sunshine.config_file = config_file_.string();
      config::input.gamepad_driver.clear();
    }

    /**
     * @brief Remove the temporary file and restore the active config path.
     */
    void TearDown() override {
      config::sunshine.config_file = std::move(original_config_file_);
      config::input.gamepad_driver = std::move(original_gamepad_driver_);
      std::filesystem::remove(config_file_);
    }

    /**
     * @brief Get the temporary configuration file used by the test.
     *
     * @return Temporary configuration file path.
     */
    const std::filesystem::path &config_file() const {
      return config_file_;
    }

  private:
    std::filesystem::path config_file_;  ///< Temporary configuration file used by the test.
    std::string original_config_file_;  ///< Active configuration path restored after each test.
    std::string original_gamepad_driver_;  ///< Gamepad driver preference restored after each test.
  };

}  // namespace

TEST_F(ConfigPersistenceTest, AppendsMissingOptionWithoutReplacingExistingText) {
  ASSERT_EQ(file_handler::write_file(config_file().string().c_str(), "# retained comment"), 0);

  EXPECT_TRUE(config::persist_config_option_if_missing("gamepad_driver", "all"));
  EXPECT_EQ(
    file_handler::read_file(config_file().string().c_str()),
    "# retained comment\ngamepad_driver = all\n"
  );

  EXPECT_FALSE(config::persist_config_option_if_missing("gamepad_driver", "virtualhid"));
  EXPECT_EQ(
    file_handler::read_file(config_file().string().c_str()),
    "# retained comment\ngamepad_driver = all\n"
  );
}

TEST_F(ConfigPersistenceTest, DoesNotReplaceAnExistingOption) {
  ASSERT_EQ(file_handler::write_file(config_file().string().c_str(), "gamepad_driver = vigembus\n"), 0);

  EXPECT_FALSE(config::persist_config_option_if_missing("gamepad_driver", "all"));
  EXPECT_EQ(file_handler::read_file(config_file().string().c_str()), "gamepad_driver = vigembus\n");
}

TEST_F(ConfigPersistenceTest, SelectsAllDriversOnlyForLicensedUsersWithoutAPreference) {
  EXPECT_FALSE(config::select_all_gamepad_drivers_if_licensed(false));
  EXPECT_TRUE(config::input.gamepad_driver.empty());
  EXPECT_TRUE(file_handler::read_file(config_file().string().c_str()).empty());

  EXPECT_TRUE(config::select_all_gamepad_drivers_if_licensed(true));
  EXPECT_EQ(config::input.gamepad_driver, config::GAMEPAD_DRIVER_ALL);
  EXPECT_EQ(file_handler::read_file(config_file().string().c_str()), "gamepad_driver = all\n");

  EXPECT_FALSE(config::select_all_gamepad_drivers_if_licensed(true));
  EXPECT_EQ(file_handler::read_file(config_file().string().c_str()), "gamepad_driver = all\n");
}

TEST(ConfigApplyLive, AppliesOnOffAndNumbersAndReturnsTheRest) {
  const auto bitrate = config::video.max_bitrate;
  const auto clipboard = config::input.clipboard_sync;
  const auto name = config::nvhttp.sunshine_name;

  const auto restart = config::apply_live({{"max_bitrate", "12345"}, {"clipboard_sync", "disabled"}, {"sunshine_name", "Changed"}, {"port", "50000"}});

  EXPECT_EQ(config::video.max_bitrate, 12345);
  EXPECT_FALSE(config::input.clipboard_sync);
  EXPECT_EQ(config::nvhttp.sunshine_name, name) << "strings wait for a restart";
  EXPECT_EQ(restart, (std::vector<std::string> {"port", "sunshine_name"}));

  config::apply_live({{"clipboard_sync", "enabled"}});
  EXPECT_TRUE(config::input.clipboard_sync);

  config::video.max_bitrate = bitrate;
  config::input.clipboard_sync = clipboard;
}

TEST(ConfigParse, DropsKeysTheWebUiOnlyReceives) {
  // Older web UIs saved getConfig's response fields back into the file.
  const auto vars = config::parse_config("username = fenyx\nplatform = linux\nstatus = true\nversion = 0.3.0\nport = 47989\n"sv);
  EXPECT_FALSE(vars.contains("username"));
  EXPECT_FALSE(vars.contains("platform"));
  EXPECT_FALSE(vars.contains("status"));
  EXPECT_FALSE(vars.contains("version"));
  EXPECT_EQ(vars.at("port"), "47989");
}

TEST(ConfigMerge, SavingKeepsCommentsAndUpdatesSettingsInPlace) {
  const auto current = "# my note\nport = 1\n\n# capture\nfps = [10,\n 20]\n\nold = 3\nusername = me\n"sv;
  const auto merged = config::merge_config(current, {{"fps", "[30]"}, {"port", "2"}, {"new", "5"}});
  EXPECT_EQ(merged, "# my note\nport = 2\n\n# capture\nfps = [30]\nnew = 5\n");
}

TEST(ConfigMerge, EmptyFileGetsEverySetting) {
  EXPECT_EQ(config::merge_config(""sv, {{"a", "1"}, {"b", "2"}}), "a = 1\nb = 2\n");
}
