---
id: 0013
title: Controller shelf shows a spinner while the game starts
status: done
created: 2026-12-08
---

# Spinner while the game starts

## Request

The user, 2026-12-08, on the Ally (photo relayed by the fedora coordinator; Fabulously Optimized
selected on the controller shelf): the tile reads as running while the game is still starting; it
should show a spinner or similar until the game's window appears, which it does without trouble.

The photo shows a blue "Running" badge on the tile and the hints "A Stop / B Stop game" while
Minecraft is still loading and has no window yet.

## Design

From the play until the game's window appears, the tile shows a turning arc and "Starting" in place
of the "Running" badge. The game's window appearing is read as Prism's application losing focus
(`QGuiApplication::applicationStateChanged`). That is the signal `Gamepad::Input` already uses to
leave the pad to the game. Once it leaves, the badge reads "Running" until the game ends. The arc animates
only during start-up; a tool run draws it still so its frames settle (`Gamepad::Window::updateSpinner`).

## Progress

- Request recorded.
- 2026-12-08 / 2026-12-09: built and shown on the Ally through Painted Wall (Flatpaks 15f10a09 and
  578d09b6). Supermarket-pack's tile showed the turning "Starting" badge from A until Prism logged
  "Gamepad: the game's window took focus" 21 s later, when Minecraft's loading screen came up; a
  "Kill Minecraft?" question in between left it turning.
