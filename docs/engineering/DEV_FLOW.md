# Potreby development flow and ruleset

## Audit snapshot

The repository-level GitHub ruleset audited on 2026-12-28 is ruleset `30406349`, named `main`, active and scoped to `~DEFAULT_BRANCH`.

Observed configuration:

- Required status checks are empty.
- Required approving reviews: 0.
- Review-thread resolution is not required.
- A `github-pages` deployment is required.
- Deletion and non-fast-forward updates are blocked.
- Bypass actor list is empty; the current user cannot bypass this ruleset.
- Repository setting `allow_auto_merge` is enabled.
- Repository setting `allow_update_branch` is enabled.
- Merge, squash and rebase are currently enabled at repository level.
- The `main` branch API reports `protected: true`, while legacy protection status checks are disabled. The separate branch-protection endpoint could not be read with the connected GitHub permission set.

Important scope clarification: the observed ruleset condition is `~DEFAULT_BRANCH`, not `~ALL`. It targets the default branch only; the repository's feature branches are not covered by this repository ruleset. Do not replace it with `~ALL`.

## Target operating model

Use two lanes:

1. **Fast lane:** every PR into `main` runs one stable required check, `Potreby Fast Gate`. It performs one optimized native build, CTest/Python acceptance, data validation, asset validation and ecosystem calibration.
2. **Deep lane:** Debug + Release matrix, historical-core conformance, ASan/UBSan, packaging and repository-history checks run on `main`, weekly, on demand, or on a PR carrying the `full-ci` label.

Specialized workflows stay path-scoped. Security scanning remains enabled for PRs. Browser visual regression only runs when browser/UI surfaces change.

## Proposed main ruleset

The canonical API payload is `.github/rulesets/potreby-main.json`.

- Scope only `~DEFAULT_BRANCH`.
- Require `Potreby Fast Gate` from the GitHub Actions integration (`integration_id: 15368`) and require the branch to be up to date.
- Require all review conversations to be resolved.
- Keep approval count at zero for the current single-maintainer workflow; the opt-in label is explicit merge intent, not a review bypass.
- Keep the unattributed-change extra-approval safeguard.
- Allow squash only.
- Keep deletion and non-fast-forward protection.
- Remove the `github-pages` required deployment. The current Pages deployment is a post-merge `push: main` workflow, so it cannot be used as the PR's pre-merge deployment gate.

No feature-branch ruleset is proposed. Feature branches remain writable and can receive commits without waiting for main-branch CI; they are validated when a PR targets `main`.

## Apply the ruleset

The GitHub connection available to this task can read rulesets but does not expose a ruleset write operation. Therefore, the active GitHub setting has not been changed by this commit.

After merging the workflow changes, apply the proposed payload with an administrator-authenticated GitHub CLI session:

```sh
gh api --method PUT repos/Ivan-VHS/Potreby/rulesets/30406349 \
  --input .github/rulesets/potreby-main.json
```

Then verify the live configuration:

```sh
gh api repos/Ivan-VHS/Potreby/rulesets/30406349
```

Confirm the response includes `Potreby Fast Gate` with `integration_id: 15368`, `required_review_thread_resolution: true`, `allowed_merge_methods: ["squash"]`, no `required_deployments`, and `~DEFAULT_BRANCH`.

## Opt-in automation

The `Bootstrap development labels` workflow creates these labels on the first push to main after rollout (or through workflow_dispatch):

| Label | Meaning |
|---|---|
| `automerge` | Enable squash auto-merge after the current fast-gate SHA succeeds. |
| `full-ci` | Run the expensive full matrix for this PR. |

The `Opt-in Potreby Auto-Merge` workflow:

- runs without checking out or executing PR source;
- accepts only same-repository PRs targeting `main`;
- requires the `automerge` label and a successful fast-gate check from GitHub Actions (`app.id: 15368`) for the exact current head SHA;
- refuses draft PRs, `full-ci` PRs, blocking labels, unresolved review threads and latest `CHANGES_REQUESTED` reviews;
- requests GitHub squash auto-merge but does not bypass rulesets, status checks, review-thread resolution or other repository policy.

Auto-merge is not enabled by default for every PR. Apply the label only after checking the diff and deciding that the change is small, reversible and safe to merge automatically.

## Queue and CI economics

- Concurrency cancels superseded runs for the same PR/ref while preserving other PRs.
- The Actions Queue Governor remains responsible for pruning only superseded queued runs.
- The fast gate is a single stable required context, avoiding a long list of matrix job names in the ruleset.
- Full CI stays available with the `full-ci` label and on the weekly schedule.
- The merge queue is deliberately not required in this single-maintainer setup. Add it only when concurrent independent contributors make serialized merge batches worthwhile; if enabled, keep the `merge_group` trigger in the fast gate.

## Rollout sequence

1. Check out this feature branch and apply `.github/rulesets/potreby-main.json` before merging; verify that the live ruleset no longer requires the post-merge `github-pages` deployment.
2. Merge this rollout PR manually. Do not add `automerge` to the rollout PR itself.
3. Confirm the label-bootstrap workflow has created `automerge` and `full-ci`.
4. Open a small test PR, confirm `Potreby Fast Gate` is a stable check name, and merge it manually.
5. Add `automerge` to a second low-risk PR and confirm GitHub merges only after the required gate passes.
6. Use `full-ci` for the first high-risk change and inspect the deep-lane results.

## Safety invariants

- No rule applies to `~ALL`.
- No auto-merge workflow checks out or runs untrusted PR code with a write token.
- Auto-merge is opt-in, same-repository only, squash only, and tied to the exact head SHA.
- The fast gate never replaces release verification, the historical-core lane, sanitizers or security scanning.
- Never weaken a required validation just to turn CI green.
