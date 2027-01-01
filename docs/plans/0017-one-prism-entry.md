---
id: 0017
title: One Prism Launcher entry, controller mode as its flag
status: in-progress
created: 2027-01-01
---

# One Prism Launcher entry

## Request

The user, 2027-01-01, for the Ally: no second app named "Prism Launcher (Controller)"; controller mode is only a flag on
how Prism starts. The Ally does not need the desktop interface, so its one entry opens in controller mode.

## Design

- `org.prismlauncher.PrismLauncher.desktop` is the only entry. Controller mode is its desktop action `Gamepad`
  (`prismlauncher --gamepad`); `...PrismLauncher.Gamepad.desktop` is gone.
- openSU lists an entry with that action under the entry's own name and starts the action. What a player set for the
  former tile (button mapping, favourite, play time, picture) carries over.
- On the Ally, `~/.local/share/applications` holds the same entry with `--gamepad`, so the desktop session opens
  controller mode as well.

Order: openSU first. With a Prism from this change and an openSU without it, Prism has no tile at all.

2027-01-01: installed on Fedora and the ROG Ally (Flatpak commit 99577bc8041d). openSU on the Ally shows one "Prism Launcher" and opens it in controller mode.
