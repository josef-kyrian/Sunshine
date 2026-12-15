/**
 * @file src/platform/linux/pipewire_capture_policy.h
 * @brief Configuration policies shared by PipeWire capture backends.
 */
#pragma once

// standard includes
#include <span>
#include <string_view>

namespace pipewire_capture_policy {
  /**
   * @brief Select variable or fixed PipeWire capture pacing.
   *
   * @param configured_mode User-selected mode: auto, fixed, or variable.
   * @param kwin_version Running KWin major, minor and micro versions, or an empty span.
   * @return True when variable capture should be requested.
   */
  constexpr bool request_variable_framerate(std::string_view configured_mode, std::span<const int> kwin_version) {
    if (configured_mode == "fixed") {
      return false;
    }
    if (configured_mode == "variable") {
      return true;
    }

    // Preserve the upstream automatic policy, including variable capture for other compositors.
    return kwin_version.size() < 3 || kwin_version[0] == 5 ||
           (kwin_version[0] == 6 && (kwin_version[1] < 7 || (kwin_version[1] == 7 && kwin_version[2] < 80)));
  }
  /**
   * @brief Buffer types offered during PipeWire format negotiation.
   */
  struct buffer_offer_t {
    bool dmabuf;  ///< Offer GPU DMA-BUF formats.
    bool memory;  ///< Offer system-memory formats.
  };

  /**
   * @brief Resolve the buffer policy without bypassing encoder or format requirements.
   *
   * @param configured_mode User-selected mode: auto, dmabuf, or memory.
   * @param encoder_supports_dmabuf Whether the encoder has a DMA-BUF capture path.
   * @param automatic_dmabuf_allowed Whether the automatic GPU heuristic permits DMA-BUF.
   * @param dmabuf_formats_available Whether supported DMA-BUF formats with modifiers were discovered.
   * @return Buffer types to offer. An empty offer means the requested mode is unavailable.
   */
  constexpr buffer_offer_t select_buffer_offer(std::string_view configured_mode, bool encoder_supports_dmabuf, bool automatic_dmabuf_allowed, bool dmabuf_formats_available) {
    const bool dmabuf_available = encoder_supports_dmabuf && dmabuf_formats_available;
    if (configured_mode == "dmabuf") {
      // Explicit DMA-BUF overrides the GPU heuristic but not actual prerequisites.
      return {dmabuf_available, false};
    }
    if (configured_mode == "memory") {
      return {false, true};
    }
    return {dmabuf_available && automatic_dmabuf_allowed, true};
  }
}  // namespace pipewire_capture_policy
