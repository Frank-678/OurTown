# Release Archive Manifest

This document binds each reconstructed release tag to the source package from which it was imported. The SHA-256 value authenticates the package **content**; it is not a digital signature. ZIP-contained compiled executables (`our_town`, `*.exe`) were deliberately excluded from Git because they are generated artifacts, while every other archived file was byte-compared with its tag tree.

| Version | Source archive | SHA-256 | Annotated tag | Latest ZIP timestamp (UTC) | Status |
| --- | --- | --- | --- | --- | --- |
| v0.1–v0.6 | — | — | — | — | Not archived locally; no source commit or tag was created. |
| v1.0 | `our_town_cpp_v1.0.zip` | `4cfecc29dea7e43aca5e75b26160c5f3c6097b0c2ebdfe7694d8d230b971aec8` | `v1.0` | 2026-08-11 08:34 | Imported and archive-compared. |
| v2.0 | `our_town_cpp_v2.0.zip` | `d83eb79867eecb78d4158d774f53baf3d26ba3afb1725ff542725d954f0e771e` | `v2.0` | 2026-08-11 09:01 | Imported and archive-compared. |
| v2.1 | `our_town_cpp_v2.1.zip` | `74274be90faea032729a98bf6901dc36e48ca821f983da9fbe9945be830c5489` | `v2.1` | 2026-08-11 10:14 | Imported and archive-compared. |
| v2.2 | `our_town_cpp_v2.2.zip` | `191fb632ff0534e37b5b0d8c8ca6eb6dfcc27621753530376eb59e00f93aaed7` | `v2.2` | 2026-08-11 11:46 | Imported and archive-compared. |
| v2.3 | `our_town_cpp_v2.3.zip` | `a6d56bb970c6b088d50f8d1807e473598eb4240908bd0b504fa7ed104bccd0ba` | `v2.3` | 2026-08-11 12:34 | Imported and archive-compared. |
| v2.4 | — | — | — | — | No standalone source archive is present; no fabricated tag was created. |
| v2.5 | `our_town_cpp_v2.5.zip` | `9fd3f7aa5535183d4f5d5d7cb8ab9325151eb8c9e401d4bc82a595c546eabaf3` | `v2.5` | 2026-08-12 08:09 | Imported and archive-compared. |
| v2.6 | `our_town_cpp_v2.6.zip` | `0aa691adf941f60e49764c4854cb7cd4b52bc41cd0c08c7f520017944756931a` | `v2.6` | 2026-08-12 08:23 | Imported and archive-compared. |
| v2.7 | `our_town_cpp_v2.7.zip` | `e46661147240e1258af9b18dd916696320c36636f3729af73dd0b8f8382fa467` | `v2.7` | 2026-08-26 20:32 | Imported and archive-compared. |

## Preserved pre-reconstruction history

The repository that existed before the linear history reconstruction is retained on `archive/prehistory-main-20260905`.

- `f79662c`: verified v2.6 baseline.
- `d52f581`: GUI-to-terminal startup fallback fix.
- `7df786e`: reconstruction worktree setup and implementation plan.

That branch is evidence of the previously created local Git repository, not part of the chronological release lineage. The reconstruction plan remains at `archive/prehistory-main-20260905:docs/superpowers/plans/2026-09-05-reconstruct-release-history.md`.

## Future release rule

Run `bash tests/test_release_metadata.sh` before every release build. Create an annotated tag only after a clean diff review and fresh tests. For every published source archive, append its SHA-256 and tag to this table. If an old release has no recoverable source, document it here; never backfill it with guessed code.
