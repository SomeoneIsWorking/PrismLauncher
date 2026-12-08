---
id: 0012
title: "Prism Launcher (Controller)" shows a black screen when launched from Painted Wall
status: open
symptom: Painted Wall launches the controller tile and the screen stays black; Painted Wall's in-game menu still opens over it
state_items: [S016, S018]
tags: [gamepad, painted-wall, wayland]
created: 2026-12-08
updated: 2026-12-08
---

# Black screen from the controller tile

The user, 2026-12-08, on the Ally (two photos, relayed by the fedora coordinator): "[quote removed]"
. Painted Wall launched the "Prism Launcher (Controller)" tile and the
screen stayed fully black; Painted Wall's in-game menu (Resume / Keyboard / Close game) opened over
it, so Painted Wall saw the game as running.

At the time, `prismlauncher.real --gamepad` (pid 435250) had run for 48 s. Its newest
`PrismLauncher-0.log` read "[quote removed]", then "[quote removed]" at
0.238 s, then "[quote removed]"
for Minecraft, a connected Xbox 360 Controller, and the metacache saved at 31 s,
with no error after it. Reported right after issue 0011.

Expected: the controller shelf fills the screen, as shown with Flatpak 60bb7635e6a5 (issue 0009).
