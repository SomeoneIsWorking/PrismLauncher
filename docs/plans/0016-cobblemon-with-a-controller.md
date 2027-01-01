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
