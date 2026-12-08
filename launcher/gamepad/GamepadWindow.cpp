// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/GamepadWindow.h"

#include "Application.h"
#include "BaseInstance.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/auth/AccountList.h"
#include "tasks/Task.h"

#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace Gamepad {

namespace {

// Layout in design units; one unit is 1/800 of the window height.
constexpr double g_tileWidth = 210.0;
constexpr double g_tileHeight = 250.0;
constexpr double g_tileGap = 30.0;
constexpr double g_shelfTop = 150.0;
constexpr double g_sideMargin = 90.0;
constexpr int g_scrollMs = 160;
constexpr int g_toolWidth = 1280;
constexpr int g_toolHeight = 800;

const QColor g_backgroundTop(0x17, 0x1a, 0x22);
const QColor g_backgroundBottom(0x22, 0x28, 0x36);
const QColor g_tile(0x27, 0x2d, 0x3b);
const QColor g_tileSelected(0x33, 0x3b, 0x4e);
const QColor g_accent(0x7c, 0xc4, 0x5a);
const QColor g_text(0xf2, 0xf4, 0xf8);
const QColor g_textDim(0xa4, 0xab, 0xbb);
const QColor g_buttonA(0x4f, 0xb0, 0x4a);
const QColor g_buttonB(0xd9, 0x4a, 0x4a);
const QColor g_buttonMenu(0x6b, 0x73, 0x86);
const QColor g_running(0x3d, 0x9b, 0xe9);

QFont fontOf(double pixels, bool bold)
{
    QFont font;
    font.setPixelSize(std::max(1, static_cast<int>(std::lround(pixels))));
    font.setBold(bold);
    return font;
}

}  // namespace

Window::Window(QString framesDir, QWidget* parent) : QWidget(parent), m_framesDir(std::move(framesDir))
{
    setWindowTitle(tr("Prism Launcher"));
    setWindowIcon(APPLICATION->logo());
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_DeleteOnClose);

    m_scrollAnimation.setDuration(m_framesDir.isEmpty() ? g_scrollMs : 0);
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

    if (m_framesDir.isEmpty()) {
        showFullScreen();
        activateWindow();
        return;
    }
    QDir().mkpath(m_framesDir);
    resize(g_toolWidth, g_toolHeight);
    ensurePolished();
    changed(QStringLiteral("opened"));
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
            if (!running && m_framesDir.isEmpty()) {
                raise();
                activateWindow();
            }
            changed(running ? QStringLiteral("%1 running").arg(instance->name()) : QStringLiteral("%1 stopped").arg(instance->name()));
        }));
    }
}

void Window::select(int index)
{
    if (m_ids.isEmpty()) {
        m_selected = 0;
        m_selectedDescription.clear();
        return;
    }
    index = std::clamp(index, 0, static_cast<int>(m_ids.size()) - 1);
    if (index == m_selected) {
        return;
    }
    m_selected = index;
    BaseInstance* instance = selectedInstance();
    m_selectedDescription = instance ? instance->getStatusbarDescription() : QString();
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

double Window::unit() const
{
    return height() / 800.0;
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
    if (instance->isRunning()) {
        APPLICATION->kill(instance);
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
    if (m_framesDir.isEmpty()) {
        return;
    }
    // Written once the event that caused it has finished, so the frame shows the settled state.
    QTimer::singleShot(0, this, [this, what] { writeFrame(what); });
}

void Window::writeFrame(const QString& what)
{
    const QString path = QDir(m_framesDir).filePath(QStringLiteral("frame-%1.png").arg(m_frameIndex++, 4, 10, QLatin1Char('0')));
    const bool written = grab().save(path);
    qInfo().noquote() << "Gamepad: frame" << path << (written ? "written" : "NOT written") << "after" << what;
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

        if (instance->isRunning()) {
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
    const BaseInstance* instance = selectedInstance();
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
                     m_selectedDescription);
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
    if (!m_cards.empty()) {
        hints = {
            { .glyph = QStringLiteral("A"), .color = g_buttonA, .label = tr("Select") },
            { .glyph = QStringLiteral("B"), .color = g_buttonB, .label = tr("Back") },
        };
    } else {
        const BaseInstance* selected = selectedInstance();
        const bool running = runningInstance() != nullptr;
        const QString primary = selected && selected->isRunning() ? tr("Stop") : tr("Play");
        hints = {
            { .glyph = QStringLiteral("A"), .color = g_buttonA, .label = primary },
            { .glyph = QStringLiteral("B"), .color = g_buttonB, .label = running ? tr("Stop game") : tr("Quit") },
            { .glyph = QStringLiteral("\u2261"), .color = g_buttonMenu, .label = tr("Menu") },
        };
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
