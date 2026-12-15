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

/**
 * @brief Restore global settings after applying configuration text.
 */
class PipeWireConfigTest: public testing::Test {
protected:
  /**
   * @brief Start with the default PipeWire policies.
   */
  void SetUp() override {
    config::video.pipewire_capture_framerate = "auto";
    config::video.pipewire_buffer_type = "auto";
    // The parser initializes apps.json if the configured file does not exist.
    // Use a checked-in fixture so these tests do not depend on installed assets.
    config::stream.file_apps = SUNSHINE_SOURCE_DIR "/src_assets/linux/assets/apps.json";
    ASSERT_TRUE(std::filesystem::exists(config::stream.file_apps));
  }

  /**
   * @brief Restore all configuration state affected by the parser.
   */
  void TearDown() override {
    config::video = original_video;
    config::audio = original_audio;
    config::stream = original_stream;
    config::nvhttp = original_nvhttp;
    config::input = original_input;
    config::sunshine = original_sunshine;
    config::modified_config_settings = original_modified_config_settings;
  }

  config::video_t original_video {config::video};  ///< Original video configuration.
  config::audio_t original_audio {config::audio};  ///< Original audio configuration.
  config::stream_t original_stream {config::stream};  ///< Original stream configuration.
  config::nvhttp_t original_nvhttp {config::nvhttp};  ///< Original HTTP configuration.
  config::input_t original_input {config::input};  ///< Original input configuration.
  config::sunshine_t original_sunshine {config::sunshine};  ///< Original core configuration.
  decltype(config::modified_config_settings) original_modified_config_settings {config::modified_config_settings};  ///< Original modified settings.
};

TEST_F(PipeWireConfigTest, AcceptsAllSupportedOptions) {
  config::apply_config_for_test("pipewire_capture_framerate = fixed\npipewire_buffer_type = dmabuf\n");
  EXPECT_EQ(config::video.pipewire_capture_framerate, "fixed");
  EXPECT_EQ(config::video.pipewire_buffer_type, "dmabuf");

  config::apply_config_for_test("pipewire_capture_framerate = variable\npipewire_buffer_type = memory\n");
  EXPECT_EQ(config::video.pipewire_capture_framerate, "variable");
  EXPECT_EQ(config::video.pipewire_buffer_type, "memory");

  config::apply_config_for_test("pipewire_capture_framerate = auto\npipewire_buffer_type = auto\n");
  EXPECT_EQ(config::video.pipewire_capture_framerate, "auto");
  EXPECT_EQ(config::video.pipewire_buffer_type, "auto");
}

TEST_F(PipeWireConfigTest, MissingOrInvalidOptionsPreserveCurrentValues) {
  config::apply_config_for_test("");
  EXPECT_EQ(config::video.pipewire_capture_framerate, "auto");
  EXPECT_EQ(config::video.pipewire_buffer_type, "auto");

  config::apply_config_for_test("pipewire_capture_framerate = invalid\npipewire_buffer_type = invalid\n");
  EXPECT_EQ(config::video.pipewire_capture_framerate, "auto");
  EXPECT_EQ(config::video.pipewire_buffer_type, "auto");

  config::apply_config_for_test("pipewire_capture_framerate = fixed\npipewire_buffer_type = dmabuf\n");
  config::apply_config_for_test("pipewire_capture_framerate = invalid\npipewire_buffer_type = invalid\n");
  EXPECT_EQ(config::video.pipewire_capture_framerate, "fixed");
  EXPECT_EQ(config::video.pipewire_buffer_type, "dmabuf");
}
