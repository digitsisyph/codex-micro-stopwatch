// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstdint>

namespace voice_chat_shortcut {

// The ChatGPT Voice settings must register this same accelerator as the
// global Voice Chat hotkey. Three modifiers keep it clear of normal editing
// shortcuts while remaining representable by a standard BLE keyboard report.
constexpr char kAccelerator[] = "Control+Option+Command+V";
constexpr std::uint8_t kModifier = 0x01 | 0x04 | 0x08;
constexpr std::uint8_t kKeyV = 0x19;

using Report = std::array<std::uint8_t, 8>;

constexpr Report report(bool pressed) {
  return pressed ? Report{kModifier, 0x00, kKeyV, 0x00, 0x00, 0x00, 0x00,
                          0x00}
                 : Report{};
}

}  // namespace voice_chat_shortcut
