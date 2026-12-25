# Potreby Combo Arena — Reaper semantic source

The HTML combat prototype is mapped to the Reaper native UI scene contract. The scene gives stable IDs to the arena, fighters, health/status metrics, combat history and seven action controls.

Combat commands are explicit: `combat.attack`, `combat.feint`, `combat.block`, `combat.undo_step`, `combat.clear_round`, `combat.start_round` and `combat.next_fight`. Reaper declares the action intent; the game runtime remains responsible for state transitions and validation.

**Compatibility boundary:** the original HTML remains available until the Reaper UI renderer and game event adapter pass interaction and visual parity checks.


## Product and UI shell routes

The product landing page and the 2027 tactical workspace shell now have separate
semantic Reaper scenes and source-provenance entries:

- `product-site/index.html` → `web.potreby.product_site`
- `ui/2027/index.html` → `web.potreby.ui_2027`

The product page exposes documented download, documentation and source links.
The 2027 shell describes local preview actions (navigation, eight-cell cycling
and local search); “Resolve round” remains explicitly disconnected from the
native game engine. These descriptors do not claim that legacy page scripts
have already been replaced.
