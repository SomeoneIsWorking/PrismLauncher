// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>

#include <vector>

class QEvent;
class QWidget;

namespace Gamepad {

// Hosts every other Prism window in controller mode inside the shelf: they stay unmapped, the newest one shown is the
// application's active window so pad keys reach it, and the shelf draws it over itself. A compositor that fills the
// screen with the focused window (gamescope) only ever sees the shelf. Dialogs are styled like the shelf.
class Dialogs final : public QObject {
    Q_OBJECT

   public:
    // toolRun: nothing is ever focused, so windows are activated without waiting for the compositor's focus.
    Dialogs(QWidget* shelf, bool toolRun);
    ~Dialogs() override;

    Dialogs(const Dialogs&) = delete;
    Dialogs& operator=(const Dialogs&) = delete;
    Dialogs(Dialogs&&) = delete;
    Dialogs& operator=(Dialogs&&) = delete;

    // The window the player sees over the shelf, or nullptr.
    QWidget* top() const;

   signals:
    // A window opened or closed, or a key changed one; what names it.
    void changed(const QString& what);
    // The top window's contents changed.
    void contentsChanged();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    bool hosts(const QWidget* widget) const;
    void activateTop();

    QWidget* m_shelf;
    bool m_toolRun;
    // Shown windows, oldest first.
    std::vector<QPointer<QWidget>> m_shown;
    bool m_activationPending = false;
};

}  // namespace Gamepad
