// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QMetaObject>
#include <QString>
#include <QStringList>
#include <QVariantAnimation>
#include <QWidget>

#include "tasks/Task.h"

#include <functional>
#include <vector>

class BaseInstance;

namespace Gamepad {

// The controller interface: every instance on one shelf, most recently played first. A plays the selected instance,
// B quits (or asks to kill the running game), Menu opens account switching and quit. While Minecraft runs the window stays
// behind it and comes back to the front when the game exits.
class Window final : public QWidget {
    Q_OBJECT

   public:
    // A tool run (Gamepad::ToolRun) moves the shelf without animation, so every settled frame is final.
    explicit Window(bool toolRun, QWidget* parent = nullptr);

    // Shows the window over the whole screen and brings it to the front.
    void present();

    // Reports a launch that ended, for the error card. Called by the application's launch owner.
    void launchFinished(BaseInstance* instance, Task::State state, const QString& reason);
    // Moves the shelf to this instance, for a launch requested on the command line.
    void selectInstance(const QString& id);

   signals:
    void isClosing();
    // Something the player sees changed; what names it for tool-run frames.
    void settled(const QString& what);

   protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

   private:
    struct Card {
        QString title;
        QString body;
        QStringList items;
        int selected = 0;
        std::function<void(int)> pick;
    };

    void rebuild();
    void watchInstances();
    void select(int index);
    void activateSelected();
    void openMenu();
    void openAccounts();
    void askQuit();
    void pushCard(const QString& title,
                  const QString& body,
                  const QStringList& items,
                  int selected = 0,
                  std::function<void(int)> pick = {});
    void popCard();
    void changed(const QString& what);
    BaseInstance* selectedInstance() const;
    BaseInstance* runningInstance() const;
    double unit() const;
    double scrollTarget() const;

    void paintHeader(QPainter& painter);
    void paintShelf(QPainter& painter);
    void paintDetails(QPainter& painter);
    void paintHints(QPainter& painter);
    void paintCard(QPainter& painter, const Card& card);

    QStringList m_ids;
    int m_selected = 0;
    QString m_selectedDescription;
    double m_scroll = 0.0;
    QVariantAnimation m_scrollAnimation;
    std::vector<Card> m_cards;
    std::vector<QMetaObject::Connection> m_instanceConnections;
};

}  // namespace Gamepad
