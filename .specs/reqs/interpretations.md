# Current interpretations

## Reject unusable Auto-Explore pathfinder results — 2026-12-05

- **Decision:** Auto-Explore accepts a candidate only when its route is usable; reject an empty route to a different tile before path traversal. Keep the global `FindPath` broken-path result and `Path::Next` assertion unchanged.
- **Basis:** `UnitAstar::FindPath` can return a broken-path result after the fallback clears `good_path`; `Path::Clear` resets the start to `(-1,-1)`. Auto-Explore previously trusted the boolean result. The existing design requires reachable legal paths. The historical run-11 caller remains inferred because no matching local PDB was found.
- **Decider:** AI, following the reachable-route contract and limiting the change to the Auto-Explore consumer.

## Auto-Explore persists across route endpoints and turns — 2026-11-16

- **Decision:** Preserve the same UNIT_ORDER_AUTO_EXPLORE order when its selected local path ends; let the queued GEV_CheckOrders re-evaluate it. If movement is exhausted, retain it until GEV_BeginTurnExecute resumes it after movement refresh. Keep ordinary GOTO completion unchanged.
- **Basis:** MoveUnitsEvent queues GEV_CheckOrders, moves the army, and calls IncrementOrderPath before the check runs. IncrementOrderPath previously deleted every head order at path end, so Auto-Explore disappeared before re-evaluation or next-turn resumption. Player::ResetAllMovement runs before Player::BeginTurnUnits; AI players already enqueue GEV_BeginTurnExecute, so the additional turn-start hook applies only to humans.
- **Correction:** The earlier resume-only decision is archived at interpretations-archive-2026-11-16.md; path-end deletion was the first broken link.
- **Decider:** AI, following the user's instruction to keep Auto-Explore as the persistent native order.
## Keep Auto-Explore independent of SLIC-number-input PR #474 — 2026-11-15

- **Decision:** Track Auto-Explore PR #477 in issue #471 as a related feature in the same MoM episode, but keep its base on `master`; do not make #474 its predecessor.
- **Basis:** #477's native order is dispatched by the executable keymap and Army Manager. Its changed files and implementation do not call SLIC or consume #474's response-button bindings. Therefore #474 is a related user-facing feature, not a code prerequisite.
- **Decider:** AI, following the actual PR diffs and the stacked-mr rule to name dependencies from the feature at each request's base.
- **Acceptance boundary:** The PR descriptions record the build evidence and leave in-game route/road/threat/stop acceptance open.

## Preserve a user's explicit lowercase-i keymap binding — 2026-11-15

- **Decision:** Add Auto-Explore to an older saved keymap on lowercase `i` only when `i` is unassigned; if the player already bound `i`, preserve that action and leave Auto-Explore unbound until remapped through `K`.
- **Basis:** The existing keymap maps one action per case-sensitive key. Assigning both actions to lowercase `i` cannot preserve the saved binding; moving the saved action to another key would invent a replacement the player did not choose. The installed keymap has uppercase `I` for `INVESTIGATE_CITY` and no lowercase `i` assignment.
- **Decider:** AI, following the explicit no-binding-loss requirement and existing keymap data structure.
- **Scope:** Auto-Explore keymap migration and its requirements. This does not change uppercase `I` or the default keymap binding.

## The explicit feature request authorizes the isolated SLIC and J-route changes — 2026-11-15

- **Decision:** Update the numeric input source route and only the summon picker SLIC source, its required state declarations, localization rows, and governing specs. `J` resolves the active player's sphere and opens the existing matching spellbook hub; summon selection remains pending until `1`, while `0` returns to that hub.
- **Basis:** The user's active objective explicitly requires `J` to land on the spellbook page and the summon detail/cost/confirm path. The supplied operating contract also says to use the least-blocking interpretation and log decisions. The prior no-data-edit interpretation blocked directly requested behavior; it is superseded. Existing staged MoM edits remain untouched.
- **Decider:** AI, applying the user's task-specific objective to the standing role rule.
- **Scope:** Edit the numeric J handler in the active issue471 source checkout and only the MoM summon/state/localization/spec files required by the flow. Do not edit other scenario files, staged user changes, `userprofile.txt`, or publish/push anything.

## Cost and channel time follow the existing creature-rung rule — 2026-11-15

- **Decision:** Show and commit the existing effective cost formula `((45 + 30 * creature rung) * civilization percent) / 100`; show channel time equal to creature rung.
- **Basis:** `MomSummonOrderTick` already derives both debit and countdown from `MomSummonRungOf(selected unit)`. The detail page must predict the same values the existing processor will commit.
- **Decider:** AI, preserving established game economy while making it visible before confirmation.

## Superseded: no scenario-data edits for this feature — 2026-11-15

- **Prior decision:** Avoid editing `Scenarios\\mom` because the local role contract prohibited it.
- **Superseded by:** The task-specific user objective to implement the missing summon review/confirmation flow, plus the local instruction to choose the least-blocking interpretation.
- **Evidence:** Current `MomSummonPick_life_1` commits the creature immediately; Git history has no prior detail/confirm flow to restore.

## Number zero is a valid SLIC response binding — 2026-11-15

- **Decision:** Treat a displayed single digit from `0` through `9` as an eligible SLIC keyboard binding; preserve uniqueness and ignore multi-digit labels.
- **Basis:** The user specified `0` for cancel and `1` for confirm on the detail page. The current response mapper only accepted `1` through `9`.
- **Decider:** AI, applying the user's stated response values.
- **Open evidence:** The active summon picker script currently has no detail page or `0` response. Runtime confirmation of the full page sequence remains with the operator.
