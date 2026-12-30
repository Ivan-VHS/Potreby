#!/usr/bin/env python3
"""Validate Potreby's checked-in GitHub delivery-policy contract."""

from __future__ import annotations

import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def read_text(relative: str) -> str:
    return (ROOT / relative).read_text(encoding="utf-8")


def main() -> int:
    ruleset = json.loads(read_text(".github/rulesets/potreby-main.json"))
    conditions = ruleset.get("conditions", {}).get("ref_name", {})
    if ruleset.get("target") != "branch":
        raise SystemExit("ruleset target must remain branch")
    if conditions.get("include") != ["~DEFAULT_BRANCH"] or conditions.get("exclude") != []:
        raise SystemExit("ruleset must target only ~DEFAULT_BRANCH; never use ~ALL")

    rules = ruleset.get("rules", [])
    by_type = {rule.get("type"): rule.get("parameters", {}) for rule in rules}
    if set(by_type) != {"required_status_checks", "pull_request", "deletion", "non_fast_forward"}:
        raise SystemExit("ruleset contains an unexpected rule set; review before applying")
    status = by_type["required_status_checks"]
    required = status.get("required_status_checks", [])
    if [item.get("context") for item in required] != ["Potreby Fast Gate"]:
        raise SystemExit("Potreby Fast Gate must be the single required status check")
    if required[0].get("integration_id") != 15368:
        raise SystemExit("required status check must be issued by the GitHub Actions app (15368)")
    if status.get("strict_required_status_checks_policy") is not True:
        raise SystemExit("main must require an up-to-date fast-gate result")
    if "required_deployments" in by_type:
        raise SystemExit("post-merge github-pages deployment must not gate PR merge")

    pull_request = by_type["pull_request"]
    if pull_request.get("required_approving_review_count") != 0:
        raise SystemExit("single-maintainer workflow currently expects zero required approvals")
    if pull_request.get("required_review_thread_resolution") is not True:
        raise SystemExit("all review conversations must be resolved")
    if pull_request.get("allowed_merge_methods") != ["squash"]:
        raise SystemExit("main must allow squash merges only")
    if ruleset.get("bypass_actors") != []:
        raise SystemExit("do not add ruleset bypass actors")

    fast_gate = read_text(".github/workflows/pr-fast-gate.yml")
    if "name: Potreby Pull Request Gate" not in fast_gate:
        raise SystemExit("fast-gate workflow name changed without updating automation")
    if "name: Potreby Fast Gate" not in fast_gate or "merge_group:" not in fast_gate:
        raise SystemExit("stable fast-gate check or merge_group support is missing")

    auto_merge = read_text(".github/workflows/auto-merge.yml")
    if "pull_request_target:" not in auto_merge or "automerge" not in auto_merge:
        raise SystemExit("opt-in auto-merge must be explicit")
    if "actions/checkout" in auto_merge:
        raise SystemExit("auto-merge workflow must never check out or execute PR source")
    if "checks.listForRef" not in auto_merge or "check.head_sha === pr.head.sha" not in auto_merge:
        raise SystemExit("auto-merge must require a successful check on the exact current PR head SHA")
    if "check.app?.id === 15368" not in auto_merge:
        raise SystemExit("auto-merge must require a check published by GitHub Actions")
    if 'labels.has("full-ci")' not in auto_merge:
        raise SystemExit("deep-CI PRs must require manual merge")
    if "unresolvedThread" not in auto_merge:
        raise SystemExit("unresolved review threads must block auto-merge")
    if "contents: write" in auto_merge:
        raise SystemExit("auto-merge token must not have contents:write")

    labels = json.loads(read_text(".github/labels.json"))
    label_names = {item.get("name") for item in labels}
    if not {"automerge", "full-ci"}.issubset(label_names):
        raise SystemExit("automerge and full-ci opt-in labels must be defined")

    full_ci = read_text(".github/workflows/ci.yml")
    if "full-ci" not in full_ci:
        raise SystemExit("deep CI must remain opt-in for pull requests")

    print("POTREBY_DEV_FLOW_CONTRACT:PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
