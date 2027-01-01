---
id: 0014
title: Controller shelf ignores the pad after a game ends
status: open
symptom: After Cobblemon quits, the shelf is shown with A Play and B Quit, and no button does anything
state_items: [S016, S017, S020]
tags: [gamepad, focus]
created: 2027-01-01
updated: 2027-01-01
---

# Controller shelf ignores the pad after a game ends

The user, 2027-01-01, on the Ally: Cobblemon could not be played because the controller interface got stuck.

Observed on the Ally (Flatpak 578d09b6, through openSU): A launched Cobblemon at 28.584 s, a second A at 28.904 s
opened "Kill Minecraft?", Esc closed it at 42.852 s, the game's window took focus at 52.663 s and the game ended
cleanly at 84.7 s. The shelf came back and took no press after that. X gave the shelf's window the input focus
(`GetInputFocus` and `GAMESCOPE_FOCUSED_WINDOW`), while the main thread woke 4 times in 3 s, so the 16 ms pad poll
of `Gamepad::Input` was stopped: Qt did not count the application as active.

Expected: the shelf takes the pad as soon as the game has ended.

## What is known

- Not every time: in the next session on the same build the shelf took A 0.6 s after Cobblemon ended.
- The stuck session is the only one seen where "Kill Minecraft?" was open while the launch went on. It was opened by a
  second A, which no longer stops a game (issue 0015). Whether that question is the cause is not proven.
- Not reproduced 2027-01-01 by a small Qt 6.10.3 program around the shipping `GamepadDialogs.cpp` in a headless
  Gamescope: no question, question alone, progress dialogs under and over it, touches on the shelf, Esc before and
  after the game took focus, and a game window that was unmapped, destroyed, outlived or dropped with its process.
- Qt drops a returning focus when a modal window blocks the shelf (`QXcbWindow::doFocusIn`,
  `relayFocusToModalWindow`).

The log now says what reaches Qt: each "Gamepad: X focus in/out" with Qt's state, focus and modal window
(`Gamepad::Window::nativeEvent`), and each "Gamepad: application" change (`Gamepad::Input`). The next stuck session's
`PrismLauncher-0.log` tells a focus event that never came from one that Qt dropped.

Way out of a stuck shelf without the power button: openSU's Guide menu, Close game.
