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

TEST(PipeWireCapturePolicy, AutomaticBufferOfferPreservesHybridHeuristic) {
  using pipewire_capture_policy::select_buffer_offer;
  const auto pure_gpu = select_buffer_offer("auto", true, true, true);
  EXPECT_TRUE(pure_gpu.dmabuf);
  EXPECT_TRUE(pure_gpu.memory);

  const auto hybrid_gpu = select_buffer_offer("auto", true, false, true);
  EXPECT_FALSE(hybrid_gpu.dmabuf);
  EXPECT_TRUE(hybrid_gpu.memory);

  const auto no_formats = select_buffer_offer("auto", true, true, false);
  EXPECT_FALSE(no_formats.dmabuf);
  EXPECT_TRUE(no_formats.memory);

  const auto software = select_buffer_offer("auto", false, true, true);
  EXPECT_FALSE(software.dmabuf);
  EXPECT_TRUE(software.memory);
}

TEST(PipeWireCapturePolicy, ForcedDmabufOverridesHybridHeuristicWithoutMemoryFallback) {
  using pipewire_capture_policy::select_buffer_offer;
  const auto hybrid_gpu = select_buffer_offer("dmabuf", true, false, true);
  EXPECT_TRUE(hybrid_gpu.dmabuf);
  EXPECT_FALSE(hybrid_gpu.memory);

  const auto unavailable = select_buffer_offer("dmabuf", true, true, false);
  EXPECT_FALSE(unavailable.dmabuf);
  EXPECT_FALSE(unavailable.memory);

  const auto software = select_buffer_offer("dmabuf", false, true, true);
  EXPECT_FALSE(software.dmabuf);
  EXPECT_FALSE(software.memory);
}

TEST(PipeWireCapturePolicy, ForcedMemoryNeverOffersDmabuf) {
  using pipewire_capture_policy::select_buffer_offer;
  const auto gpu = select_buffer_offer("memory", true, true, true);
  EXPECT_FALSE(gpu.dmabuf);
  EXPECT_TRUE(gpu.memory);
}
