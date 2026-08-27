# Contributing

Keep changes small, deterministic, documented, and test-backed.

## Developer loop

```bash
make test
make our_town
./our_town --validate-scenario scenario_template.otmap
```

With CMake, configure an out-of-tree build and run CTest. Enable `OT_ENABLE_SANITIZERS=ON` for local safety checks on supported compilers.

## Change checklist

1. Put rules in the matching `game_*.cpp`; keep UI/platform logic out of Core.
2. Add a regression group for legal, illegal, rollback, third-strike, and audit effects as applicable.
3. Update OTL/Core/OTMAP/audit documentation when external behavior or schema changes.
4. Preserve exact item IDs, deterministic ordering, and full-snapshot rollback.
5. Treat compiler warnings as defects. Verify modular and compatibility-amalgamation builds.
6. New extension points need strict IDs, collision behavior, deterministic order, `check(...)` parity, and failure isolation.

Do not commit generated match logs, local build directories, binaries, or platform credentials.
