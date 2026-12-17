// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <winrt/Windows.Gaming.Input.h>

namespace Jadyx {
// The 24 physical inputs in the order the PS2 bindings store them, 0 to 1 each.
inline std::array<double,24> Ps2PadInputs(const winrt::Windows::Gaming::Input::GamepadReading& reading) {
    using winrt::Windows::Gaming::Input::GamepadButtons;
    constexpr std::array physical{GamepadButtons::A,GamepadButtons::B,GamepadButtons::X,GamepadButtons::Y,
        GamepadButtons::LeftShoulder,GamepadButtons::RightShoulder,GamepadButtons::None,GamepadButtons::None,
        GamepadButtons::LeftThumbstick,GamepadButtons::RightThumbstick,GamepadButtons::View,GamepadButtons::Menu,
        GamepadButtons::DPadUp,GamepadButtons::DPadDown,GamepadButtons::DPadLeft,GamepadButtons::DPadRight};
    std::array<double,24> values{};
    for(std::size_t k=0;k<physical.size();++k)
        if(physical[k]!=GamepadButtons::None)values[k]=(reading.Buttons&physical[k])!=GamepadButtons::None?1.0:0.0;
    values[6]=reading.LeftTrigger; values[7]=reading.RightTrigger;
    values[16]=reading.LeftThumbstickY; values[17]=-reading.LeftThumbstickY;
    values[18]=-reading.LeftThumbstickX; values[19]=reading.LeftThumbstickX;
    values[20]=reading.RightThumbstickY; values[21]=-reading.RightThumbstickY;
    values[22]=-reading.RightThumbstickX; values[23]=reading.RightThumbstickX;
    return values;
}
}
