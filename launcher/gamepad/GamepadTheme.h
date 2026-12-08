// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QRgb>

// The controller interface's look, shared by the shelf (Gamepad::Window) and its dialogs (Gamepad::Dialogs).
namespace Gamepad::Theme {

inline constexpr QRgb backgroundTop = qRgb(0x17, 0x1a, 0x22);
inline constexpr QRgb backgroundBottom = qRgb(0x22, 0x28, 0x36);
inline constexpr QRgb tile = qRgb(0x27, 0x2d, 0x3b);
inline constexpr QRgb tileSelected = qRgb(0x33, 0x3b, 0x4e);
inline constexpr QRgb accent = qRgb(0x7c, 0xc4, 0x5a);
inline constexpr QRgb text = qRgb(0xf2, 0xf4, 0xf8);
inline constexpr QRgb textDim = qRgb(0xa4, 0xab, 0xbb);
inline constexpr QRgb buttonA = qRgb(0x4f, 0xb0, 0x4a);
inline constexpr QRgb buttonB = qRgb(0xd9, 0x4a, 0x4a);
inline constexpr QRgb buttonMenu = qRgb(0x6b, 0x73, 0x86);
inline constexpr QRgb running = qRgb(0x3d, 0x9b, 0xe9);

// One design unit is 1/800 of the screen height; the shelf and the dialogs share it.
inline constexpr double unitsPerScreenHeight = 800.0;

}  // namespace Gamepad::Theme
