# Potreby combat sprite integration

## Roster and atlas binding
The game contains 29 named fighters: the original fourteen plus these fifteen additions:
15. SAMBO
16. UTKA
17. KLOZ
18. ILLIDIA
19. HELLDUCK
20. BLOB
21. REAPER
22. NUN
23. SAINTSI
24. FRAGILE
25. LUCI
26. KLIPOT
27. TOOLNG
28. REAPERCRIPPLE
29. OPLAGUE

Atlas cells 1–15 map to game roster slots 15–29 (zero-based fighter indexes 14–28). The original fourteen retain their existing portrait atlas and procedural full-body renderer. Capacity slot 30 is visible but reserved and not selectable.

## Connected to the native game
- The transparent 640×384 5×3 pose atlas is assembled from checked-in text parts during CMake build and SHA-256 verified.
- Fighter selection and Character Archive display all 29 named fighters; the new fighters use their own atlas cells.
- The live renderer uses each added fighter's reference pose while idle and mirrors it for Player 2.
- When an action-specific frame sequence is missing, the existing procedural fighter renderer remains active.

## Animation status
The committed pose atlas supplies one reference pose per new fighter. It does not label movement, attacks, guard, jumps, combos, ultimate moves, reactions, knockdowns, victory or taunts. Those clips remain procedural until genuine action-labelled frame sequences are imported.

The thread also contains a 26-pose-per-character reference sheet. Those individual poses are not action-labelled, so they are not silently assigned to punch, kick, guard, fall or other production clips.

## Gameplay profiles
`assets/fighters/fighter_roster_30.json` records IDs, initial stats, roles and signature routes. The artwork establishes names and visual direction; numeric values and signature routes are first-pass implementation choices and require playtesting.

## Build and test
CTest covers offset mapping (original fourteen remain unbound; added fifteen map to cells 1–15), fallback behavior, PNG loading, alpha masking and scaling under Xvfb.
