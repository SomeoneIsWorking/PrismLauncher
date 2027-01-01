# Project state

Factual capability coverage for Prism Launcher. Durable intent is in
`docs/project-goals.md`; atomic work is in `docs/issues/`; subsystem ownership
is in `docs/codemap.md`.

| ID | Capability / observable outcome | State | Dependencies | Goals |
|---|---|---|---|---|
| S001 | The launcher manages and launches Minecraft instances | verified | — | G001 |
| S002 | Instances can use the established archive import and export paths | verified | S001 | G001,G003 |
| S003 | Every running launcher automatically advertises its instance catalogue on the LAN | verified | S002 | G002 |
| S004 | A recipient can discover and import an available instance from the New Instance window | verified | S002,S003 | G002 |
| S005 | LAN transfer uses a bounded capability and preserves the existing importer as archive authority | verified | S002,S003,S004 | G002,G003 |
| S006 | LAN import has focused positive and negative verification | verified | S003,S004,S005 | G003 |
| S007 | Players can select, configure, and manage compatible Java runtimes | verified | S001 | G001 |
| S008 | Players can authenticate or use the launcher-supported account workflows | partial | S001 | G001 |
| S009 | Players can browse and install supported mod-platform content | partial | S001 | G001 |
| S010 | Players can configure launcher presentation, logging, and updates | partial | S001 | G001 |
| S011 | A selected instance can create a desktop shortcut using its instance name | verified | S001 | G001 |
| S012 | The fork's installed Flatpak checks and installs stable fork releases automatically | partial | S010 | G001 |
| S013 | Flatpak launcher data can be copied into a native installation | partial | S001 | G001 |
| S014 | Fork releases provide a Linux AppImage, Flatpak, and native macOS arm64 app | partial | S012 | G001 |
| S015 | A recipient can update an existing stopped local instance from a LAN instance while preserving local player data | verified | S003,S005 | G002,G003 |
| S016 | `--gamepad` shows a full-screen instance shelf driven by a controller, dialogs included | verified | S001 | G004 |
| S017 | A controller boots an instance from the controller interface, which returns when the game exits | partial | S016 | G004 |
| S018 | The controller interface is installed on Fedora and the Ally and listed in Painted Wall | verified | S016 | G004 |
| S020 | From Painted Wall a controller plays in game and quits through the game's own menu back to the shelf | verified | S017,S018 | G004 |

## Comparison baseline

The comparison baseline is upstream Prism Launcher at this fork's imported
upstream checkpoint (`3d01e09fc`). S003-S006 add automatic local-network
instance import, while S011 changes the selected-instance desktop shortcut
workflow. The other state items describe retained upstream launcher
capabilities whose current evidence is tracked independently. S012 and S013
add fork-specific maintenance and an optional native-package migration path.
S014 tracks the fork's release packages across Linux and Apple Silicon macOS.
S015 adds LAN updates for an existing instance in addition to creating a copy.
S016-S020 add a full-screen controller interface, booted and played from Painted Wall.

## Current focus

none

## Capability details

### S001 — Instance management and launch

Verified. The GitHub-built 12.0.7 Flatpak selected the existing
`Supermarket-pack` instance, applied its declared LWJGL 3.3.1, Minecraft
1.20.1, intermediary, and Fabric Loader 0.19.3 components, started its
configured Java 17 runtime, and reached a rendered Minecraft 1.20.1/Fabric main
menu. Minecraft exited through its Quit action and recorded a clean
`Stopping!` event.

Evidence: the 2026-09-04 packaged release run from commit `2960f237d`, with
OpenAL initialized on the silent `No Output` device and no interactive desktop
session used.

### S002 — Established archive workflows

Verified. `InstanceImportTask` remains the sole URL/archive importer and
`MMCZip::ExportToZipTask` remains the ZIP writer. A two-launcher run on
2026-09-04 exported an instance on demand through the LAN service, imported it
through `InstanceImportTask`, preserved its name, and reproduced a marker file
byte-for-byte in the receiver's instance directory.

Evidence: Clang `LanOffer`, `LanProtocol`, and `LanInstanceService` tests plus
the 2026-09-04 two-launcher UI import.

### S003 — Automatic LAN catalogue

Verified. Application-owned `Lan::InstanceService` starts after the instance
list loads, advertises every instance over the bounded LAN protocol, marks live
instances unavailable, refreshes the catalogue periodically, and expires stale
remote entries. Discovery and request traffic use separate fixed-discovery and
ephemeral-control sockets so multiple launchers on one host do not misroute a
request.

Evidence: Clang `LanProtocol` and `LanInstanceService` tests plus automatic
discovery in the 2026-09-04 two-launcher UI run.

### S004 — Recipient LAN import

Verified. The New Instance window contains an `Import from LAN` page directly
below `Import`. It lists automatically discovered instances, prevents selection
of a running instance, requests preparation on demand, preserves the advertised
instance name, and hands the capability URL to the established Import page. A
two-launcher UI run on 2026-09-04 completed the import and displayed the new
instance in the receiver.

Evidence: 2026-09-04 two-launcher UI import of `Family LAN Pack`, including its
name and marker file in the receiver.

### S005 — Bounded transfer authority

Verified. The sender creates a fresh 256-bit capability for one temporary
archive, serves it with Lucent, rejects incorrect capabilities, and expires the
offer automatically. The protocol reconstructs the HTTP host from the observed
UDP sender rather than trusting a network-supplied host. Cancellation, timeout,
and a source instance becoming live all terminate preparation without
publishing a partial archive. The receiver delegates archive validation and
creation to `InstanceImportTask`.

Evidence: Clang `LanOffer`, `LanProtocol`, and `LanInstanceService` tests plus
the 2026-09-04 end-to-end import.

### S006 — LAN-import verification

Verified. `LanOffer` covers byte-exact transfer and wrong-capability rejection;
`LanProtocol` covers valid round trips plus malformed, oversized, wrong-type,
public-address, loopback, and unsafe-URL rejection; `LanInstanceService` covers
catalogue discovery, ephemeral reply routing, request, cancellation, and ready
handoff. All three focused tests pass in the Clang SDK build, and the 2026-09-04
two-launcher UI run covers the shipping discovery-to-import path.

Evidence: passing Clang `ctest -R
'^(LanOffer|LanProtocol|LanInstanceService)$'` and the 2026-09-04 two-launcher
UI run.

### S007 — Java runtime management

Verified. The GitHub-built 12.0.7 Flatpak validated Microsoft Java 17.0.15 on
`amd64` both normally and with the configured 4 GiB heap. Its managed-runtime
workflow downloaded Mojang `java-runtime-gamma` 17.0.15 into an isolated
launcher root, discovered and displayed the installation, and removed it
through the confirmation flow. A maximum-memory change from 4096 MiB to 3072
MiB made through the Java settings page persisted to the isolated launcher
configuration.

Evidence: the 2026-09-04 Java settings and Installations workflows in packaged
release 12.0.7 from commit `2960f237d`, including successful JavaCheck output
and the resulting `MaxMemAlloc=3072` setting.

### S008 — Account workflows

Partial. The `launcher/minecraft/auth/` subsystem owns launcher-supported
account flows.

Gap: current user-facing verification has not been recorded in this inventory.

### S009 — Mod-platform workflows

Partial. The `launcher/modplatform/` subsystem owns supported content discovery
and installation paths.

Gap: current user-facing verification has not been recorded in this inventory.

### S010 — Launcher configuration and maintenance

Partial. The settings, logging, presentation, and updater subsystems own these
launcher capabilities. The Flatpak manifest stages the pinned Lucent source
outside the network-isolated build sandbox; a local Release build installed
version 12.0.4 to the user's `org.prismlauncher.PrismLauncher` Flatpak
deployment on 2026-08-31.

Gap: the user-facing updater workflow has not been verified.

### S011 — Direct desktop shortcut

Verified. The selected-instance action creates a desktop shortcut directly
with the instance name; it no longer opens a name or destination dialog. The
Flatpak grants access to the standard desktop directory used by the existing
cross-platform shortcut writer.

Evidence: a packaged Flatpak run on 2026-09-04 created and registered
`Codex Shortcut Verification.desktop` with the expected Flatpak launch command
in one click and displayed only the completion message. The negative control
proved that the prior manifest denied the same desktop write.

### S012 — Fork Flatpak updates

Partial. The installed 12.0.7 Flatpak reports `Updates Enabled: No`: its
manifest omitted `Launcher_BUILD_ARTIFACT`, and Prism's updater refused Flatpak
installation even when a check succeeded. The fork manifest now enables Prism's
existing Update Available flow, and `FlatpakUpdate` verifies a release bundle
before importing it into a local Flatpak repository and invoking the host
Flatpak updater. The prior external user timer has been disabled and removed.
The current user's installation was bound to `prism-fork-local`; a change from
the 12.0.7 release commit to the Clang-built local package was installed with
`flatpak update`, preserving the 3.1 GB launcher data. A Flatpak mask on the app
had hidden updates; it was removed after switching the origin to the fork. The
packaged launcher now logs `Updates Enabled: Yes` and its packaged updater
successfully checks the fork's GitHub release list. After release `12.0.8`, the
installed `12.0.7` Flatpak's own updater returned update-available exit status
100, selected `PrismLauncher-12.0.8-x86_64.flatpak`, downloaded and verified
it, and installed it through the host Flatpak update path. `flatpak info` then
reported `12.0.8`, origin `prism-fork-local`, commit `9d42c3c6e`, while the
launcher data directory remained 3.1 GB. The repository now also publishes an
appstream branch: an unref'd `flatpak update`/`upgrade` had failed with
`No such ref 'appstream2/x86_64' in remote prism-fork-local`, and repository
imports in both the setup tool and the in-app updater now finish with
`flatpak build-update-repo` (issue #5).

Gap: the launcher's Update Available dialog and acceptance click have not yet
been observed end-to-end; the same packaged updater was invoked directly for
this install check. The repository path in `FlatpakUpdate::installBundle` was
computed as `m_dataPath + "/../prism-fork-repo"` (resolving to
`~/.var/app/prism-fork-repo`), but `tools/setup_fork_flatpak.py` creates the
repository at `m_dataPath + "/data/prism-fork-repo"` (resolving to
`~/.var/app/org.prismlauncher.PrismLauncher/data/prism-fork-repo`). This
mismatch caused `installBundle` to always fail its first remote URL check.
Fixed by changing the path to `"data/prism-fork-repo"` in
`PrismUpdater.cpp:871`.

### S013 — Optional native-package migration

Partial. `tools/migrate_flatpak_data.py` offers dry-run and explicit copy modes.
Focused tests proved that it copies instance data, remaps absolute launcher
paths in `.cfg` files, preserves the Flatpak source, and refuses to overwrite
existing native data. The dry run located the current user's 3.1 GB launcher
data directory.

Gap: the full real-user migration has not been executed because the Flatpak
remains the installed target.

### S014 — Fork release packages

Verified. The tagged `12.0.9` run `34701999872` passed its AppImage, Flatpak,
native macOS arm64 build/test/package, and publish jobs. The release contains
`PrismLauncher-Linux-x86_64.AppImage` and its `.zsync` index,
`PrismLauncher-12.0.9-x86_64.flatpak`, `PrismLauncher-macOS-arm64.app.zip`,
`PrismLauncher-macOS-arm64.dmg`, and `SHA256SUMS`. CI checked the app executable's
arm64 architecture and verified the bundle signature before publication. The
published SHA256SUMS entries match GitHub's asset digests. With
no Apple certificate or notarization credentials configured, the macOS bundle
uses ad-hoc signing and is not notarized.

Evidence: GitHub Actions release run `34701999872` and the published `12.0.9`
asset list, including the arm64 architecture and signature checks.

Gap (2026-12-10): tag `12.1.0` (from `a90792ead`) is not published. Its run `48546337415`
built and tested the AppImage and the Flatpak; the downloaded AppImage, started with no
arguments in a headless Gamescope, opened Quick Setup for 12.1.0 within 1 s. The macOS arm64
job was never given a hosted runner in four attempts, so the publish job, which needs all
three packages, did not run. Repository Actions had been disabled and were enabled for this run.

### S015 — LAN update of an existing instance

Verified. The LAN page lets a player choose a stopped local instance and
confirm an update from a discovered sender. The existing archive importer
downloads and extracts the complete Prism instance. A dedicated update owner
preserves the local instance configuration, worlds, screenshots, resource and
shader packs, options, and server list while replacing pack files in a staging
directory. Commit renames the old instance aside and installs the staged tree,
restoring the old tree on a failed install. The 2026-09-12 Clang build and all
26 Qt tests pass, including removal of an obsolete mod, preservation of local
world data, exclusion of the sender's world, and refusal of an incomplete
archive. An isolated two-launcher GUI run updated `Local Pack` twice from
`Remote Pack`: each transfer removed the older mod, installed the next one,
kept the receiver's world, options, and name, and excluded the sender's world.
The first run also imported a separate `Remote Pack` copy through the original
action, retaining its sender world, and the second run reopened the updated
local instance before applying another update.

Evidence: the 2026-09-12 Clang SDK full build and 26-test suite, plus the
isolated two-launcher GUI runs and byte-level checks of the receiver's mods,
worlds, options, and instance configuration.

### S016 — Controller interface

Verified 2026-12-08. `--gamepad` opens `Gamepad::Window`, a shelf of instances, most recently
played first. SDL3 pads reach it through `Gamepad::Input`, which turns them into key presses for
Prism's focused widget. In Painted Wall on the Ally the shelf fills the 1920x1080 screen with no
window frame (issue 0009). Tool runs on Fedora (`gamepad_proof.py --prism`, frames under
`scratch/gamepad-proof/`) drove Prism's own launch dialogs from a uinput pad: Down and A chose the
second account in "Which account would you like to use?", B cancelled it and then "Play demo?", B
aborted the download progress, and failed launches came back as a card that A closes.

2026-12-09, Flatpak 578d09b6 on the Ally through Painted Wall: Prism's dialogs open on the shelf, in
its style and at native size, instead of as stretched desktop windows (`Gamepad::Dialogs`, issue
0011). "Kill Minecraft?" came up over the shelf, and B answered No. From the play until the game's
window took focus (21 s for Supermarket-pack), the tile showed a turning "Starting" badge instead of
"Running" (plan 0013).

### S017 — Boot from the controller interface

Partial since 2027-01-01: once on the Ally the shelf came back after Cobblemon and took no press (issue 0014, cause
not found; the next session took the pad again). A no longer stops a game it started; B is the only stop, with No
preselected (issue 0015).

Seen 2026-12-08 on the Ally, through Painted Wall. One A press on the shelf booted the
"Minecraft" instance (1.21.7 with Fabric reached its render thread). When the game process ended
without Prism (SIGTERM to Minecraft's Java only), the shelf came back in front with a "Minecraft
stopped" card and took the pad again: A closed the card and Right moved the selection
(`Gamepad: key Right to Gamepad::Window` in Prism's log). The clean quit from Minecraft's own menu
is S020.

### S018 — Installed and listed in Painted Wall

Verified 2026-12-08. Both machines run the fork's Flatpak (commit a8f84fc62c08, built from ee00acc02, remote
`prism-fork-local`), which exports `org.prismlauncher.PrismLauncher.Gamepad.desktop`. Painted Wall
lists "Prism Launcher (Controller)" on both. On Fedora, Painted Wall's own test launched it and
Close game ended it in 0.08 s. On the Ally, it was launched through Painted Wall's control channel
(`/game/launch`), and Close game (`/guide/pick`) ended Prism and Minecraft within 0.5 s, with
`inGame` false afterwards. Painted Wall picks up a Flatpak installed while it runs only on a library
scan (its issue `flatpak-installed-while-running-not-listed`).

Since 2027-01-01 the source exports one entry with a controller action instead (plan 0017); it is not installed yet, and
waits for an openSU that lists it.

### S019 — Listing and launching for front ends

Removed 2026-12-08. The user had Painted Wall's per-instance tiles removed (the individual
Minecraft tiles were not wanted there); they were the only users of `--list-instances` and
`--gamepad --launch`, so both left Prism (plan 0006).

### S020 — Play in game from Painted Wall

Verified 2026-12-08 on the Ally. Painted Wall's "Minecraft" tile ran `prismlauncher --gamepad
--launch Minecraft`; A answered Prism's low-memory question (the instance allows 8 GiB of 11.6).
In Minecraft 1.21.7 the instance's Controllable read Painted Wall's virtual pad: the stick moved its
cursor through Singleplayer to "New World (1)", the right stick turned, the left stick walked from
x -456, z 57 to x -467, z 48, and A jumped. Start opened the Game Menu, "Save and Quit to Title"
saved the world, and Quit Game ended Java cleanly ("Stopping!"). The shelf came back in front with
no card and Right moved it. B, Quit ended Prism, and Painted Wall logged "Minecraft finished" and
returned home: Prism's own exit ends the tile, with no Close game.

Controllable reads one controller, the first virtual pad (Painted Wall's player 1). A second pad
needs "Create Link" on Controllable's Controller page. The proof pad presents as an Xbox Series
pad (045e:0b12): with the virtual pad's own ids (045e:028e), the game's
`SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT` let the grabbed proof pad through and Controllable
picked it.

