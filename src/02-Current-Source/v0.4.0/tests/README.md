# Potreby verification

Native CTest covers the 14-fighter catalogue, every unique signature/comeback route, legacy Ivan/Mora passives, anti-spam, Fake-Out, Just Guard and Wall-Splat.

Reaper acceptance tests now cover the 14-fighter data table, per-fighter stats/signatures, nine arenas and campaign opponent rotation. They are authored but remain unexecuted until the Reaper reference runtime is present.


The standalone smart-plan generator is also compiled and exercised by the
`potreby.combat-planner` CTest target. It verifies deterministic seeded plans,
context-sensitive action distributions and output vocabulary. This test target
does not, by itself, claim that the planner is wired into the live match host.
