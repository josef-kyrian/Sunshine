/**
 * @file tests/unit/platform/linux/test_pipewire_capture_policy.cpp
 * @brief Tests for configurable PipeWire capture policies.
 */

// test includes
#include "../../../tests_common.h"

// standard includes
#include <array>

// local includes
#include <src/platform/linux/pipewire_capture_policy.h>

TEST(PipeWireCapturePolicy, AutomaticFrameRateUsesUpstreamVersionHeuristic) {
  using pipewire_capture_policy::request_variable_framerate;
  EXPECT_TRUE(request_variable_framerate("auto", {}));
  EXPECT_TRUE(request_variable_framerate("auto", std::array {5, 27, 0}));
  EXPECT_TRUE(request_variable_framerate("auto", std::array {6, 4, 5}));
  EXPECT_TRUE(request_variable_framerate("auto", std::array {6, 7, 79}));
  EXPECT_FALSE(request_variable_framerate("auto", std::array {6, 7, 80}));
  EXPECT_FALSE(request_variable_framerate("auto", std::array {6, 8, 0}));
  EXPECT_FALSE(request_variable_framerate("auto", std::array {7, 0, 0}));
}

TEST(PipeWireCapturePolicy, ExplicitFrameRateOverridesCompositorVersion) {
  using pipewire_capture_policy::request_variable_framerate;
  EXPECT_FALSE(request_variable_framerate("fixed", {}));
  EXPECT_FALSE(request_variable_framerate("fixed", std::array {6, 4, 5}));
  EXPECT_TRUE(request_variable_framerate("variable", {}));
  EXPECT_TRUE(request_variable_framerate("variable", std::array {6, 8, 0}));
}
