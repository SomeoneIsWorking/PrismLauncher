// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "gamepad/GamepadKeys.h"
#include "gamepad/PadSource.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <vector>

class QWidget;

namespace Gamepad {

// Turns controller input into the key presses Prism's widgets already handle, delivered to the focused widget of the
// active window, so the controller window and every dialog it opens work from a pad. Reads pads only while Prism is in
// front, unless a tool run listens without a window.
class Input final : public QObject {
    Q_OBJECT

   public:
    explicit Input(QObject* parent = nullptr);

    // A tool run's unmapped window has no focus; keys go to this widget instead and pads are read all the time.
    void listenWithoutFocus(QWidget* target);

   private:
    void applicationStateChanged(Qt::ApplicationState state);
    void poll();
    void feedDirection();
    void press(int key, bool repeat);
    QWidget* target() const;
    void resetHeld();

    PadSource m_source;
    QTimer m_timer;
    QElapsedTimer m_clock;
    QPointer<QWidget> m_unfocusedTarget;
    std::vector<PadEvent> m_events;
    std::vector<Direction> m_dpadHeld;
    StickDirection m_stick;
    DirectionRepeat m_repeat;
};

}  // namespace Gamepad
