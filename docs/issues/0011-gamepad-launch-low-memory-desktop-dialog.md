---
id: 0011
title: Launching from the controller interface on the Ally opens the desktop "Low free memory" dialog
status: resolved
symptom: A play from the controller shelf stops on a desktop-styled "Low free memory ... Launch anyway?" Yes/No box
state_items: [S016, S017, S020]
tags: [gamepad, memory, painted-wall]
created: 2026-12-08
updated: 2026-12-09
---

# Low free memory dialog in the controller flow

The user, 2026-12-08, on the Ally (relayed by the fedora coordinator): a photo of the Ally's screen,
showing displeasure with it. Launching an instance from the controller interface showed Prism's
desktop dialog:

> Low free memory
>
> There might not be enough free RAM to launch this instance with the current memory settings.
>
> Maximum allocated: 8064 MiB
> Free: 6296 MiB (out of 11637 MiB total)
>
> Launch anyway? This may cause slowdowns in the game and your system.
>
> Yes / No

On the Ally, `prismlauncher.cfg` and all five instances carry `MaxMemAlloc=8064` (`MinMemAlloc=512`,
instances `OverrideMemory=false`), so the global heap is 8 GiB on an 11.6 GiB device. A
hotel-luigi build was running on the Ally at the same time.

Expected: the heap fits the device Prism runs on, and the controller flow never drops into a
desktop-styled dialog.

## Decision

The user, 2026-12-08 (relayed by the fedora coordinator): the launcher must not ask questions like
this one; it takes the appropriate action itself. No Prism code writes 8064; it was the Ally's saved global setting from its July 2025 install,
and Prism's own default there is 4096 MiB (`SysInfo::defaultMaxJvmMem`). On 2026-12-08 the Ally's
global `MaxMemAlloc` was removed, so the default applies. Better MC (306 mods) and Dungeon Heroes
(238 mods) got an instance override of 6144 MiB. The inactive 8064 values in the other instances
were removed.

## Cause and fix of the dialog

`Gamepad::Window` drives Prism's own launch dialogs from the pad, and in controller mode they opened
as desktop windows. Gamescope also stretched each one over the whole screen, title bar included
(Ally, 2026-12-09, "Kill Minecraft?"). `Gamepad::Dialogs` now keeps every other Prism window
unmapped in controller mode and makes the newest one Qt's active window, so pad keys reach it. The
shelf draws it over itself at its own size (`Gamepad::Window::paintHosted`), in the shelf's colours
and scale. Gamescope only ever sees the shelf.

Shown 2026-12-09:
- **Fedora tool run (Flatpak 1803b236).** A temporary 20000 MiB override on Supermarket-pack raised
  "Low free memory" as a card on the shelf. Left moved focus to Yes and A launched. The progress dialogs
  showed on the shelf too; `ProgressDialog::updateSize` now scales its 480 px minimum width with its
  font, so "Loading components" and "Downloading metadata for 4 components" fit on one line.
- **Ally, through Painted Wall (Flatpak 578d09b6).** The launch ran with `-Xmx4096m` and asked no
  memory question. "Kill Minecraft?" appeared on the shelf, sharp, and B answered No.
