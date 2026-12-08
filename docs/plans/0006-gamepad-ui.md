---
id: 0006
title: Gamepad UI for booting and playing instances from Painted Wall
status: done
created: 2026-12-08
---

# Gamepad UI for booting and playing instances from Painted Wall

## Request

The user, 2026-12-08, on Fedora:

The first priority is a gamepad UI for Prism Launcher, added to Painted Wall on the Ally and on
Fedora, so games can be booted and played with a controller.

## Goal

From a controller alone, in Painted Wall on Fedora and on the Ally, the user picks a Minecraft
instance, boots it and plays, with no keyboard or mouse needed in Prism.

## Design

- `prismlauncher --gamepad` opens a full-screen controller window (`Gamepad::Window`) in place of
  the main window. It shows every instance on one shelf, most recently played first, with the
  selected instance's details under it. A plays, B asks to quit, Menu (Start) opens Switch account
  and Quit. With a game running, B or A on the running instance opens Prism's own "Kill
  Minecraft?" question.
- Controllers are read with SDL3 (`Gamepad::PadSource`). `Gamepad::Input` turns them into the key
  presses Qt widgets already handle and sends them to the focused widget of Prism's active window:
  the D-pad or left stick gives arrows with auto-repeat, A gives Space on a button and Return
  elsewhere, B gives Escape, Start gives Menu, and LB and RB give Backtab and Tab. Every dialog the
  launch opens (account choice, progress with Abort, errors) is driven the same way as the
  controller window. Pads are read only while Prism is in front, so presses made in the game never
  reach Prism.
- Launches from the controller window are parented to it, and the instance console never opens. A
  failed launch or crash shows as a card in the window; a kill the player confirmed does not.
  When the game exits, the window comes back to the front.
- The window opens frameless at the screen's size as well as asking for full screen, because
  gamescope (Painted Wall's game stage) ignores the full-screen request (issue 0009).
- Prism's own launch dialogs are driven the same way: in the account choice the D-pad moves, A
  confirms and B cancels (then "Play demo?" takes B too); B on the download progress is Abort.
- In-game controls come from the instance's own controller mod (Controlify, Controllable). Most of
  the user's instances on both machines already carry one. Controllable reads one controller, the
  first of Painted Wall's virtual pads; a second pad is linked on its Controller page.
- A build without SDL3 (the Ubuntu 24.04 AppImage CI has none) runs `--gamepad` with keyboard input
  only.
- Tool runs (`Gamepad::ToolRun`): `--gamepad-frames <folder>` keeps every Prism window unmapped
  from startup, activates them as a window manager would, reads pads without focus and writes each
  settled frame as a PNG, open dialogs drawn over the controller window. `tools/gamepad_proof.py`
  drives such a run through a kernel (uinput) pad and stops Prism's whole process group. Tool runs
  go on Fedora: on the Ally, Painted Wall's pad guard holds every pad it did not launch a game for.

## Painted Wall contract

Agreed with the `painted-wall` agent on 2026-12-08:

- The Flatpak exports `org.prismlauncher.PrismLauncher.Gamepad.desktop` (Name "Prism Launcher
  (Controller)", `Categories=Game;`, Exec `prismlauncher --gamepad`). Painted Wall lists it as a
  game and runs `flatpak run org.prismlauncher.PrismLauncher --gamepad`. It matches on the title
  and treats the main "Prism Launcher" entry as a launcher (Painted Wall `b9c3fba1`).
- The process lives for the whole session: menu, Minecraft as Prism's child, then the menu again.
  It exits 0 when the player quits from the menu.
- Close game in Painted Wall sends SIGTERM to the game's whole systemd scope. Prism has no handler
  and ends at once, and Minecraft gets the same SIGTERM.
- When a desktop Prism already holds the data folder, `--gamepad` exits 1 with a reason on stderr
  instead of handing off to it.
- Phase 2: `--list-instances` prints `{"instances": [{"id", "name", "icon", "iconKey",
  "lastPlayed", "running"}]}` on stdout and exits 0. "icon" is the icon file, or null for one built
  into Prism; "lastPlayed" is milliseconds since the epoch, or null. While a Prism holds the data
  folder, the listing comes from it (`LocalPeer::request`), so "running" is true for its running
  instance; otherwise the listing process reads the folder itself and leaves the logs alone.
  `--gamepad --launch <id>` opens the controller window on that instance and plays it; an unknown
  id leaves the shelf open. Painted Wall builds its library source on that JSON.

## Progress

- Request recorded.
- Contract agreed with Painted Wall; its side is in (Painted Wall `b9c3fba1`).
- Controller window, SDL3 input, launch wiring, the controller desktop entry and the proof tool
  written.
- 2026-12-08: the fork's Flatpak is installed on Fedora and the Ally, and Painted Wall lists it on
  both. On the Ally, Painted Wall launched it, one pad press booted Minecraft, and Close game ended
  everything (project-state S016-S018).
- 2026-12-08: launch dialogs driven from the pad, the shelf returning after the game ends, full
  screen in Painted Wall (issue 0009) and phase 2 shown; Flatpak commit 60bb7635e6a5 installed on
  both machines (project-state S016-S019).
- 2026-12-08: in game from the pad through Painted Wall on the Ally: Painted Wall's per-instance
  "Minecraft" tile (`--gamepad --launch Minecraft`) booted it, Controllable played and quit through
  Minecraft's own menu, the shelf came back, and Prism's own quit ended the tile (project-state
  S020). The shelf's details now follow the instance after a game (issue 0010); Flatpak commit
  a8f84fc62c08 (from ee00acc02) installed on both machines.
- 2026-12-08, the user on Fedora (relayed by the fedora coordinator): the per-instance
  Minecraft tiles are to leave Painted Wall. Painted Wall drops its per-instance tiles and keeps only
  "Prism Launcher (Controller)". Those tiles used phase 2 (`--list-instances`, `--launch`). Asked
  Painted Wall whether anything else uses them. If nothing does, phase 2 is removed from Prism.
