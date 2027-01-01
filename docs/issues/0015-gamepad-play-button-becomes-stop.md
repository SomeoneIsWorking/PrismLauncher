---
id: 0015
title: The button that starts a game on the controller shelf then stops it
status: in-progress
symptom: Pressing A repeatedly on the shelf starts a game and then asks to kill it, with Yes preselected
state_items: [S016, S017]
tags: [gamepad]
created: 2027-01-01
updated: 2027-01-01
---

# The start button becomes a stop button

The user, 2027-01-01, on the Ally: the same controller button should not start a game and then turn into its stop,
since a child in the family presses A over and over.

`Gamepad::Window::activateSelected` stops the selected instance when it is running, and `LaunchController::abort`
preselects Yes, so A, A, A starts a game and kills it.

Expected: A only ever starts a game. Stopping one takes another button and an answer that repeated A does not give.

## Cause and fix

`Gamepad::Window::activateSelected` called `APPLICATION->kill` for a running instance. A now does nothing on the
instance that is starting or running, and its hint is not shown then. B is "Stop game", and "Kill Minecraft?"
preselects No (`LaunchController::abort`), so B followed by repeated A leaves the game running.
