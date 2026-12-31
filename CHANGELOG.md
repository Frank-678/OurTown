# Changelog

All notable changes to this project are documented in this file. Release tags use the `vMAJOR.MINOR` form for `.0` releases and `vMAJOR.MINOR.PATCH` otherwise.

## [Unreleased]

### Added

- Added the church prayer sequence, two timed effects, an explicit decision to admit or contest a reported mistake, and an opportunity for opponents to take over teammate reports. Every confirmed violation now spends the action.

- Added a self-contained Chinese tabletop UI with an interactive map, location list, grouped actions, OTL input, practice previews and formal play. It shares the C++ referee via WebAssembly.
- Added native and browser regression tests for rollback, provisional death, reporting, consecutive acquisitions, aiming and hidden reactions.

### Changed

- Resolve eligibility before provisional effects and settle victory after correction. Preserve independent false-report penalties. Reject self-reports.
- Keep a gun aimed at its original location after firing and when loading that same gun. Accept door reactions triggered by teammates. Allow the player to choose knife mode on the third and later consecutive draws.

- Reconstructed the archived release history as annotated Git tags from v1.0 through v2.7. `docs/RELEASE_ARCHIVE_MANIFEST.md` records the evidence and explicitly identifies releases for which no source archive is available.
- Added a release-metadata check so the C++ version header, CMake project version, README, changelog heading, and pushed release tag cannot silently disagree.

## 2.7.0

- Fixed `--gui on` so an unavailable X11 frontend falls back to the terminal game instead of aborting.
- Made `--self-test` independent of the graphical frontend choice.
- Changed the Make fallback to incremental object/dependency builds, giving visible per-file progress and fast rebuilds.
- Added an explicit Windows terminal-build path and prerequisite guidance.

## 2.6.0

- Added environment-backed administrator authentication, interruptible read-only administrator review, password-gated DQ/term decisions, and optional user-authenticated local history archives.

## 2.5.0

- Added the optional administrator DQ-review policy at setup, CLI, and OTMAP level: `confirm`, `keep`, and `retry` replace automatic third-strike/term-refusal DQ only when enabled.
- Split movement topology into ordinary `move` edges and named `jump <location>` edges; action-type mismatches are errors rather than violations.
- Made Dog/Fly eligibility internal referee state, added explicit `query dog|fly|move|jump`, and added one-use `fly <location>` after an immediately preceding Dog action.
- Added an opt-in experimental Linux/X11 command-window frontend (`--gui on|off`) that delegates all rules to the same authoritative terminal engine.
- Removed Dog/Fly eligibility arming and expiry from all event-log text; availability is returned only by an explicit query.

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
