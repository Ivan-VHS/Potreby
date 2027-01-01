# DAK appearance adapter — Ivan-VHS/Potreby

Scope: game menus, inventory UI, HUD and loading surfaces.

Three theme tokens are provided: Signal Gold, Ivory and Blackline. The stylesheet is inert until imported by the owning UI and `data-dak-theme` is set on the product root. This is a prepared opt-in integration, not a completed restyle.

Guard: Does not change combat rules, game state, assets or the Potreby product identity.

Run `node --test integrations/dak-appearance/adapter.test.mjs` from the repository root. See the [canonical DAK appearance contract](https://github.com/Ivan-VHS/DAK/blob/main/distribution/dak-appearance-theme-contract.v1.json).
