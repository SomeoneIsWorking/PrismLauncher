// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/GamepadInput.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QKeyEvent>
#include <QKeySequence>
#include <QWidget>

#include <vector>

namespace Gamepad {

namespace {
constexpr int g_pollIntervalMs = 16;
}

Input::Input(QObject* parent) : QObject(parent)
{
    m_clock.start();
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(g_pollIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &Input::poll);
    connect(qApp, &QGuiApplication::applicationStateChanged, this, &Input::applicationStateChanged);
    applicationStateChanged(QGuiApplication::applicationState());
}

void Input::listenWithoutFocus(QWidget* target)
{
    m_unfocusedTarget = target;
    m_timer.start();
}

void Input::applicationStateChanged(Qt::ApplicationState state)
{
    if (m_unfocusedTarget) {
        return;
    }
    qInfo() << "Gamepad: application" << state;
    if (state == Qt::ApplicationActive) {
        // Presses made while the game had the pad belong to the game.
        int stickX = 0;
        int stickY = 0;
        m_source.poll(m_events, stickX, stickY);
        resetHeld();
        m_timer.start();
    } else {
        m_timer.stop();
        resetHeld();
    }
}

void Input::resetHeld()
{
    m_dpadHeld.clear();
    m_stick = StickDirection();
    m_repeat = DirectionRepeat();
}

void Input::poll()
{
    int stickX = 0;
    int stickY = 0;
    m_source.poll(m_events, stickX, stickY);
    for (const PadEvent& event : m_events) {
        if (auto direction = directionOf(event.button)) {
            std::erase(m_dpadHeld, *direction);
            if (event.pressed) {
                m_dpadHeld.push_back(*direction);
            }
            // Fed per edge: a tap pressed and released within one poll still moves once.
            feedDirection();
            continue;
        }
        if (!event.pressed) {
            continue;
        }
        if (auto key = keyFor(event.button, target())) {
            press(*key, false);
        }
    }
    m_stick.update(stickX, stickY);
    feedDirection();
}

void Input::feedDirection()
{
    const auto held = m_dpadHeld.empty() ? m_stick.held() : std::optional<Direction>(m_dpadHeld.back());
    bool repeat = false;
    if (auto direction = m_repeat.update(held, m_clock.elapsed(), &repeat)) {
        press(keyFor(*direction), repeat);
    }
}

QWidget* Input::target() const
{
    if (QWidget* focused = QApplication::focusWidget()) {
        return focused;
    }
    if (QWidget* active = QApplication::activeWindow()) {
        return active;
    }
    return m_unfocusedTarget;
}

void Input::press(int key, bool repeat)
{
    QWidget* receiver = target();
    if (!receiver) {
        return;
    }
    if (!repeat) {
        qInfo().noquote() << "Gamepad: key" << QKeySequence(key).toString() << "to" << receiver->metaObject()->className();
    }
    const Qt::KeyboardModifiers modifiers = key == Qt::Key_Backtab ? Qt::ShiftModifier : Qt::NoModifier;
    QCoreApplication::postEvent(receiver, new QKeyEvent(QEvent::KeyPress, key, modifiers, QString(), repeat));
    QCoreApplication::postEvent(receiver, new QKeyEvent(QEvent::KeyRelease, key, modifiers, QString(), repeat));
}

}  // namespace Gamepad
