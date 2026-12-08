// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include <vector>

class QWidget;

namespace Gamepad {

class Window;

// A tool run of the controller interface (--gamepad-frames). From startup on, every Prism window stays unmapped and is
// activated the way a window manager would, and each settled frame is written to a folder as a PNG: the controller
// window with any open dialog drawn over it where the player would see it.
class ToolRun final : public QObject {
    Q_OBJECT

   public:
    explicit ToolRun(QString framesDir, QObject* parent = nullptr);
    ~ToolRun() override;

    ToolRun(const ToolRun&) = delete;
    ToolRun& operator=(const ToolRun&) = delete;
    ToolRun(ToolRun&&) = delete;
    ToolRun& operator=(ToolRun&&) = delete;

    void show(Window* window);
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    void frameAfter(const QString& what);
    void writeFrame();
    void activateTopmost();

    QString m_framesDir;
    QPointer<Window> m_window;
    // Shown windows, oldest first; the last one still shown is the one a window manager would have activated.
    std::vector<QPointer<QWidget>> m_shown;
    int m_frameIndex = 0;
    QStringList m_pending;
    bool m_activationPending = false;
};

}  // namespace Gamepad
