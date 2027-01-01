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
