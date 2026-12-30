#!/usr/bin/env python3
"""Generate a read-only, evidence-based map of the current repository."""
import argparse
import datetime
import json
import re
import sys
from pathlib import Path

GROUPS = {
    "Experience": {"apps", "applications", "app", "desktop", "desktop-native", "native_gui", "studio", "ui", "web", "web-surfaces", "site", "product-site", "mobile", "dashboard", "control-center", "mora", "portal", "workbench"},
    "Product domains": {"modules", "domains", "product-core", "projects", "project", "games", "animation", "compositing", "generation", "render", "pipeline", "timeline", "story", "media", "audio", "characters", "content", "research", "book", "catalogs", "training", "slices", "math", "models", "engines", "frameworks"},
    "Core & execution": {"src", "include", "core", "native", "kernel", "runtime", "backend", "language", "reaper", "crates", "foundation", "system", "boot", "services", "platform", "python", "csharp", "native-k3", "native-swift"},
    "Contracts & integrations": {"integrations", "integration", "federation", "ecosystem", "reaper_ecosystem", "adapters", "bindings", "contracts", "schemas", "interfaces", "connectors", "interop", "api", "apis"},
    "Verification & delivery": {"tests", "test", "conformance", "fixtures", "examples", "audit", "governance", "docs", "distribution", "packaging", "release", "scripts", "tools", "automation", "security", "quality", "spec", "formal", "assets", "artifacts", "evidence", "archive", "licenses"},
}
BUILD = {"CMakeLists.txt", "CMakePresets.json", "Cargo.toml", "pyproject.toml", "package.json", "Makefile", "go.mod", "Directory.Build.props", "pom.xml", "build.gradle", "meson.build"}
ENTRY = BUILD | {"README.md", "ARCHITECTURE.md", "CONTROL_CENTER.md", "main.rpr", "DIND.rpr", "dind_studio.rpr", "mkdocs.yml"}
SKIP = {".git", ".venv", "venv", "node_modules", "__pycache__", "build", "dist", "target", "out", "coverage"}


def scan(root):
    root = root.resolve()
    readme = (root / "README.md").read_text(encoding="utf-8", errors="replace") if (root / "README.md").exists() else ""
    title = next((re.sub(r"^#\s+", "", x).strip() for x in readme.splitlines() if x.startswith("# ")), root.name)
    lines = [x.strip().lstrip("> ").strip() for x in readme.splitlines()[1:30]]
    purpose = next((re.sub(r"\s+", " ", x).strip()[:220] for x in lines if len(x.strip()) > 24 and not x.strip().lower().startswith(("english", "русский", "українська", "简体中文"))), "Repository structure and engineering surfaces.")
    dirs = sorted((p for p in root.iterdir() if p.is_dir() and p.name not in SKIP and not p.name.startswith(".")), key=lambda p: p.name.lower())
    modules = {name: [] for name in GROUPS}
    for p in dirs:
        category = next((name for name, values in GROUPS.items() if p.name.lower() in values), "Product domains")
        if p.name.lower().startswith("native-") or p.name.lower().endswith("-native"): category = "Core & execution"
        if "test" in p.name.lower() or "audit" in p.name.lower(): category = "Verification & delivery"
        modules[category].append(p.name)
    architecture = []
    for folder in (".architecture", "contracts", "schemas"):
        base = root / folder
        if base.is_dir():
            architecture += [p.relative_to(root).as_posix() for p in sorted(base.iterdir()) if p.is_file() and p.suffix.lower() in {".json", ".yaml", ".yml", ".md"}]
            if folder in {"contracts", "schemas"}:
                for sub in sorted(base.iterdir()):
                    if sub.is_dir(): architecture += [p.relative_to(root).as_posix() for p in sorted(sub.iterdir()) if p.is_file() and p.suffix.lower() in {".json", ".yaml", ".yml", ".md"}]
    if not architecture: architecture = [p for p in ("ARCHITECTURE.md", "ECOSYSTEM_BOUNDARIES.md", "CONTROL_CENTER.md") if (root / p).exists()]
    workflows = []
    for folder in (root / ".github/workflows", root / ".forgejo/workflows"):
        if folder.is_dir(): workflows += [p.relative_to(root).as_posix() for p in sorted(folder.iterdir()) if p.is_file()]
    root_files = [p.name for p in root.iterdir() if p.is_file()]
    entry = [p for p in root_files if p in ENTRY or (p.endswith((".rpr", ".rprc")) and p.lower().startswith(("main", "dind")))][:24]
    build = [p for p in root_files if p in BUILD]
    tests = [p.name for p in dirs if p.name.lower() in {"tests", "test", "conformance", "fixtures", "spec", "specs"} or "test" in p.name.lower()]
    commands = []
    fence = re.escape(chr(96) * 3)
    for block in re.findall(fence + r"(?:sh|bash|shell|console)?\s*\n(.*?)" + fence + r"|~~~(?:sh|bash|shell|console)?\s*\n(.*?)~~~", readme, re.S | re.I):
        for raw in (block[0] or block[1]).splitlines():
            cmd = raw.strip().lstrip("$> ")
            if cmd.startswith(("cmake ", "ctest ", "make", "python ", "python3 ", "pytest", "cargo ", "npm ", "pnpm ", "dotnet ", "go ", "pip ", "uv ")): commands.append(cmd)
            if len(commands) >= 8: break
        if len(commands) >= 8: break
    return {"repo": root.name, "title": title, "purpose": purpose, "modules": modules, "count": len(dirs), "architecture": architecture[:180], "workflows": workflows, "entry": entry, "build": build, "tests": tests, "commands": commands}


def markdown(d, stamp):
    tick = chr(96)
    fence = tick * 3
    out = [f"# {d['title']} — Repository Atlas", "", f"> {d['purpose']}", "", f"_Generated {stamp} by {tick}tools/repository_atlas.py{tick}._", "", "## At a glance", "", "| Signal | Found |", "|---|---:|", f"| Module roots | {d['count']} |", f"| Architecture / contract files | {len(d['architecture'])} |", f"| CI workflows | {len(d['workflows'])} |", f"| Test roots | {len(d['tests'])} |", f"| Build manifests | {len(d['build'])} |", "", "## System reading path", "", fence + "mermaid", 'flowchart LR', '  A["Experience"] --> B["Product domains"] --> C["Core & execution"] --> D["Contracts & integrations"] --> E["Verification & delivery"]', fence, "", "This is a navigation path, not an inferred dependency graph. Architecture registries remain authoritative.", "", "## Module shelves", ""]
    for name, values in d["modules"].items():
        if values: out += [f"### {name}", "", ", ".join(f"{tick}{v}/{tick}" for v in values), ""]
    out += ["## Architecture & contracts", ""] + ([f"- [{p}]({p})" for p in d["architecture"]] or ["- No architecture registry detected; use the project documentation."])
    out += ["", "## Delivery", "", "Build manifests: " + (", ".join(f"{tick}{x}{tick}" for x in d["build"]) or "none detected") + ".", "", "Test roots: " + (", ".join(f"{tick}{x}/{tick}" for x in d["tests"]) or "none detected") + ".", "", f"Discovered {len(d['workflows'])} workflow files."]
    out += [f"- [{p}]({p})" for p in d["workflows"][:24]]
    out += ["", "## Entry points", ""] + ([f"- [{p}]({p})" for p in d["entry"]] or ["- Start with README.md."])
    if d["commands"]: out += ["", "## Commands copied from README", "", fence + "sh"] + d["commands"] + [fence]
    out += ["", "## Integrity rules", "", "- A directory is an inventory signal, not proof of runtime integration.", "- Existing architecture manifests and contracts remain the source of truth.", "- The generator only writes Atlas reports; it does not alter project modules.", ""]
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description="Generate a Markdown-only repository atlas.")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--check", action="store_true", help="validate discovered architecture JSON")
    args = parser.parse_args()
    root = args.root.resolve()
    if not root.is_dir(): print("Repository root not found", file=sys.stderr); return 2
    data = scan(root)
    if args.check:
        invalid = []
        for rel in data["architecture"]:
            if rel.endswith(".json"):
                try: json.loads((root / rel).read_text(encoding="utf-8"))
                except (OSError, json.JSONDecodeError) as exc: invalid.append(f"{rel}: {exc}")
        if invalid: print("Atlas check failed:\n" + "\n".join(invalid)); return 1
        print(f"Atlas check passed: {data['count']} module roots, {len(data['architecture'])} architecture files, {len(data['workflows'])} workflows."); return 0
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
    out = (args.output_dir or root).resolve(); out.mkdir(parents=True, exist_ok=True)
    (out / "ATLAS.md").write_text(markdown(data, stamp), encoding="utf-8")
    print(f"Generated Markdown map {out / 'ATLAS.md'} for {data['repo']}."); return 0

if __name__ == "__main__": raise SystemExit(main())
