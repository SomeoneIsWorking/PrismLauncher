// SPDX-License-Identifier: GPL-3.0-only

#include "gamepad/GamepadKeys.h"

#include <QCheckBox>
#include <QListWidget>
#include <QPushButton>
#include <QTest>

using Gamepad::Button;
using Gamepad::Direction;

class GamepadKeysTest : public QObject {
    Q_OBJECT

   private slots:
    void southActivatesButtonsWithSpaceAndOthersWithReturn()
    {
        QPushButton push;
        QCheckBox check;
        QListWidget list;
        QCOMPARE(Gamepad::keyFor(Button::South, &push), std::optional<int>(Qt::Key_Space));
        QCOMPARE(Gamepad::keyFor(Button::South, &check), std::optional<int>(Qt::Key_Space));
        QCOMPARE(Gamepad::keyFor(Button::South, &list), std::optional<int>(Qt::Key_Return));
        QCOMPARE(Gamepad::keyFor(Button::South, nullptr), std::optional<int>(Qt::Key_Return));
    }

    void otherButtonsMapToNavigationKeys()
    {
        QCOMPARE(Gamepad::keyFor(Button::East, nullptr), std::optional<int>(Qt::Key_Escape));
        QCOMPARE(Gamepad::keyFor(Button::Start, nullptr), std::optional<int>(Qt::Key_Menu));
        QCOMPARE(Gamepad::keyFor(Button::RightShoulder, nullptr), std::optional<int>(Qt::Key_Tab));
        QCOMPARE(Gamepad::keyFor(Button::LeftShoulder, nullptr), std::optional<int>(Qt::Key_Backtab));
        QVERIFY(!Gamepad::keyFor(Button::West, nullptr));
        QCOMPARE(Gamepad::directionOf(Button::DpadLeft), std::optional<Direction>(Direction::Left));
        QVERIFY(!Gamepad::directionOf(Button::South));
    }

    void stickHasHysteresis()
    {
        Gamepad::StickDirection stick;
        QVERIFY(!stick.update(Gamepad::g_stickPressThreshold - 1, 0));
        QCOMPARE(stick.update(Gamepad::g_stickPressThreshold, 0), std::optional<Direction>(Direction::Right));
        // Between the two thresholds a held direction stays held.
        QCOMPARE(stick.update(Gamepad::g_stickReleaseThreshold + 1, 0), std::optional<Direction>(Direction::Right));
        QVERIFY(!stick.update(Gamepad::g_stickReleaseThreshold - 1, 0));
        QCOMPARE(stick.update(0, -20000), std::optional<Direction>(Direction::Up));
        QCOMPARE(stick.update(-30000, 20000), std::optional<Direction>(Direction::Left));
    }

    void heldDirectionRepeatsAfterDelay()
    {
        Gamepad::DirectionRepeat repeat;
        bool isRepeat = true;
        QCOMPARE(repeat.update(Direction::Down, 0, &isRepeat), std::optional<Direction>(Direction::Down));
        QVERIFY(!isRepeat);
        QVERIFY(!repeat.update(Direction::Down, Gamepad::g_repeatDelayMs - 1, &isRepeat));
        QCOMPARE(repeat.update(Direction::Down, Gamepad::g_repeatDelayMs, &isRepeat), std::optional<Direction>(Direction::Down));
        QVERIFY(isRepeat);
        QVERIFY(!repeat.update(Direction::Down, Gamepad::g_repeatDelayMs + Gamepad::g_repeatIntervalMs - 1, &isRepeat));
        QVERIFY(repeat.update(Direction::Down, Gamepad::g_repeatDelayMs + Gamepad::g_repeatIntervalMs, &isRepeat));
        // A new direction is pressed at once; letting go emits nothing.
        QCOMPARE(repeat.update(Direction::Left, 1000, &isRepeat), std::optional<Direction>(Direction::Left));
        QVERIFY(!isRepeat);
        QVERIFY(!repeat.update(std::nullopt, 1001, &isRepeat));
    }
};

QTEST_MAIN(GamepadKeysTest)

#include "GamepadKeys_test.moc"
