# Potreby — 29 named fighters / 30 roster slots

The game had fourteen established named characters. The supplied atlas adds these fifteen:

| Game slot | Fighter | Role | Signature |
|---:|---|---|---|
| 15 | SAMBO | Sambo / Counter grappler | SAMBO SLAM |
| 16 | UTKA | Agile / Rushdown feinter | WING FLASH |
| 17 | KLOZ | Technical / Trap builder | GEAR LOCK |
| 18 | ILLIDIA | Agile / Precision striker | AZURE DRIVE |
| 19 | HELLDUCK | Heavy / Armored machine | CORE BREAKER |
| 20 | BLOB | Power / Heavy brawler | GOLD KNUCKLE |
| 21 | REAPER | Evasive / Ambush rushdown | SCYTHE STEP |
| 22 | NUN | Defensive / Punish specialist | VEIL COUNTER |
| 23 | SAINTSI | Balanced / Chain technician | GOLDEN FORM |
| 24 | FRAGILE | Counter / Evasive recovery | GLASS TURN |
| 25 | LUCI | Technical / Rhythm pressure | CIRCUIT POP |
| 26 | KLIPOT | Control / Mid-range specialist | PURPLE THREAD |
| 27 | TOOLNG | Heavy / Utility grappler | WRENCH DRIVER |
| 28 | REAPERCRIPPLE | Rushdown / Stylish mix-up | PINK RIOT |
| 29 | OPLAGUE | Control / Debuff specialist | PLAGUE MARK |
| 30 | Reserved | Not selectable | — |

## Atlas binding
The transparent combat pose atlas is a 5×3 grid of 128×128 cells. Cell 1 maps to SAMBO; cell 15 maps to OPLAGUE. Original slots 1–14 keep their existing art and procedural renderer.

The new poses are used by fighter selection, Character Archive and idle combat display. The source does not label every pose as a specific action, so movement, attacks, guard, jumps, combos, special, ultimate, hit reaction and fall remain procedural until proper labelled sequences are imported.

## Gameplay data provenance
The source supplies names and visual direction, not verified balance. The added stats, roles and signature routes are first-pass implementation defaults in `assets/fighters/fighter_roster_30.json` and require playtesting. Slot 30 has no invented identity.
