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
}  // namespace pipewire_capture_policy
