---
id: 0011
title: Launching from the controller interface on the Ally opens the desktop "Low free memory" dialog
status: open
symptom: A play from the controller shelf stops on a desktop-styled "Low free memory ... Launch anyway?" Yes/No box
state_items: [S016, S017, S020]
tags: [gamepad, memory, painted-wall]
created: 2026-12-08
updated: 2026-12-08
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
