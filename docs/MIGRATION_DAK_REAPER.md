# DAK and Reaper source consolidation

## Goal

Bring the full tracked source trees of DAK and Reaper into the Potreby repository as ordinary directories, while keeping Potreby's own game files intact.

## Destination layout

- `integrated/DAK/` — complete tracked DAK repository snapshot, including its OS/kernel work, host and desktop/mobile surfaces, contracts, documentation, project catalog and current `projects/potreby` source.
- `integrated/Reaper/` — complete tracked Reaper repository snapshot, including the language specification, frontends, reference runtime, compiler work, standard library, editor/tooling, tests, contracts, documentation and HYR engine.

This is a source-tree import, not a submodule link. The imported files become part of Potreby's Git tree. The original DAK and Reaper repositories remain unchanged.

## Source revisions

The import workflow reads the then-current `main` commit from each upstream repository and records the exact source commits, tree IDs, tracked-file counts and sizes in `SOURCE_IMPORT_MANIFEST.json`. Gitlink entries declared by DAK or Reaper are recorded separately in each imported root's `SOURCE_GITLINKS.json`; the nested repositories are independent sources, not ordinary files stored in the parent repository.

## Domain boundaries

Potreby remains the fighting game and owns its game-specific canon, roster, combat rules, match state, damage, rounds, replay semantics, assets and player-facing experience.

DAK remains the operating-system and host-platform source. Its kernel and desktop components are platform code and integration targets; they are not copied into the game's combat loop or treated as game logic.

Reaper remains the programming-language/toolchain source. HYR remains a general-purpose game engine. They can provide language and engine capabilities through explicit, versioned interfaces, but they do not become a second authority for Potreby's match simulation.

The existing HYR host bridge remains deferred until DAK's public animation/render APIs and CMake targets are reconciled. Source import is not evidence that a live-window bridge or runtime feature is implemented.

## Verification

After import, verify the recorded source revisions and manifest, then inspect the directory sizes and file counts. Potreby's current game source, canon, art, audio and historical snapshots are retained. No existing source directory is deleted or overwritten by the import.

## Checkout

After the consolidation branch is reviewed and merged, a normal clone of Potreby includes the imported files directly:

```sh
git clone https://github.com/Ivan-VHS/Potreby.git
```

No submodule initialization is needed.
