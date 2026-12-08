// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QtGlobal>

#include <cstdint>
#include <optional>

class QWidget;

namespace Gamepad {

// Pad controls in SDL's positional naming; South is A on Xbox layouts.
enum class Button : std::uint8_t {
    South,
    East,
    West,
    North,
    Back,
    Start,
    LeftShoulder,
    RightShoulder,
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight,
};

enum class Direction : std::uint8_t { Up, Down, Left, Right };

inline constexpr int g_stickPressThreshold = 16000;
inline constexpr int g_stickReleaseThreshold = 8000;
inline constexpr qint64 g_repeatDelayMs = 380;
inline constexpr qint64 g_repeatIntervalMs = 90;

// The Qt key a button stands for. South depends on the receiver: Qt buttons activate on Space, everything else on Return.
std::optional<int> keyFor(Button button, const QWidget* target);
int keyFor(Direction direction);
std::optional<Direction> directionOf(Button button);

// The left stick as one held direction, with hysteresis so a resting stick near the threshold does not chatter.
class StickDirection {
   public:
    std::optional<Direction> update(int x, int y);
    std::optional<Direction> held() const { return m_held; }

   private:
    std::optional<Direction> m_held;
};

// Auto-repeat for one held direction: the first press at once, then after the delay at a fixed interval.
class DirectionRepeat {
   public:
    // Returns the direction to emit now, if any; repeat tells whether it is an auto-repeat.
    std::optional<Direction> update(std::optional<Direction> held, qint64 nowMs, bool* repeat);

   private:
    std::optional<Direction> m_held;
    qint64 m_nextAt = 0;
};

}  // namespace Gamepad
