# Potreby — fighter atlas and motion integration

## 2027 roster binding

The native game contains 29 named fighters in fixed slot order:

| Slot | Display name | Legacy name |
|---:|---|---|
| 1 | VAYN | Ivan |
| 2 | MORVA | Mora |
| 3 | KAIRO | Kurt |
| 4 | VYRA | Vita |
| 5 | RUNE | R-01 |
| 6 | BRIX | Blop |
| 7 | SHADE | Shadow |
| 8 | KREO | Skech |
| 9 | VEXA | Vera |
| 10 | LYRA | Leia |
| 11 | MARZ | Marta |
| 12 | NYX | Nika |
| 13 | BORO | Boris |
| 14 | MAKO | Max |
| 15 | GRIP | SAMBO |
| 16 | DUKA | UTKA |
| 17 | KLO | KLOZ |
| 18 | ILIX | ILLIDIA |
| 19 | HELIX | HELLDUCK |
| 20 | BRUT | BLOB |
| 21 | VANTA | REAPER |
| 22 | NULL | NUN |
| 23 | SAINT | SAINTSI |
| 24 | FRAY | FRAGILE |
| 25 | LUX | LUCI |
| 26 | KLYRA | KLIPOT |
| 27 | TORQ | TOOLNG |
| 28 | RIOT | REAPERCRIPPLE |
| 29 | OXIDE | OPLAGUE |
| 30 | RESERVED | — |

Blop and BLOB are distinct identities (BRIX and BRUT). Fighter IDs, slots and atlas coordinates remain stable after the display-name update.

## Atlas Library in the native game

The active C++20/X11 application contains an Atlas Library screen:

- Press **5** on the title screen to open it.
- From Character Archive, select a fighter and press **Enter**.
- Use **Left/Right** to browse fighters, **Tab** to mirror the preview, and **Esc** to return.
- The screen shows the character's current art source, signature and motion-clip contract.
- Right-hand punch, left-hand punch, right-leg kick and left-leg kick are listed separately so missing handedness-specific art cannot be hidden by a generic “attack” label.

## Verified current art state

| Slots | Available art | Runtime use |
|---|---|---|
| 1–14 | Existing 256×256 portrait atlas (64×64 tiles) | Character portraits plus native vector full-body renderer |
| 15–29 | Transparent 640×384 combat pose atlas (5×3 cells, 128×128 each) | One reference pose per fighter; idle/preview source |
| 30 | No fighter assigned | Reserved; not selectable |

The combat pose atlas is built from checked-in base64 parts by CMake and checked against its expected SHA-256 digest. Each cell is bound to one fighter in slots 15–29.

## Motion contract and honest status

The Atlas Library enumerates the target movement set:

- Idle / ready pose
- Walk / backstep, run / dash, crouch and jump
- Punch with right hand and punch with left hand
- Kick with right leg and kick with left leg
- Guard / parry
- Combo 03–10, special and ultimate
- Hit / counter reaction, fall / knockdown, get up / recover
- Taunt / greet / mock
- Left-facing and right-facing variants

These labels are the required clip contract, not proof that the frame sequences already exist. Dedicated action-labelled sprite frames are still pending. The native combat loop currently resolves Hand, Foot and Guard as gameplay actions and uses the procedural/vector fighter renderer when action-specific sprite clips are unavailable. The left/right preview currently mirrors the available pose; independent direction-specific animation sequences are not yet present.

## Production acceptance gate for future sprite sheets

A candidate sprite sheet must not be connected to a live action until it passes all of the following:

1. One stable character identity, silhouette, costume, proportions and palette across every frame.
2. Explicit frame labels, frame order, timing and loop boundaries for each action.
3. Separate handedness and leg-side sequences where required; no relabelling a generic mirrored attack as a distinct authored action.
4. Consistent baseline, frame canvas, pivot, hit/contact pose and collision reference.
5. Genuine RGBA transparency with clean alpha edges; no opaque checkerboard, baked background, halos or clipped limbs.
6. Plausible weight transfer, balance, joint ranges, foot placement and continuous motion between adjacent frames.
7. Mirrored-side inspection for asymmetrical costume elements and mechanically important attack hands/legs.
8. Automated atlas bounds, frame-count, duplicate-frame, empty-frame and alpha checks, followed by an in-game visual review.

No placeholder frame duplication is used to satisfy frame counts. Missing clips remain procedural until authored, labelled and validated frames are checked in.

## Gameplay profile data

The fighter_roster_30.json manifest records roster IDs, first-pass stats, roles and signatures for all named fighters. These values require playtesting and are not inferred from the artwork.

## Build and test

The root CMake build assembles the transparent combat atlas. Run the native quality checks with:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/bin/potreby --self-test

CTest covers the existing animation catalog, atlas cell offsets, PNG loading, alpha masking and scaling. The native self-test also covers Atlas Library navigation (title shortcut, fighter advance, mirrored preview toggle and return to Character Archive).
