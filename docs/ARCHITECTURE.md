# Architecture

Our Town is platform-neutral by design. The terminal is one frontend, not the game engine.

## Dependency direction

```text
Game rules / model / audit / OTMAP / extensions   (OurTown::Core)
                         ↑
Parser and terminal frontend                      (OurTown::Cli)
                         ↑
CLI executable, tests, future GUI/platform adapters
```

Core never imports Terminal and performs no interactive input. A future desktop, web, mobile, dedicated-server, replay viewer, or platform adapter must link `OurTown::Core` and keep presentation/platform APIs outside it.

## Modules

- `model.h`: public data types and versioned semantic records.
- `game_*.cpp`: one rule family per translation unit—movement, items, combat, fire, Report, compatibility, state.
- `audit.*`: strict match/event identities and timestamps.
- `scenario.*`: versioned `OTMAP/1` restoration independent of CLI.
- `resolver.*`: platform-neutral player/house/location token resolution.
- `extension.*`: deterministic extension registry and action/rule hooks.
- `terminal_*.cpp`: CLI normalization, help, checking, execution, reporting, audit UI, and run loop.
- `tests/`: executable regression specification.

## Stability boundaries

- OTL, OTMAP, and audit JSONL are explicitly versioned external formats.
- `include/ot/` is the public source API. Breaking changes require a major version bump and migration notes.
- Match state is deterministic from the initial scenario and accepted operation sequence. Wall-clock timestamps and generated match IDs are audit metadata, never rule inputs.
- An action transaction owns a full rollback snapshot. UI code and extensions must not implement independent rollback rules.

## Scale path

The next frontend should consume structured command results rather than scrape terminal text. Networking should exchange validated operations and state hashes, with one authoritative simulation. Platform SDKs, achievements, cloud saves, workshop/mod distribution, telemetry, and commerce belong in adapters; none may alter Core semantics directly.
