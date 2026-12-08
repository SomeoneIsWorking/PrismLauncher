---
id: 0012
title: "Prism Launcher (Controller)" shows a black screen when launched from Painted Wall
status: open
symptom: Painted Wall launches the controller tile and the screen stays black; Painted Wall's in-game menu still opens over it
state_items: [S016, S018]
tags: [gamepad, painted-wall, wayland]
created: 2026-12-08
updated: 2026-12-09
---

# Black screen from the controller tile

The user, 2026-12-08, on the Ally (two photos, relayed by the fedora coordinator): the controller
tile showed a black screen. Painted Wall launched the "Prism Launcher (Controller)" tile and the
screen stayed fully black; Painted Wall's in-game menu (Resume / Keyboard / Close game) opened over
it, so Painted Wall saw the game as running.

At the time, `prismlauncher.real --gamepad` (pid 435250) had run for 48 s. Its newest
`PrismLauncher-0.log` read "Gamepad: SDL gamepad input ready", then "Controller interface shown" at
0.238 s, then "Component list update/resolve task failed. Reason: Some component metadata load
tasks failed" for Minecraft, a connected Xbox 360 Controller, and the metacache saved at 31 s,
with no error after it. Reported right after issue 0011.

Expected: the controller shelf fills the screen, as shown with Flatpak 60bb7635e6a5 (issue 0009).

## Cause

Reproduced 2026-12-08 on the Ally through Painted Wall's controller tile (Flatpak a8f84fc62c08):
the screen stays black. Prism painted the shelf at 23:21:35.63 and then idled, as the shelf only
repaints on input or instance changes. Painted Wall's capture of the stage reached "Gamescope's
stream is streaming" at 23:21:36.055, after that paint, and showed nothing until the next commit. One
injected pad Right ("Gamepad: key Right to Gamepad::Window") brought the full shelf on screen.
Prism draws correctly. The fault is in Painted Wall's stage capture, which shows only frames committed
after its stream connects, so any window that stops drawing before then stays black. Minecraft
hides it because it draws every frame. Handed to Painted Wall, which owns the capture. A periodic
repaint in Prism would be a bandaid and is not done.

Painted Wall tracks the capture fix as its issue 268 (a9048947). A run on 2026-12-09 01:37 (Painted Wall
7f9b1f80) showed the shelf, and the close logged "took 1502 frames from Gamescope, 0 of them marked
corrupted and dropped".
