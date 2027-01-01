# Integrated repository snapshots

The `integrated/` tree contains imported or compatibility snapshots of related repositories. These copies are not independent project owners and must not become a second implementation source or backlog.

Use the canonical GitHub repository for each subsystem. The current ownership graph is stored in the owner's `.architecture/system-core.v1.json`; use its `SYSTEM_CORE.md` and validation gate as the entrypoint. In particular, the Reaper game-engine roadmap is a language-level integration contract owned by Reaper, while the reusable engine runtime is owned by HopeYouRise.

Potreby is a consuming game application. Its own combat, native host, presentation bridge and replay/compute responsibilities are defined only by Potreby's system-core manifest.
