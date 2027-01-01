# Potreby arena render consumer profile v1

Potreby owns fighters, combat resolution, hit confirms, move timing, stage rules and balance. This profile describes how Potreby may request HYR presentation capabilities for an arena scene; it does not transfer gameplay authority to the engine or renderer.

The visual priority is fighter silhouette, pose readability, hit sparks and warning telegraphs. Optional bloom, fog, screen shake, motion blur and high-cost reflection effects are always subordinate to readable combat cues and user accessibility settings. The profile keeps the simulation tick at 60 Hz and explicitly forbids render cadence or post-processing from mutating combat state.

The low preset must disable optional heavy effects before reducing fighter contrast or input feedback. The high/ultra profile may request volumetrics or ray tracing only when the active backend advertises and qualifies those capabilities. Unsupported features fall back to a documented reduced presentation, not to altered game logic.

The manifest is a consumer profile only. It does not claim that Potreby's live scene currently submits the new native HYR render graph.
