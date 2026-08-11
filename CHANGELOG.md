# Changelog

## 2.3.0

- Split tower floor 1 into distinct inside/outside nodes; `t1` remains the inside default.
- Restricted upward tower access to `t1.in` and added the one-way no-damage `t2 -> t1.out` jump.
- Added actor-relative `up`, `down`, `in`, and `out` movement with violation/`check(...)` parity.
- Reinforced the marked-action invariant: `cheat`, `teleport`, `~>`, and `~~>` are rejected whenever the identical unmarked action is legal.
- Expanded the movement, extension, and marked-legality regression suite to 42 rule groups.

## 2.2.0

- Corrected CALLBACK so the violating right is skipped and the submitted winner receives the current right.
- Unified accidental and deliberate violation handling with full-world snapshots, C-class self-position preservation, and immediate `V=3` disqualification.
- Added context-sensitive help, strict command/default validation, and read-only `check(...)` adjudication.
- Added complete operation/event JSONL audit with strict timestamps, fixed IDs, fingerprints, and end-of-match export choices.
- Added validated `OTMAP/1` endgame/scenario loading with detailed partial-state defaults.
- Split Core, CLI, rules, resolver, audit, scenario, and test code into independently buildable modules.
- Added the versioned extension registry, custom verbs, rule gates, observers, deterministic ordering, dependency/collision checks, manifest integration, and check parity.

## 2.1.0 and earlier

Historical single-file snapshots remain in the source archive for comparison.
