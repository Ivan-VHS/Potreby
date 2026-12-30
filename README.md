# Potreby: Native C++20 Fighting Game for Linux

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)


> **Project Atlas:** [Native Markdown architecture map](PROJECT_ATLAS.md)


**A native tactical fighting-game prototype with a 29-fighter roster.**
[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

![Potreby demo preview — Illidia vs Blob](POTREBY_Impact_03_Illidia_vs_Blob.gif)

## Features

- Optional native local-only AI assistant through the DAK Offline AI host; no hosted provider, API key, remote fallback or network endpoint is supported. CPU inference is the baseline; optional local NVIDIA profiling remains available through Nsight Systems. See [Potreby Local Offline AI Integration](docs/NVIDIA_OPENAI_INTEGRATION.md).

- Native Linux application built with C++20, CMake and X11; no cloud service is required.
- 29 named fighters in the roster catalog. The 30th roster slot is reserved and is not selectable.
- 15 added fighter entries have pose-atlas material; the original 14 use the portrait atlas and vector/procedural fallbacks while animation work continues.
- Before each round, both sides commit to exactly eight ordered cells, each set to Hand, Foot or Guard.
- Once plans are locked, the full round resolves automatically in a deterministic 60 Hz simulation. No manual movement or attacks are accepted during resolution.
- Fighter data, arena definitions and sprite/resource manifests are versioned with the source.

## Project status

**Prototype.** The repository records 29 named fighters, but that does not mean every fighter has a finished frame-by-frame animation set. Pose-atlas coverage and the original portrait/vector fallback path are both represented in the current content. Animation completion, combat tuning and broader gameplay validation remain in progress.

The game currently targets Linux x86_64 with X11. Windows and macOS builds are not claimed. Online PvP, rollback networking and spectator mode are not represented as released features.

## Requirements

- Linux x86_64 with an X11 desktop session.
- A C++20 compiler and CMake 3.20 or newer.
- X11 and libpng development packages.
- Python 3 for asset assembly and project-data validation.
- FFplay from FFmpeg is optional and is used for local soundtrack playback when available.

On Debian or Ubuntu, the build dependencies can be installed with:

~~~bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev python3
~~~

Package names may differ on other Linux distributions.

## Quick start

~~~bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
~~~

The launcher configures the CMake build, compiles the native game and starts the resulting application. The game requires an available X11 display.

## Build and test

Configure and build the project:

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
~~~

Run the registered native tests and validate the versioned project data:

~~~bash
ctest --test-dir build --output-on-failure --no-tests=error
python3 tools/validate_data.py
~~~

These commands run the repository's local verification suite. GitHub Actions workflows are currently absent; no remote CI pass is implied.

## Controls

See the [Potreby 0.4.0 controls guide](02-Current-Source/v0.4.0/docs/controls.md) for menu navigation, fighter and arena selection, and the eight-slot round plan. After both plans are locked, combat resolves automatically; only pause/resume remains available.

## Project layout

| Path | Purpose |
|---|---|
| 02-Current-Source/v0.4.0/ | Active native game source, fighter data, assets and product documentation |
| docs/ | Repository-level architecture and project documentation |
| tests/ | Native and project-level tests |
| tools/ | Data, asset and release utilities |
| run-potreby.sh | Configure, build and launch the Linux application |

## FAQ

Run `python tools/repository_atlas.py` to create `ATLAS.md`, a GitHub-renderable repository map. Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

The **Repository Atlas** GitHub Actions workflow publishes the Markdown map as a downloadable artifact on pushes to `main`; it can also be started manually from Actions.

### Is the game finished?

No. Potreby is a prototype. Fighter presentation, animation coverage, combat tuning and gameplay validation are still being developed.

### Are all 29 fighters fully animated?

No. The roster catalog contains 29 named entries. Fifteen added fighters have pose-atlas material; the original fourteen use portrait-atlas and vector/procedural fallbacks. A roster entry is not a claim that its complete animation set is finished.

See the [Potreby SEO, Google visibility, SERM, SMM, CRM and ROI playbook](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md), the [offline Markdown visibility audit](growth/search_visibility_audit.py) and the [Google Sheets workbook](growth/google_sheets_dashboard.gs). The playbook preserves the canonical eight-slot Hand / Foot / Guard round mechanic.


## Market, enterprise and growth strategy

See the [2027 market positioning, enterprise packaging, SaaS fit, SEO and 90-day growth plan](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md). It distinguishes current capabilities from commercial roadmap items and defines measurable adoption goals.


## Product site and market operations

- **Public product page source:** [product-site/index.html](product-site/index.html)
- **Quick start, team evaluation and alternatives:** [product-site/guides/](product-site/guides/)
- **Market, demo and enterprise runbook:** [marketing/GO_TO_MARKET_SYSTEM.md](marketing/GO_TO_MARKET_SYSTEM.md)
- **Privacy-safe CRM import template:** [marketing/crm/lead-import-template.csv](marketing/crm/lead-import-template.csv)
- **Search and growth strategy:** [docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md)

The product site is a static source in this repository. Its quality workflow checks titles, descriptions, headings, structured data, local links and accessibility basics. After this change is merged, enable **Settings → Pages → Build and deployment → Source: GitHub Actions** to publish it. Verify the generated Pages URL before adding canonical URLs, a sitemap or a custom domain. The CRM template contains pseudonymous IDs only; keep contact data in an approved CRM, not in Git.
