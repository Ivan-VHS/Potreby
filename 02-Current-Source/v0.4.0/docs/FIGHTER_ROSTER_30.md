# Potreby — 29 named fighters / 30 roster slots

The game had fourteen established named characters. The supplied atlas adds these fifteen:

| Game slot | Fighter | Role | Signature |
|---:|---|---|---|
| 15 | GRIP | Sambo / Counter grappler | GRIP SLAM |
| 16 | DUKA | Agile / Rushdown feinter | WING FLASH |
| 17 | KLO | Technical / Trap builder | GEAR LOCK |
| 18 | ILIX | Agile / Precision striker | AZURE DRIVE |
| 19 | HELIX | Heavy / Armored machine | CORE BREAKER |
| 20 | BRUT | Power / Heavy brawler | GOLD KNUCKLE |
| 21 | VANTA | Evasive / Ambush rushdown | SCYTHE STEP |
| 22 | NULL | Defensive / Punish specialist | VEIL COUNTER |
| 23 | SAINT | Balanced / Chain technician | GOLDEN FORM |
| 24 | FRAY | Counter / Evasive recovery | GLASS TURN |
| 25 | LUX | Technical / Rhythm pressure | CIRCUIT POP |
| 26 | KLYRA | Control / Mid-range specialist | PURPLE THREAD |
| 27 | TORQ | Heavy / Utility grappler | WRENCH DRIVER |
| 28 | RIOT | Rushdown / Stylish mix-up | PINK RIOT |
| 29 | OXIDE | Control / Debuff specialist | PLAGUE MARK |
| 30 | Reserved | Not selectable | — |

## Atlas binding
The transparent combat pose atlas is a 5×3 grid of 128×128 cells. Cell 1 maps to GRIP; cell 15 maps to OXIDE. Original slots 1–14 keep their existing art and procedural renderer.

The new poses are used by fighter selection, Character Archive and idle combat display. The source does not label every pose as a specific action, so movement, attacks, guard, jumps, combos, special, ultimate, hit reaction and fall remain procedural until proper labelled sequences are imported.

## Gameplay data provenance
The source supplies names and visual direction, not verified balance. The added stats, roles and signature routes are first-pass implementation defaults in `assets/fighters/fighter_roster_30.json` and require playtesting. Slot 30 has no invented identity.


Legacy names are retained in the machine-readable roster fields `legacy_name` and `legacy_name_en`; fighter IDs, roster slots, and atlas bindings are unchanged.
