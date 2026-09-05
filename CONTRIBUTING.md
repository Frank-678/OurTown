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

## Version and release procedure

1. Start from a clean worktree on a dedicated branch; inspect `git status` before changing files.
2. Keep one logical change per conventional commit (`feat:`, `fix:`, `docs:`, `chore:`, and so on). Review `git diff --cached` before every commit.
3. For a release, update `include/ot/version.h`, `CMakeLists.txt`, the README title, and `CHANGELOG.md` together. Run `bash tests/test_release_metadata.sh` before building.
4. Run the modular build and tests, then create an **annotated** tag: use `vMAJOR.MINOR` for a `.0` release and `vMAJOR.MINOR.PATCH` otherwise. Do not move an existing release tag.
5. Create the source archive from that tagged commit, publish its SHA-256, and add the archive evidence to `docs/RELEASE_ARCHIVE_MANIFEST.md`.
6. Do not reconstruct a historical release without its source archive. If evidence is incomplete, document the gap instead of inventing a commit or tag.
