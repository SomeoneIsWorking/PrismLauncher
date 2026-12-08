// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/GamepadToolRun.h"

#include "gamepad/GamepadWindow.h"

#include <QApplication>
#include <QColor>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QList>
#include <QPainter>
#include <QPixmap>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <utility>

namespace Gamepad {

namespace {
constexpr int g_width = 1280;
constexpr int g_height = 800;
const QColor g_empty(0x17, 0x1a, 0x22);
const QColor g_outline(0x6b, 0x73, 0x86);

QString nameOf(const QWidget* window)
{
    const QString title = window->windowTitle();
    return title.isEmpty() ? QString::fromLatin1(window->metaObject()->className()) : title;
}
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
        case QEvent::Show:
            if (widget->isWindow()) {
                std::erase(m_shown, widget);
                m_shown.emplace_back(widget);
                frameAfter(QStringLiteral("%1 opened").arg(nameOf(widget)));
                activateTopmost();
            }
            break;
        case QEvent::Hide:
            if (widget->isWindow()) {
                std::erase(m_shown, widget);
                frameAfter(QStringLiteral("%1 closed").arg(nameOf(widget)));
                activateTopmost();
            }
            break;
        case QEvent::KeyRelease:
            // The controller window reports its own changes; a dialog's are seen here.
            if (widget->window() != m_window) {
                const auto* key = static_cast<QKeyEvent*>(event);
                frameAfter(QStringLiteral("key %1 in %2").arg(QKeySequence(key->key()).toString(), nameOf(widget->window())));
            }
            break;
        default:
            break;
    }
    return false;
}

void ToolRun::activateTopmost()
{
    if (m_activationPending) {
        return;
    }
    m_activationPending = true;
    QTimer::singleShot(0, this, [this] {
        m_activationPending = false;
        std::erase_if(m_shown, [](const QPointer<QWidget>& shown) { return shown.isNull() || !shown->isVisible(); });
        QWidget* top = QApplication::activePopupWidget();
        if (!top && !m_shown.empty()) {
            top = m_shown.back();
        }
        if (top) {
            // No window manager maps these windows, so the tool run activates them as one would.
            QApplication::setActiveWindow(top);
        }
    });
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
    QPixmap frame;
    if (m_window && m_window->isVisible()) {
        frame = m_window->grab();
    } else {
        frame = QPixmap(g_width, g_height);
        frame.fill(g_empty);
    }
    const QPoint origin = m_window ? m_window->geometry().topLeft() : QPoint();
    QPainter painter(&frame);
    painter.setPen(g_outline);
    QList<QWidget*> dialogs;
    for (QWidget* top : QApplication::topLevelWidgets()) {
        if (top != m_window && top->isVisible()) {
            dialogs.append(top);
        }
    }
    // The active window is drawn last, on top, as the player sees it.
    std::ranges::stable_partition(dialogs, [](const QWidget* top) { return top != QApplication::activeWindow(); });
    for (QWidget* top : dialogs) {
        QRect area = top->geometry().translated(-origin);
        if (!frame.rect().contains(area)) {
            area.moveCenter(frame.rect().center());
        }
        painter.drawPixmap(area.topLeft(), top->grab());
        painter.drawRect(area.adjusted(-1, -1, 0, 0));
    }
    painter.end();
    const QString path = QDir(m_framesDir).filePath(QStringLiteral("frame-%1.png").arg(m_frameIndex++, 4, 10, QLatin1Char('0')));
    const bool written = frame.save(path);
    qInfo().noquote() << "Gamepad: frame" << path << (written ? "written" : "NOT written") << "after" << what;
}

}  // namespace Gamepad
