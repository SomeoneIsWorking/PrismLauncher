// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/GamepadWindow.h"

#include "Application.h"
#include "BaseInstance.h"
#include "InstanceList.h"
#include "gamepad/GamepadDialogs.h"
#include "gamepad/GamepadTheme.h"
#include "icons/IconList.h"
#include "minecraft/auth/AccountList.h"
#include "tasks/Task.h"

#include <QCloseEvent>
#include <QDebug>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QScreen>

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

#if defined(Q_OS_LINUX) && __has_include(<xcb/xcb.h>)
#include <xcb/xcb.h>
#define GAMEPAD_LOGS_X_FOCUS
#endif

namespace Gamepad {

namespace {

// Layout in design units (Theme::unitsPerScreenHeight).
constexpr double g_tileWidth = 210.0;
constexpr double g_tileHeight = 250.0;
constexpr double g_tileGap = 30.0;
constexpr double g_shelfTop = 150.0;
constexpr double g_sideMargin = 90.0;
constexpr int g_scrollMs = 160;
constexpr int g_spinnerTurnMs = 1000;

const QColor g_backgroundTop(Theme::backgroundTop);
const QColor g_backgroundBottom(Theme::backgroundBottom);
const QColor g_tile(Theme::tile);
const QColor g_tileSelected(Theme::tileSelected);
const QColor g_accent(Theme::accent);
const QColor g_text(Theme::text);
const QColor g_textDim(Theme::textDim);
const QColor g_buttonA(Theme::buttonA);
const QColor g_buttonB(Theme::buttonB);
const QColor g_buttonMenu(Theme::buttonMenu);
const QColor g_running(Theme::running);

QFont fontOf(double pixels, bool bold)
{
    QFont font;
    font.setPixelSize(std::max(1, static_cast<int>(std::lround(pixels))));
    font.setBold(bold);
    return font;
}

}  // namespace

Window::Window(bool toolRun, QWidget* parent) : QWidget(parent), m_toolRun(toolRun), m_dialogs(new Dialogs(this, toolRun))
{
    setWindowTitle(tr("Prism Launcher"));
    setWindowIcon(APPLICATION->logo());
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_DeleteOnClose);

    m_spinnerAnimation.setStartValue(0.0);
    m_spinnerAnimation.setEndValue(360.0);
    m_spinnerAnimation.setDuration(g_spinnerTurnMs);
    m_spinnerAnimation.setLoopCount(-1);
    connect(&m_spinnerAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_spinnerAngle = value.toDouble();
        update();
    });
    connect(qApp, &QGuiApplication::applicationStateChanged, this, &Window::applicationStateChanged);
    connect(m_dialogs, &Dialogs::changed, this, &Window::changed);
    connect(m_dialogs, &Dialogs::contentsChanged, this, qOverload<>(&Window::update));

    m_scrollAnimation.setDuration(toolRun ? 0 : g_scrollMs);
    m_scrollAnimation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_scrollAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_scroll = value.toDouble();
        update();
    });

    const auto* instances = APPLICATION->instances();
    connect(instances, &QAbstractItemModel::rowsInserted, this, &Window::rebuild);
    connect(instances, &QAbstractItemModel::rowsRemoved, this, &Window::rebuild);
    connect(instances, &QAbstractItemModel::modelReset, this, &Window::rebuild);
    connect(instances, &QAbstractItemModel::dataChanged, this, [this] { changed(QStringLiteral("instance data")); });
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, [this] { changed(QStringLiteral("account")); });
    rebuild();
}

void Window::rebuild()
{
    const QString previous = m_selected < m_ids.size() ? m_ids.at(m_selected) : QString();
    const auto* instances = APPLICATION->instances();
    std::vector<BaseInstance*> sorted;
    sorted.reserve(instances->count());
    for (int i = 0; i < instances->count(); ++i) {
        sorted.push_back(instances->at(i));
    }
    std::ranges::stable_sort(sorted, [](const BaseInstance* a, const BaseInstance* b) {
        if (a->lastLaunch() != b->lastLaunch()) {
            return a->lastLaunch() > b->lastLaunch();
        }
        return QString::localeAwareCompare(a->name(), b->name()) < 0;
    });
    m_ids.clear();
    for (const BaseInstance* instance : sorted) {
        m_ids.append(instance->id());
    }
    watchInstances();
    const int kept = previous.isEmpty() ? 0 : static_cast<int>(std::max<qsizetype>(0, m_ids.indexOf(previous)));
    m_selected = -1;
    select(kept);
    m_scrollAnimation.stop();
    m_scroll = scrollTarget();
    changed(QStringLiteral("instances listed"));
}

void Window::watchInstances()
{
    for (const auto& connection : m_instanceConnections) {
        disconnect(connection);
    }
    m_instanceConnections.clear();
    const auto* instances = APPLICATION->instances();
    for (const QString& id : m_ids) {
        const BaseInstance* instance = instances->getInstanceById(id);
        m_instanceConnections.push_back(connect(instance, &BaseInstance::runningStatusChanged, this, [this, instance](bool running) {
            if (running) {
                m_gameWindowShown = false;
            } else {
                raise();
                activateWindow();
            }
            updateSpinner();
            changed(running ? QStringLiteral("%1 running").arg(instance->name()) : QStringLiteral("%1 stopped").arg(instance->name()));
        }));
    }
}

void Window::select(int index)
{
    if (m_ids.isEmpty()) {
        m_selected = 0;
        return;
    }
    index = std::clamp(index, 0, static_cast<int>(m_ids.size()) - 1);
    if (index == m_selected) {
        return;
    }
    m_selected = index;
    m_scrollAnimation.stop();
    m_scrollAnimation.setStartValue(m_scroll);
    m_scrollAnimation.setEndValue(scrollTarget());
    m_scrollAnimation.start();
}

BaseInstance* Window::selectedInstance() const
{
    if (m_selected < 0 || m_selected >= m_ids.size()) {
        return nullptr;
    }
    return APPLICATION->instances()->getInstanceById(m_ids.at(m_selected));
}

BaseInstance* Window::runningInstance() const
{
    const auto* instances = APPLICATION->instances();
    for (const QString& id : m_ids) {
        BaseInstance* instance = instances->getInstanceById(id);
        if (instance && instance->isRunning()) {
            return instance;
        }
    }
    return nullptr;
}

bool Window::starting(const BaseInstance* instance) const
{
    return instance->isRunning() && !m_gameWindowShown;
}

void Window::applicationStateChanged(Qt::ApplicationState state)
{
    if (state == Qt::ApplicationActive || m_gameWindowShown || !runningInstance()) {
        return;
    }
    qInfo() << "Gamepad: the game's window took focus";
    m_gameWindowShown = true;
    updateSpinner();
    changed(QStringLiteral("game window shown"));
}

void Window::updateSpinner()
{
    const BaseInstance* running = runningInstance();
    // A tool run draws the spinner still so its frames settle.
    if (running && starting(running) && !m_toolRun) {
        if (m_spinnerAnimation.state() != QAbstractAnimation::Running) {
            m_spinnerAnimation.start();
        }
    } else {
        m_spinnerAnimation.stop();
    }
}

double Window::unit() const
{
    return height() / Theme::unitsPerScreenHeight;
}

double Window::scrollTarget() const
{
    // Keeps the selected tile one tile in from the left edge once the shelf is longer than the screen.
    const double step = g_tileWidth + g_tileGap;
    const double visible = (width() / unit()) - (2 * g_sideMargin);
    const double content = (static_cast<double>(m_ids.size()) * step) - g_tileGap;
    const double maxScroll = std::max(0.0, content - visible);
    return std::clamp((m_selected - 1) * step, 0.0, maxScroll);
}

void Window::keyPressEvent(QKeyEvent* event)
{
    const int key = event->key();
    const bool accept = key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space;
    if (!m_cards.empty()) {
        Card& card = m_cards.back();
        if (key == Qt::Key_Up || key == Qt::Key_Down) {
            const int count = static_cast<int>(card.items.size());
            card.selected = std::clamp(card.selected + (key == Qt::Key_Up ? -1 : 1), 0, count - 1);
            changed(QStringLiteral("card row %1").arg(card.selected));
        } else if (accept && !event->isAutoRepeat()) {
            const int picked = card.selected;
            const auto pick = card.pick;
            popCard();
            if (pick) {
                pick(picked);
            }
        } else if (key == Qt::Key_Escape && !event->isAutoRepeat()) {
            popCard();
        }
        return;
    }
    switch (key) {
        case Qt::Key_Left:
        case Qt::Key_Right:
            select(m_selected + (key == Qt::Key_Left ? -1 : 1));
            changed(QStringLiteral("selected %1").arg(m_selected));
            return;
        case Qt::Key_Escape:
            if (!event->isAutoRepeat()) {
                if (BaseInstance* running = runningInstance()) {
                    APPLICATION->kill(running);
                } else {
                    askQuit();
                }
            }
            return;
        case Qt::Key_Menu:
            if (!event->isAutoRepeat()) {
                openMenu();
            }
            return;
        default:
            break;
    }
    if (accept && !event->isAutoRepeat()) {
        activateSelected();
        return;
    }
    QWidget::keyPressEvent(event);
}

void Window::activateSelected()
{
    BaseInstance* instance = selectedInstance();
    if (!instance) {
        return;
    }
    // The button that starts a game never stops it: it is pressed again while the game loads.
    if (instance->isRunning()) {
        return;
    }
    if (const BaseInstance* running = runningInstance()) {
        pushCard(tr("%1 is running").arg(running->name()), tr("Stop it before playing another instance."), QStringList(tr("OK")));
        return;
    }
    qInfo() << "Gamepad: launching" << instance->id();
    APPLICATION->launch(instance);
    changed(QStringLiteral("launch %1").arg(instance->name()));
}

void Window::present()
{
    // Gamescope, which hosts Painted Wall's games, ignores a full-screen request: no frame and the screen's size cover it.
    setWindowFlag(Qt::FramelessWindowHint);
    setGeometry(screen()->geometry());
    showFullScreen();
    activateWindow();
}

void Window::launchFinished(BaseInstance* instance, Task::State state, const QString& reason)
{
    if (state == Task::State::Succeeded || state == Task::State::AbortedByUser) {
        return;
    }
    const QString body = reason.isEmpty() ? tr("The launch did not finish.") : reason;
    pushCard(tr("%1 stopped").arg(instance->name()), body, QStringList(tr("OK")));
}

void Window::openMenu()
{
    QStringList items;
    std::vector<std::function<void()>> actions;
    if (APPLICATION->accounts()->count() > 1) {
        items << tr("Switch account");
        actions.emplace_back([this] { openAccounts(); });
    }
    items << tr("Quit Prism Launcher");
    actions.emplace_back([this] { askQuit(); });
    items << tr("Back");
    actions.emplace_back([] {});
    pushCard(tr("Menu"), QString(), items, 0, [actions](int row) { actions.at(row)(); });
}

void Window::openAccounts()
{
    auto* accounts = APPLICATION->accounts();
    QStringList items;
    int current = 0;
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        items << account->profileName();
        if (account == accounts->defaultAccount()) {
            current = i;
        }
    }
    pushCard(tr("Play as"), QString(), items, current, [accounts](int row) { accounts->setDefaultAccount(accounts->at(row)); });
}

void Window::askQuit()
{
    const QStringList choices{ tr("Quit"), tr("Cancel") };
    pushCard(tr("Quit Prism Launcher?"), QString(), choices, 1, [this](int row) {
        if (row == 0) {
            close();
        }
    });
}

void Window::pushCard(const QString& title, const QString& body, const QStringList& items, int selected, std::function<void(int)> pick)
{
    Card card;
    card.title = title;
    card.body = body;
    card.items = items;
    card.selected = selected;
    card.pick = std::move(pick);
    m_cards.push_back(std::move(card));
    changed(QStringLiteral("card %1").arg(title));
}

void Window::popCard()
{
    if (!m_cards.empty()) {
        m_cards.pop_back();
        changed(QStringLiteral("card closed"));
    }
}

void Window::changed(const QString& what)
{
    update();
    emit settled(what);
}

bool Window::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
#ifdef GAMEPAD_LOGS_X_FOCUS
    // Issue 0014: X gave the shelf the focus and Qt stayed inactive.
    if (eventType == "xcb_generic_event_t") {
        const auto* event = static_cast<const xcb_focus_in_event_t*>(message);
        const int type = event->response_type & 0x7f;
        if (type == XCB_FOCUS_IN || type == XCB_FOCUS_OUT) {
            qInfo() << "Gamepad: X focus" << (type == XCB_FOCUS_IN ? "in" : "out") << "detail" << event->detail << "mode" << event->mode
                    << "application" << QGuiApplication::applicationState() << "focus" << QGuiApplication::focusWindow() << "modal"
                    << QGuiApplication::modalWindow();
        }
    }
#endif
    return QWidget::nativeEvent(eventType, message, result);
}

void Window::closeEvent(QCloseEvent* event)
{
    emit isClosing();
    event->accept();
}

void Window::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    QLinearGradient background(0, 0, 0, height());
    background.setColorAt(0, g_backgroundTop);
    background.setColorAt(1, g_backgroundBottom);
    painter.fillRect(rect(), background);

    paintHeader(painter);
    paintShelf(painter);
    paintDetails(painter);
    for (const Card& card : m_cards) {
        paintCard(painter, card);
    }
    if (QWidget* hosted = m_dialogs->top()) {
        paintHosted(painter, *hosted);
    }
    paintHints(painter);
}

void Window::paintHeader(QPainter& painter)
{
    const double u = unit();
    const QRectF logo(g_sideMargin * u, 40 * u, 56 * u, 56 * u);
    APPLICATION->logo().paint(&painter, logo.toRect());
    painter.setPen(g_text);
    painter.setFont(fontOf(34 * u, true));
    painter.drawText(QRectF(logo.right() + (18 * u), logo.top(), 600 * u, logo.height()), Qt::AlignVCenter | Qt::AlignLeft,
                     tr("Prism Launcher"));

    const auto account = APPLICATION->accounts()->defaultAccount();
    const QString who = account ? tr("Playing as %1").arg(account->profileName()) : tr("No account selected");
    painter.setPen(g_textDim);
    painter.setFont(fontOf(22 * u, false));
    painter.drawText(QRectF(width() - (700 * u) - (g_sideMargin * u), logo.top(), 700 * u, logo.height()),
                     Qt::AlignVCenter | Qt::AlignRight, who);
}

void Window::paintShelf(QPainter& painter)
{
    const double u = unit();
    if (m_ids.isEmpty()) {
        painter.setPen(g_textDim);
        painter.setFont(fontOf(28 * u, false));
        painter.drawText(QRectF(0, g_shelfTop * u, width(), g_tileHeight * u), Qt::AlignCenter,
                         tr("No instances yet. Create one in Prism Launcher on the desktop."));
        return;
    }
    const auto* instances = APPLICATION->instances();
    const auto* icons = APPLICATION->icons();
    const double step = g_tileWidth + g_tileGap;
    for (int i = 0; i < m_ids.size(); ++i) {
        const double x = (g_sideMargin + (i * step) - m_scroll) * u;
        if (x > width() || x + (g_tileWidth * u) < 0) {
            continue;
        }
        const BaseInstance* instance = instances->getInstanceById(m_ids.at(i));
        if (!instance) {
            continue;
        }
        const bool selected = i == m_selected;
        const double grow = selected ? 10.0 : 0.0;
        const QRectF tile((x - (grow * u)), (g_shelfTop - grow) * u, (g_tileWidth + (2 * grow)) * u, (g_tileHeight + (2 * grow)) * u);

        QPainterPath shape;
        shape.addRoundedRect(tile, 18 * u, 18 * u);
        painter.fillPath(shape, selected ? g_tileSelected : g_tile);
        if (selected) {
            painter.setPen(QPen(g_accent, 4 * u));
            painter.drawPath(shape);
        }

        const double iconSize = 120 * u;
        const QRectF iconRect(tile.center().x() - (iconSize / 2), tile.top() + (34 * u), iconSize, iconSize);
        icons->getIcon(instance->iconKey()).paint(&painter, iconRect.toRect());

        painter.setPen(g_text);
        painter.setFont(fontOf(21 * u, selected));
        const QRectF nameRect(tile.left() + (14 * u), iconRect.bottom() + (16 * u), tile.width() - (28 * u), 56 * u);
        painter.drawText(nameRect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, instance->name());

        if (starting(instance)) {
            const QRectF badge(tile.left() + (14 * u), tile.top() + (14 * u), 118 * u, 30 * u);
            QPainterPath pill;
            pill.addRoundedRect(badge, 15 * u, 15 * u);
            painter.fillPath(pill, g_running);
            const QRectF ring(badge.left() + (9 * u), badge.top() + (7 * u), 16 * u, 16 * u);
            painter.setPen(QPen(g_text, 3 * u, Qt::SolidLine, Qt::RoundCap));
            // Qt angles are in 1/16 degree, counter-clockwise; minus turns the arc clockwise.
            painter.drawArc(ring, static_cast<int>(-m_spinnerAngle * 16), 270 * 16);
            painter.setFont(fontOf(16 * u, true));
            painter.drawText(badge.adjusted(30 * u, 0, 0, 0), Qt::AlignCenter, tr("Starting"));
        } else if (instance->isRunning()) {
            const QRectF badge(tile.left() + (14 * u), tile.top() + (14 * u), 96 * u, 30 * u);
            QPainterPath pill;
            pill.addRoundedRect(badge, 15 * u, 15 * u);
            painter.fillPath(pill, g_running);
            painter.setPen(g_text);
            painter.setFont(fontOf(16 * u, true));
            painter.drawText(badge, Qt::AlignCenter, tr("Running"));
        }
    }
}

void Window::paintDetails(QPainter& painter)
{
    BaseInstance* instance = selectedInstance();
    if (!instance) {
        return;
    }
    const double u = unit();
    const double top = (g_shelfTop + g_tileHeight + 70) * u;
    const double width = this->width() - (2 * g_sideMargin * u);
    painter.setPen(g_text);
    painter.setFont(fontOf(40 * u, true));
    painter.drawText(QRectF(g_sideMargin * u, top, width, 56 * u), Qt::AlignLeft | Qt::AlignVCenter, instance->name());
    painter.setPen(g_textDim);
    painter.setFont(fontOf(22 * u, false));
    painter.drawText(QRectF(g_sideMargin * u, top + (64 * u), width, 90 * u), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                     instance->getStatusbarDescription());
}

void Window::paintHints(QPainter& painter)
{
    const double u = unit();
    struct Hint {
        QString glyph;
        QColor color;
        QString label;
    };
    std::vector<Hint> hints;
    if (!m_cards.empty() || m_dialogs->top()) {
        hints = {
            { .glyph = QStringLiteral("A"), .color = g_buttonA, .label = tr("Select") },
            { .glyph = QStringLiteral("B"), .color = g_buttonB, .label = tr("Back") },
        };
    } else {
        const BaseInstance* selected = selectedInstance();
        const bool running = runningInstance() != nullptr;
        if (!selected || !selected->isRunning()) {
            hints.push_back({ .glyph = QStringLiteral("A"), .color = g_buttonA, .label = tr("Play") });
        }
        hints.push_back({ .glyph = QStringLiteral("B"), .color = g_buttonB, .label = running ? tr("Stop game") : tr("Quit") });
        hints.push_back({ .glyph = QStringLiteral("\u2261"), .color = g_buttonMenu, .label = tr("Menu") });
    }
    const double baseline = height() - (64 * u);
    double x = width() - (g_sideMargin * u);
    painter.setFont(fontOf(22 * u, false));
    const QFontMetricsF labels(painter.font());
    for (const Hint& hint : std::ranges::reverse_view(hints)) {
        const double labelWidth = labels.horizontalAdvance(hint.label);
        x -= labelWidth;
        painter.setPen(g_text);
        painter.setFont(fontOf(22 * u, false));
        painter.drawText(QRectF(x, baseline - (20 * u), labelWidth, 40 * u), Qt::AlignVCenter | Qt::AlignLeft, hint.label);
        const double diameter = 38 * u;
        x -= diameter + (10 * u);
        const QRectF circle(x, baseline - (diameter / 2), diameter, diameter);
        painter.setPen(Qt::NoPen);
        painter.setBrush(hint.color);
        painter.drawEllipse(circle);
        painter.setPen(g_text);
        painter.setFont(fontOf(20 * u, true));
        painter.drawText(circle, Qt::AlignCenter, hint.glyph);
        x -= 36 * u;
    }
    painter.setBrush(Qt::NoBrush);
}

void Window::paintHosted(QPainter& painter, QWidget& hosted)
{
    const double u = unit();
    painter.fillRect(rect(), QColor(0, 0, 0, 150));
    const QPixmap contents = hosted.grab();
    const QSizeF size = contents.deviceIndependentSize();
    const double pad = 32 * u;
    const double titleHeight = hosted.windowTitle().isEmpty() ? 0.0 : 64 * u;
    const QRectF box((width() - size.width()) / 2 - pad, (height() - size.height() - titleHeight) / 2 - pad, size.width() + (2 * pad),
                     size.height() + titleHeight + (2 * pad));
    QPainterPath shape;
    shape.addRoundedRect(box, 20 * u, 20 * u);
    painter.fillPath(shape, g_tile);
    painter.setPen(g_text);
    painter.setFont(fontOf(30 * u, true));
    painter.drawText(QRectF(box.left() + pad, box.top() + (pad / 2), box.width() - (2 * pad), titleHeight),
                     Qt::AlignLeft | Qt::AlignVCenter, hosted.windowTitle());
    painter.drawPixmap(QPointF(box.left() + pad, box.top() + pad + titleHeight), contents);
}

void Window::paintCard(QPainter& painter, const Card& card)
{
    const double u = unit();
    painter.fillRect(rect(), QColor(0, 0, 0, 150));
    const double cardWidth = 560 * u;
    const double rowHeight = 60 * u;
    painter.setFont(fontOf(22 * u, false));
    const QRectF bodyBounds =
        card.body.isEmpty()
            ? QRectF()
            : painter.fontMetrics().boundingRect(QRect(0, 0, static_cast<int>(cardWidth - (64 * u)), 10000), Qt::TextWordWrap, card.body);
    const double bodyHeight = card.body.isEmpty() ? 0.0 : bodyBounds.height() + (20 * u);
    const double cardHeight = (96 * u) + bodyHeight + (static_cast<double>(card.items.size()) * rowHeight) + (28 * u);
    const QRectF box((width() - cardWidth) / 2, (height() - cardHeight) / 2, cardWidth, cardHeight);
    QPainterPath shape;
    shape.addRoundedRect(box, 20 * u, 20 * u);
    painter.fillPath(shape, g_tile);

    painter.setPen(g_text);
    painter.setFont(fontOf(30 * u, true));
    painter.drawText(QRectF(box.left() + (32 * u), box.top() + (24 * u), box.width() - (64 * u), 52 * u), Qt::AlignLeft | Qt::AlignVCenter,
                     card.title);
    double y = box.top() + (88 * u);
    if (!card.body.isEmpty()) {
        painter.setPen(g_textDim);
        painter.setFont(fontOf(22 * u, false));
        painter.drawText(QRectF(box.left() + (32 * u), y, box.width() - (64 * u), bodyBounds.height()), Qt::AlignLeft | Qt::TextWordWrap,
                         card.body);
        y += bodyHeight;
    }
    for (int i = 0; i < card.items.size(); ++i) {
        const QRectF row(box.left() + (16 * u), y, box.width() - (32 * u), rowHeight - (6 * u));
        if (i == card.selected) {
            QPainterPath highlight;
            highlight.addRoundedRect(row, 12 * u, 12 * u);
            painter.fillPath(highlight, g_tileSelected);
            painter.setPen(QPen(g_accent, 3 * u));
            painter.drawPath(highlight);
        }
        painter.setPen(g_text);
        painter.setFont(fontOf(24 * u, i == card.selected));
        painter.drawText(row.adjusted(20 * u, 0, -20 * u, 0), Qt::AlignLeft | Qt::AlignVCenter, card.items.at(i));
        y += rowHeight;
    }
}

}  // namespace Gamepad
