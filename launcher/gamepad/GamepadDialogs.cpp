// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/GamepadDialogs.h"

#include "gamepad/GamepadTheme.h"

#include <QApplication>
#include <QColor>
#include <QEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QScreen>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <ranges>

namespace Gamepad {

namespace {

QString css(QRgb colour)
{
    return QColor(colour).name();
}

QString styleSheet(const QScreen& screen)
{
    const double u = screen.geometry().height() / Theme::unitsPerScreenHeight;
    const auto px = [u](double units) { return QString::number(std::lround(units * u)) + QStringLiteral("px"); };
    return QStringLiteral(
               "QDialog, QMessageBox { background: %1; }"
               "QDialog QWidget, QMessageBox QWidget { color: %2; font-size: %8; }"
               "QDialog QLabel, QMessageBox QLabel { background: transparent; }"
               "QPushButton { background: %6; border: %10 solid %6; border-radius: %11; padding: %12 %13; min-width: %14; }"
               "QPushButton:focus { background: %4; border-color: %5; }"
               "QCheckBox:focus, QRadioButton:focus { color: %5; }"
               "QLineEdit, QListView, QTreeView, QTextEdit, QPlainTextEdit { background: %6; border: %10 solid %3; "
               "border-radius: %11; padding: %10; }"
               "QLineEdit:focus, QListView:focus, QTreeView:focus { border-color: %5; }"
               "QListView::item:selected, QTreeView::item:selected { background: %4; color: %2; }"
               "QProgressBar { background: %6; border: none; border-radius: %11; text-align: center; min-height: %9; }"
               "QProgressBar::chunk { background: %5; border-radius: %11; }"
               "QDialog QWidget:disabled { color: %7; }")
        .arg(css(Theme::tile), css(Theme::text), css(Theme::tileSelected), css(Theme::tileSelected), css(Theme::accent),
             css(Theme::backgroundTop), css(Theme::textDim), px(22), px(30))
        .arg(px(3), px(12), px(10), px(28), px(120));
}

QString nameOf(const QWidget* window)
{
    const QString title = window->windowTitle();
    return title.isEmpty() ? QString::fromLatin1(window->metaObject()->className()) : title;
}

}  // namespace

Dialogs::Dialogs(QWidget* shelf, bool toolRun) : QObject(shelf), m_shelf(shelf), m_toolRun(toolRun)
{
    if (const QScreen* screen = shelf->screen()) {
        qApp->setStyleSheet(styleSheet(*screen));
    }
    qApp->installEventFilter(this);
    // The compositor focusing the shelf makes it Qt's active window again, over an open dialog.
    connect(qApp, &QGuiApplication::focusWindowChanged, this, &Dialogs::activateTop);
}

Dialogs::~Dialogs()
{
    qApp->removeEventFilter(this);
}

QWidget* Dialogs::top() const
{
    for (const auto& shown : std::ranges::reverse_view(m_shown)) {
        if (shown && shown->isVisible()) {
            return shown;
        }
    }
    return nullptr;
}

bool Dialogs::hosts(const QWidget* widget) const
{
    // Popups and tool tips belong to the window they open over.
    const Qt::WindowType type = widget->windowType();
    return widget != m_shelf && (type == Qt::Window || type == Qt::Dialog);
}

bool Dialogs::eventFilter(QObject* watched, QEvent* event)
{
    auto* widget = qobject_cast<QWidget*>(watched);
    if (!widget) {
        return false;
    }
    switch (event->type()) {
        case QEvent::Polish:
            // Before the window is visible: set on a visible window, Qt redoes its show and lists a modal dialog twice.
            if (hosts(widget)) {
                widget->setAttribute(Qt::WA_DontShowOnScreen);
            }
            break;
        case QEvent::Show:
            if (hosts(widget)) {
                std::erase(m_shown, widget);
                m_shown.emplace_back(widget);
                activateTop();
                emit changed(QStringLiteral("%1 opened").arg(nameOf(widget)));
            }
            break;
        case QEvent::Hide:
            if (hosts(widget)) {
                std::erase(m_shown, widget);
                activateTop();
                emit changed(QStringLiteral("%1 closed").arg(nameOf(widget)));
            }
            break;
        case QEvent::UpdateRequest:
            if (widget == top()) {
                emit contentsChanged();
            }
            break;
        case QEvent::KeyRelease:
            if (widget->window() == top()) {
                const auto* key = static_cast<QKeyEvent*>(event);
                emit changed(QStringLiteral("key %1 in %2").arg(QKeySequence(key->key()).toString(), nameOf(widget->window())));
            }
            break;
        default:
            break;
    }
    return false;
}

void Dialogs::activateTop()
{
    if (m_activationPending) {
        return;
    }
    m_activationPending = true;
    QTimer::singleShot(0, this, [this] {
        m_activationPending = false;
        // While the game has the compositor's focus, Prism stays inactive.
        if (!m_toolRun && !QGuiApplication::focusWindow()) {
            return;
        }
        std::erase_if(m_shown, [](const QPointer<QWidget>& shown) { return shown.isNull() || !shown->isVisible(); });
        QWidget* active = QApplication::activePopupWidget();
        if (!active) {
            active = m_shown.empty() ? m_shelf : m_shown.back().data();
        }
        if (QApplication::activeWindow() != active) {
            // No window manager sees the hosted windows, so this activates them as one would.
            QApplication::setActiveWindow(active);
        }
    });
}

}  // namespace Gamepad
