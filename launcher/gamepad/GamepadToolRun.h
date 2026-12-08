// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

class QWidget;

namespace Gamepad {

class Window;

// A tool run of the controller interface (--gamepad-frames). From startup on, every Prism window stays unmapped, and each
// settled frame of the controller window, with any dialog it hosts drawn over it, is written to a folder as a PNG.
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

    QString m_framesDir;
    QPointer<Window> m_window;
    int m_frameIndex = 0;
    QStringList m_pending;
};

}  // namespace Gamepad
