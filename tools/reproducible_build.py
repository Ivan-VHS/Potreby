#!/usr/bin/env python3
"""Run a CMake preset and record native build/test evidence."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import shlex
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
REPORT_ROOT = ROOT / "build" / "reproducible"


def run(command: list[str], env: dict[str, str], cwd: Path) -> dict[str, Any]:
    started = datetime.now(timezone.utc)
    process = subprocess.run(
        command,
        cwd=cwd,
        env=env,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        check=False,
    )
    finished = datetime.now(timezone.utc)
    return {
        "command": command,
        "started_utc": started.isoformat(),
        "finished_utc": finished.isoformat(),
        "exit_code": process.returncode,
        "output": process.stdout[-200_000:],
    }


def source_epoch() -> str:
    try:
        completed = subprocess.run(
            ["git", "show", "-s", "--format=%ct", "HEAD"],
            cwd=ROOT,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL,
            check=True,
        )
        value = completed.stdout.strip()
        if value.isdigit():
            return value
    except (OSError, subprocess.CalledProcessError):
        pass
    return "0"


def compiler_identity(env: dict[str, str]) -> dict[str, str]:
    executable = "cl" if os.name == "nt" else "c++"
    finder = ["where", executable] if os.name == "nt" else ["which", executable]
    resolved = subprocess.run(
        finder, cwd=ROOT, env=env, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False
    )
    if resolved.returncode != 0:
        return {"name": executable, "path": "not-found", "version": "unknown"}
    path = resolved.stdout.strip().splitlines()[0]
    probe_command = ["cl"] if os.name == "nt" else ["c++", "--version"]
    probe = subprocess.run(
        probe_command, cwd=ROOT, env=env, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False
    )
    first = next((line.strip() for line in probe.stdout.splitlines() if line.strip()), "unknown")
    return {"name": executable, "path": path, "version": first}


def artifact_hashes(directory: Path) -> list[dict[str, Any]]:
    records = []
    excluded = {".pdb", ".ilk", ".obj", ".o", ".lib", ".a"}
    if not directory.exists():
        return records
    for path in sorted(directory.rglob("*")):
        if not path.is_file() or path.suffix.lower() in excluded:
            continue
        digest = hashlib.sha256()
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        records.append({
            "path": path.relative_to(ROOT).as_posix(),
            "size": path.stat().st_size,
            "sha256": digest.hexdigest(),
        })
    return records


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preset", choices=("linux-release", "windows-release"), required=True)
    parser.add_argument("--skip-repository-audits", action="store_true")
    parser.add_argument("--enable-crypto", action="store_true",
                        help="compile and test the libsodium Ed25519 path")
    args = parser.parse_args()

    output_dir = REPORT_ROOT / args.preset
    output_dir.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.update({
        "TZ": "UTC",
        "PYTHONHASHSEED": "0",
        "SOURCE_DATE_EPOCH": source_epoch(),
    })
    if os.name != "nt":
        env["LC_ALL"] = "C.UTF-8"
        env["LANG"] = "C.UTF-8"

    steps = []
    configure_command = ["cmake", "--preset", args.preset]
    if args.enable_crypto:
        configure_command.append("-DPOTREBY_ENABLE_REPLAY_SIGNATURES=ON")
    configure = run(configure_command, env, ROOT)
    steps.append(configure)
    if configure["exit_code"] == 0:
        steps.append(run(
            ["cmake", "--build", "--preset", args.preset, "--parallel"],
            env, ROOT))
    if steps[-1]["exit_code"] == 0:
        test_command = ["ctest", "--preset", args.preset, "--no-tests=error"]
        if args.preset == "windows-release":
            test_command.extend(["-C", "Release"])
        steps.append(run(test_command, env, ROOT))

    if steps[-1]["exit_code"] == 0 and not args.skip_repository_audits:
        validation_commands = [
            ["python", "tools/validate_data.py"],
            [
                "python", "tools/validate_assets.py",
                "--sprite-manifest", "Manifests/sprite-atlas-manifest.v1.json",
                "--audio-manifest", "Manifests/audio-source-library.v1.json",
                "--layer-manifest", "Manifests/presentation-layers.v1.json",
                "--moveset", "Manifests/default-moveset.v1.json",
                "--asset-root", ".",
            ],
            ["python", "tools/validate_ecosystem_calibration.py"],
            [
                "python", "tools/repository_audit.py", "--check",
                "--json-out", str(output_dir / "repository-audit.json"),
            ],
        ]
        for command in validation_commands:
            result = run(command, env, ROOT)
            steps.append(result)
            if result["exit_code"] != 0:
                break

    report = {
        "schema": "potreby.reproducible-build-report.v1",
        "preset": args.preset,
        "recorded_at_utc": datetime.now(timezone.utc).isoformat(),
        "source_epoch": env["SOURCE_DATE_EPOCH"],
        "platform": platform.platform(),
        "python": sys.version,
        "cmake": run(["cmake", "--version"], env, ROOT),
        "compiler": compiler_identity(env),
        "steps": steps,
        "success": bool(steps) and all(item["exit_code"] == 0 for item in steps),
        "artifacts": artifact_hashes(ROOT / "build" / "presets" / args.preset),
    }
    report_path = output_dir / "build-report.json"
    report_path.write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    print(f"Build evidence: {report_path.relative_to(ROOT)}")
    print(f"Result: {'PASS' if report['success'] else 'FAIL'}")
    if not report["success"]:
        for step in steps:
            if step["exit_code"] != 0:
                print(shlex.join(step["command"]), file=sys.stderr)
                print(step["output"][-8000:], file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
