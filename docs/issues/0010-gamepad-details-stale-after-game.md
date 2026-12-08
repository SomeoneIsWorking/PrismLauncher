---
id: 0010
title: Controller shelf keeps the selected instance's old details after a game ends
status: resolved
symptom: After quitting Minecraft the shelf still shows the last-played time and length from before the session
state_items: [S016, S017]
tags: [gamepad]
created: 2026-12-08
updated: 2026-12-08
---

# Controller shelf keeps old details after a game ends

Observed 2026-12-08 on the Ally, through Painted Wall: after a session launched at 17:43 and quit
from Minecraft's menu at 17:51, the shelf read "Minecraft 1.21.7, last played on 08/12/2026 17:39
for 0min 24s", while the instance's `instance.cfg` held `lastLaunchTime` 17:43:06 and
`lastTimePlayed=514`.

## Root cause and fix

Root cause: `Gamepad::Window::select` copied `getStatusbarDescription()` into a member only when
the selection changed, so play time recorded when the game ended never reached the screen. Fix:
`Gamepad::Window::paintDetails` reads the description from the selected instance on every paint;
the window already repaints on the instance's data and running-state signals. Shown 2026-12-08 in
a Fedora tool run (`gamepad_proof.py --prism`, a game that exits at once): the line went from
"last played on 21/09/2026 20:09 for 10min 11s" before the launch to "total played for 21min 19s,
has crashed." once it ended.
