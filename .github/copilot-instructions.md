# GitHub Copilot instructions — Potreby

Read the repository root SYSTEM_CONTEXT.prompt and IVAN_VHS_STYLE_MANIFESTO.md before implementing or reviewing changes. Also read CONTRIBUTING.md, the active-source map, architecture notes, combat/data contracts, asset licensing guidance and relevant tests.

## Potreby-specific engineering boundaries

- Preserve the native C++20/X11 implementation and the current active-source versus historical-prototype boundary.
- Preserve deterministic 60 Hz combat simulation and stable replay behavior.
- Validate fighter, roster, arena, animation and resource manifests against their owning schemas.
- Keep placeholder, atlas-backed, procedural and fully authored assets clearly distinguished.
- Do not add hidden network dependencies or make optional local AI/NVIDIA tooling mandatory.
- Keep audio production systems owned by VentuSample; do not duplicate audio engines here.

## Shared style and review rules

- Inspect source ownership and existing contracts before proposing changes; integrate existing systems before adding modules.
- Preserve local safety, API/ABI, licensing and resource-bound contracts.
- Use idiomatic C++ and repository build/test commands. Add deterministic regression tests for changed behavior.
- Report only concrete defects with reproduction and evidence. Do not invent runtime or test results.
- Keep secrets, private data and unlicensed assets out of commits.
- Do not weaken branch protection or required review policy.
