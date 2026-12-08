---
id: 0007
title: Lucent pin points at a commit the rewritten Lucent history no longer has
status: resolved
symptom: A fresh configure fails in FetchContent cloning Lucent at cf7fd74a1518c29cad0c3f210f4b4c5fb9123eda
state_items: [S010, S014]
tags: [build, pins]
created: 2026-12-08
updated: 2026-12-08
---

# Lucent pin points at a missing commit

Observed 2026-12-08 on the Ally: `cmake -S . -B build/agent` stopped in the Lucent git clone, and
`git cat-file -t cf7fd74a…` fails in a fresh Lucent clone. Expected: a fresh clone configures.

Cause: Lucent's history was rewritten. `4cfe8a6de` repointed the pins of the other repositories
but left `CMakeLists.txt` and the Flatpak manifest on the pre-rewrite Lucent id, which GitHub
no longer serves.

Fix: both pins now name `2c99d4f70078bbd9a8d883f82cf56025d83de5e5`, the rewritten commit with the
same subject and date ("Avoid Windows max macro in socket limits"). Its tree
`5d2a7f3ede09` is identical to the old commit's, so the source does not change.
