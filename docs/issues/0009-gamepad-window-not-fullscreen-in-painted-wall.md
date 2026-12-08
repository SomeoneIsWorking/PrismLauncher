---
id: 0009
title: Controller window opens as a small decorated window inside Painted Wall's gamescope stage
status: resolved
symptom: In Painted Wall the controller window has a title bar with window buttons and fills only the middle of the screen
state_items: [S016, S018]
tags: [gamepad, painted-wall, wayland]
created: 2026-12-08
updated: 2026-12-08
---

# Controller window not full screen in Painted Wall

Observed 2026-12-08 on the Ally: with "Prism Launcher (Controller)" opened from Painted Wall
(`POST /game/launch`), a screenshot of the session shows the shelf in a window about 1360 px wide
with a "Prism Launcher — Prism Launcher 12.0.10-main" title bar and minimize, maximize and close
buttons. Expected: the shelf fills the 1920x1080 screen with no window frame, as it does on the
desktop.

Painted Wall runs games in a headless gamescope stage (`gamescope --backend headless
--expose-wayland`). Prism inside it uses Qt's Wayland backend (`libqwayland`, `WAYLAND_DISPLAY`
from gamescope). `Application::showGamepadWindow` only calls `showFullScreen()`: gamescope's
Wayland server does not apply the full-screen request, so Qt keeps its default size and draws its
own decorations.

## Root cause and fix

Root cause: `Application::showGamepadWindow` relied on `showFullScreen()` alone, which gamescope's
Wayland server does not apply. Fix: `Gamepad::Window::present` also makes the window frameless and
gives it the screen's geometry before asking for full screen. Shown 2026-12-08 on the Ally with
Flatpak commit 60bb7635e6a5: in Painted Wall the shelf fills the 1920x1080 screen with no frame.
