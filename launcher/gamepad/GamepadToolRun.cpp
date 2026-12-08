// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/GamepadToolRun.h"

#include "gamepad/GamepadWindow.h"

#include <QApplication>
#include <QColor>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QPixmap>
#include <QTimer>
#include <QWidget>

#include <utility>

namespace Gamepad {

namespace {
constexpr int g_width = 1280;
constexpr int g_height = 800;
const QColor g_empty(0x17, 0x1a, 0x22);
}  // namespace

ToolRun::ToolRun(QString framesDir, QObject* parent) : QObject(parent), m_framesDir(std::move(framesDir))
{
    QDir().mkpath(m_framesDir);
    qApp->installEventFilter(this);
}

ToolRun::~ToolRun()
{
    qApp->removeEventFilter(this);
}

void ToolRun::show(Window* window)
{
    m_window = window;
    connect(window, &Window::settled, this, &ToolRun::frameAfter);
    window->resize(g_width, g_height);
    window->show();
}

bool ToolRun::eventFilter(QObject* watched, QEvent* event)
{
    auto* widget = qobject_cast<QWidget*>(watched);
    if (!widget) {
        return false;
    }
    switch (event->type()) {
        case QEvent::Polish:
            // Before the window is visible: set on a visible window, Qt redoes its show and lists a modal dialog twice.
            if (widget->isWindow()) {
                widget->setAttribute(Qt::WA_DontShowOnScreen);
            }
            break;
        default:
            break;
    }
    return false;
}

void ToolRun::frameAfter(const QString& what)
{
    // Written once the events that caused it have finished, so the frame shows the settled state.
    if (m_pending.isEmpty()) {
        QTimer::singleShot(0, this, &ToolRun::writeFrame);
    }
    m_pending.append(what);
}

void ToolRun::writeFrame()
{
    const QString what = m_pending.join(QStringLiteral(", "));
    m_pending.clear();
    // The shelf draws any open dialog over itself (Gamepad::Dialogs).
    QPixmap frame;
    if (m_window && m_window->isVisible()) {
        frame = m_window->grab();
    } else {
        frame = QPixmap(g_width, g_height);
        frame.fill(g_empty);
    }
    const QString path = QDir(m_framesDir).filePath(QStringLiteral("frame-%1.png").arg(m_frameIndex++, 4, 10, QLatin1Char('0')));
    const bool written = frame.save(path);
    qInfo().noquote() << "Gamepad: frame" << path << (written ? "written" : "NOT written") << "after" << what;
}

}  // namespace Gamepad
