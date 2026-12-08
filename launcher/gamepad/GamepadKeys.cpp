// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/GamepadKeys.h"

#include <QAbstractButton>
#include <QWidget>

#include <cstdlib>

namespace Gamepad {

std::optional<int> keyFor(Button button, const QWidget* target)
{
    switch (button) {
        case Button::South:
            if (qobject_cast<const QAbstractButton*>(target)) {
                return Qt::Key_Space;
            }
            return Qt::Key_Return;
        case Button::East:
            return Qt::Key_Escape;
        case Button::Start:
            return Qt::Key_Menu;
        case Button::LeftShoulder:
            return Qt::Key_Backtab;
        case Button::RightShoulder:
            return Qt::Key_Tab;
        case Button::DpadUp:
            return Qt::Key_Up;
        case Button::DpadDown:
            return Qt::Key_Down;
        case Button::DpadLeft:
            return Qt::Key_Left;
        case Button::DpadRight:
            return Qt::Key_Right;
        case Button::West:
        case Button::North:
        case Button::Back:
            return std::nullopt;
    }
    return std::nullopt;
}

int keyFor(Direction direction)
{
    switch (direction) {
        case Direction::Up:
            return Qt::Key_Up;
        case Direction::Down:
            return Qt::Key_Down;
        case Direction::Left:
            return Qt::Key_Left;
        case Direction::Right:
            return Qt::Key_Right;
    }
    return Qt::Key_Up;
}

std::optional<Direction> directionOf(Button button)
{
    switch (button) {
        case Button::DpadUp:
            return Direction::Up;
        case Button::DpadDown:
            return Direction::Down;
        case Button::DpadLeft:
            return Direction::Left;
        case Button::DpadRight:
            return Direction::Right;
        default:
            return std::nullopt;
    }
}

std::optional<Direction> StickDirection::update(int x, int y)
{
    const int ax = std::abs(x);
    const int ay = std::abs(y);
    const int dominant = ax > ay ? ax : ay;
    const int threshold = m_held ? g_stickReleaseThreshold : g_stickPressThreshold;
    if (dominant < threshold) {
        m_held.reset();
        return m_held;
    }
    if (ax > ay) {
        m_held = x < 0 ? Direction::Left : Direction::Right;
    } else {
        m_held = y < 0 ? Direction::Up : Direction::Down;
    }
    return m_held;
}

std::optional<Direction> DirectionRepeat::update(std::optional<Direction> held, qint64 nowMs, bool* repeat)
{
    *repeat = false;
    if (held != m_held) {
        m_held = held;
        if (!held) {
            return std::nullopt;
        }
        m_nextAt = nowMs + g_repeatDelayMs;
        return held;
    }
    if (!held || nowMs < m_nextAt) {
        return std::nullopt;
    }
    m_nextAt = nowMs + g_repeatIntervalMs;
    *repeat = true;
    return held;
}

}  // namespace Gamepad
