---
id: 0008
title: Replace the Flatpak with the AppImage and move the launcher data
status: planned
created: 2026-12-08
---

# Replace the Flatpak with the AppImage and move the launcher data

## Request

The user, 2026-12-08, on Fedora, while the gamepad UI (plan 0006) was being installed through the
Flatpak:

> You can replace Flatpak with AppImage and transfer all the data, I think it would be better but
> not necessary

## What it involves

- Fedora and the Ally run the fork's AppImage instead of the `org.prismlauncher.PrismLauncher`
  Flatpak, and Painted Wall's controller entry starts the AppImage with `--gamepad`.
- The launcher data moves out of `~/.var/app/org.prismlauncher.PrismLauncher/data/PrismLauncher`
  with the existing copy tool, `tools/migrate_flatpak_data.py` (S013), which remaps absolute
  paths and never overwrites either side.
- The release AppImage is built on Ubuntu 24.04, which has no SDL3 package. Its controller input
  needs SDL3 provided to that build first; without it, `--gamepad` takes keyboard input only.
- Updates move from the fork's Flatpak repository (S012) to the AppImage's own update path.

## Progress

- Recorded. Not started: plan 0006 ships on the Flatpak first.
