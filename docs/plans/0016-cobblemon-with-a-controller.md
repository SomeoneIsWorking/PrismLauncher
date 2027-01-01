---
id: 0016
title: Cobblemon playable with a controller
status: in-progress
created: 2027-01-01
---

# Cobblemon playable with a controller

## Request

The user, 2027-01-01, for the Ally: Cobblemon should be fully playable from the controller. Whether it lacks buttons was
not known; changing the mod or giving it bindings through openSU are both fine.

## Design

Cobblemon 1.7.3 has no controller support of its own, but the pack carries Controlify, which offers every mod key as a
bindable action, all unbound. A resource pack for Controlify gives them buttons; no mod is added or changed:

- B sends out or throws the selected Pokémon, and brings a battle's menu back after it was closed;
- D-pad up and down choose the party member, X opens the summary, D-pad left held looks around while riding;
- D-pad right opens the radial menu: PokéNav, hide party, and what gave up its button (swap hands, pick block, drop,
  chat).

Cobblemon's own screens (battle, party, PC, Pokédex, starter choice, trade, dialogue) are not made for button
navigation, so they are listed in Controlify's `virtual_mouse_screens`: the left stick moves a cursor and A clicks.

The Modrinth add-on "Cobblemon Controller Support" is not used: it reads the pad itself beside Controlify, so Y and
Back would each do two things.

## State

2027-01-01, Ally: installed, and the pack starts to its title screen with it. Not yet seen: the buttons in the world and
the cursor in a battle. The player had sent R from a back button before this was in; the battle opened, but its actions
at the bottom left could not be chosen.

Xaero's maps asked at the title screen whether to open their update pages, with Yes preselected; that question is
turned off in both mods' settings.

2027-01-01, ROG Ally: opening Video Settings, to make the interface larger, froze Cobblemon. Sodium Options API puts its own
tab frame in Reese's Sodium Options' screen and leaves that screen's `tabFrame` null; Controlify 3.0.0-beta.3 reads it in
`focusOnFirstControl` and the game ends with a NullPointerException. It then hung on the way out: the server thread waited in
`xaero.map.file.worldsave.WorldDataHandler.onServerWorldUnload`, after the world was saved. The user
does not want the mod turned off as the repair and suggested updating the mods. Controlify 3.0.1 has the same code. The
pack's 1.8.4 (1.7.3 is installed) has no Sodium Options API, and its Reese's Sodium Options 2.2.4 brings its own support for
Controlify and refuses that mod. Done the same day
with the user's yes: the instance was backed up to `~/Backups/cobblemon-1.7.3-2027-01-01`, the pack updated to 1.8.4 with
user-records' `ally/update_modrinth_pack.py`, Controlify to 3.0.1, and the interface's size set to 3. Seen: the title screen;
the log says Controlify's own hook into that screen is no longer applied. Not seen: Video Settings open, a 1.7 world in 1.8.

2027-01-01, the user on the ROG Ally with 1.8.4: mostly good. Choosing in a battle is still a little hard: the D-pad does nothing there, and the
left stick is a mouse that slips from one option to the next. Wanted: the D-pad steps from option to option.

Built the same day as the client mod `cobblemon-battle-dpad` (its own private repository): the D-pad reaches every option of the battle menus in a
real battle on Fedora, by its test. Its jar is in the Ally's instance and loads with the next start; not yet tried there.
