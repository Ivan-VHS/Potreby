"""Regression tests for the Continuity Evidence Ledger validator."""
from __future__ import annotations

import copy
import json
import unittest
from pathlib import Path

from tools.validate_continuity_doctrine import ROOT, validate_ledger


class ContinuityLedgerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.ledger = json.loads(
            (ROOT / "docs" / "CONTINUITY_EVIDENCE_LEDGER_V1.json").read_text(encoding="utf-8")
        )

    def test_repository_baseline_is_structurally_valid(self) -> None:
        self.assertEqual(validate_ledger(self.ledger, ROOT, self.ledger["repository"]), [])

    def test_wrong_repository_is_rejected(self) -> None:
        errors = validate_ledger(self.ledger, ROOT, "other/project")
        self.assertTrue(any("repository mismatch" in error for error in errors))

    def test_duplicate_or_missing_control_id_is_rejected(self) -> None:
        data = copy.deepcopy(self.ledger)
        data["controls"][1]["id"] = data["controls"][0]["id"]
        errors = validate_ledger(data, ROOT, data["repository"])
        self.assertTrue(any("C001-C100 exactly once" in error for error in errors))

    def test_unsafe_candidate_path_is_rejected(self) -> None:
        data = copy.deepcopy(self.ledger)
        data["controls"][0]["candidate_evidence"] = [
            {"path": "../outside.txt", "meaning": "must be rejected"}
        ]
        errors = validate_ledger(data, ROOT, data["repository"])
        self.assertTrue(any("must stay inside the repository" in error for error in errors))

    def test_missing_candidate_path_is_rejected(self) -> None:
        data = copy.deepcopy(self.ledger)
        data["controls"][0]["candidate_evidence"] = [
            {"path": "does-not-exist.txt", "meaning": "candidate only"}
        ]
        errors = validate_ledger(data, ROOT, data["repository"])
        self.assertTrue(any("candidate path does not exist" in error for error in errors))

    def test_promoted_control_needs_assigned_check_and_evidence(self) -> None:
        data = copy.deepcopy(self.ledger)
        data["controls"][0]["status"] = "implemented"
        errors = validate_ledger(data, ROOT, data["repository"])
        self.assertTrue(any("promoted status requires an assigned verification command" in error for error in errors))
        self.assertTrue(any("promoted status requires reviewed evidence references" in error for error in errors))

    def test_non_string_status_is_rejected(self) -> None:
        data = copy.deepcopy(self.ledger)
        data["controls"][0]["status"] = []
        errors = validate_ledger(data, ROOT, data["repository"])
        self.assertTrue(any("unsupported status" in error for error in errors))

    def test_unknown_status_is_rejected(self) -> None:
        data = copy.deepcopy(self.ledger)
        data["controls"][0]["status"] = "complete"
        errors = validate_ledger(data, ROOT, data["repository"])
        self.assertTrue(any("unsupported status" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
