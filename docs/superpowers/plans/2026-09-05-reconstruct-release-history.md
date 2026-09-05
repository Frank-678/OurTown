# Historical Release Reconstruction Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use task-by-task execution with a verification gate after every imported release. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Reconstruct an auditable Git history for every Our Town release that has an archived source package, while explicitly recording versions without recoverable source.

**Architecture:** Import each verified source archive into a chronological, linear history and create one annotated Git tag per archive. Preserve the pre-reconstruction repository state under a permanent backup branch. Keep release evidence outside the release tags in a post-v2.7 documentation commit so the historical source trees stay archive-derived.

**Tech Stack:** Git, POSIX shell, `unzip`, SHA-256, C++17/Make build verification.

**Spec:** User request in this conversation: create Git version management for the project history from v0.1 through v2.7 without inventing missing historical source.

## Global Constraints

- Only releases with a local `our_town_cpp_v*.zip` archive receive a source commit and annotated tag.
- Never manufacture a source commit for v0.1–v0.6 or v2.4 when no matching archive exists.
- Archive executables (`our_town`, `*.exe`) are build artifacts and are excluded from imported source commits.
- Every imported archive records its original SHA-256 and archive timestamp in `docs/RELEASE_ARCHIVE_MANIFEST.md` after v2.7.
- The original two-commit repository history remains reachable from `archive/prehistory-main-20260905`.
- The local `/.worktrees/` directory remains ignored and is never committed as project content.

---

### Task 1: Protect the current repository and create an isolated reconstruction workspace

**Files:**
- Modify: `.gitignore`
- Create: `docs/superpowers/plans/2026-09-05-reconstruct-release-history.md`

**Interfaces:**
- Consumes: current `main` at `d52f581` and untracked local executable `our_town.new`.
- Produces: backup branch `archive/prehistory-main-20260905` and isolated branch `history/rebuild-releases`.

- [ ] **Step 1: Commit the clean pre-reconstruction baseline**

```bash
git add .gitignore docs/superpowers/plans/2026-09-05-reconstruct-release-history.md
git commit -m "chore(repo): prepare historical release reconstruction"
git branch archive/prehistory-main-20260905
```

- [ ] **Step 2: Create a linked worktree and verify the local binary is not staged**

```bash
git worktree add .worktrees/rebuild-releases -b history/rebuild-releases
git -C .worktrees/rebuild-releases status --short
```

Expected: no staged or tracked `our_town.new` file.

### Task 2: Build the immutable archive inventory

**Files:**
- Create: `docs/RELEASE_ARCHIVE_MANIFEST.md` after the v2.7 tag is imported.

**Interfaces:**
- Consumes: `our_town_cpp_v1.0.zip`, `v2.0.zip`, `v2.1.zip`, `v2.2.zip`, `v2.3.zip`, `v2.5.zip`, `v2.6.zip`, and `v2.7.zip`.
- Produces: release evidence table with version, archive filename, SHA-256, source import commit, tag, and source availability status.

- [ ] **Step 1: Verify each package and enumerate its source files**

```bash
unzip -t our_town_cpp_v1.0.zip
sha256sum our_town_cpp_v*.zip
unzip -Z1 our_town_cpp_v2.7.zip
```

- [ ] **Step 2: Record unavailable releases without source reconstruction**

The manifest must list `v0.1–v0.6` and `v2.4` as `not archived; no Git source commit created`.

### Task 3: Import each archived release in chronological order

**Files:**
- Create/Modify: files extracted from each release archive, excluding executable artifacts.

**Interfaces:**
- Consumes: archive source tree for one release.
- Produces: one commit titled `release: import archived vX.Y source` followed by tag `vX.Y`.

- [ ] **Step 1: Start an orphan history branch from an empty index**

```bash
git switch --orphan history/rebuild-releases
git rm -rf --cached .
```

- [ ] **Step 2: For each release in this exact sequence, extract only source files, review the diff, and commit using the archive timestamp**

```bash
unzip -q ../our_town_cpp_vX.Y.zip -d /tmp/our-town-vX.Y
find /tmp/our-town-vX.Y -type f ! -name our_town ! -name '*.exe' -print0 | xargs -0 -I{} cp --parents {} .
git add -A
git diff --cached --stat
GIT_AUTHOR_DATE='<archive timestamp>' GIT_COMMITTER_DATE='<archive timestamp>' git commit -m "release: import archived vX.Y source"
git tag -a vX.Y -m "Our Town vX.Y (reconstructed from archived source package)"
```

Required sequence: `v1.0`, `v2.0`, `v2.1`, `v2.2`, `v2.3`, `v2.5`, `v2.6`, `v2.7`.

- [ ] **Step 3: Verify each tag’s tracked source matches its archive after excluding generated executables**

```bash
git ls-tree -r --name-only vX.Y
git diff --no-index -- /tmp/our-town-vX.Y <tag-extraction-directory>
```

Expected: only excluded executable artifacts differ.

### Task 4: Add ongoing version-management policy and archive evidence

**Files:**
- Create: `docs/RELEASE_ARCHIVE_MANIFEST.md`
- Create: `.github/workflows/release-check.yml`
- Modify: `CONTRIBUTING.md`, `CHANGELOG.md`

**Interfaces:**
- Consumes: final reconstructed `v2.7` release tag.
- Produces: current development commit after v2.7 with tagging, changelog, and CI validation rules.

- [ ] **Step 1: Add a manifest containing every archive’s SHA-256 and the unavailable-version policy**

The table must distinguish archive evidence from Git tag names and identify the two preserved original prehistory commits by hash.

- [ ] **Step 2: Define future release procedure**

`CONTRIBUTING.md` must require a clean worktree, focused conventional commit, code review of `git diff`, a verified build/test run, `CHANGELOG.md` update, annotated `vX.Y` tag, and release-archive SHA-256.

- [ ] **Step 3: Add CI that validates version/tag consistency without changing gameplay code**

```yaml
name: Release metadata
on: [push, pull_request]
jobs:
  metadata:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
        with:
          fetch-depth: 0
      - run: git describe --tags --always
      - run: cmake -S . -B build && cmake --build build --parallel && ctest --test-dir build --output-on-failure
```

- [ ] **Step 4: Review staged changes and commit the policy**

```bash
git diff --cached --check
git diff --cached
git commit -m "chore(release): document reconstructed archive history"
```

### Task 5: Verify and install the reconstructed primary history

**Files:**
- Verify: all tagged source trees and release-management documentation.

**Interfaces:**
- Consumes: `history/rebuild-releases`, annotated tags, backup branch.
- Produces: `main` pointing at the post-v2.7 version-management commit.

- [ ] **Step 1: Run fresh source checks**

```bash
make clean && make test
git fsck --full --no-reflogs
git tag --list 'v*' --sort=version:refname
git log --graph --decorate --oneline --all
```

- [ ] **Step 2: Verify tag order and archive-evidence coverage**

Expected tags: `v1.0`, `v2.0`, `v2.1`, `v2.2`, `v2.3`, `v2.5`, `v2.6`, `v2.7`; no fabricated `v0.x` or `v2.4` tag.

- [ ] **Step 3: Move `main` only after the preceding verification passes**

```bash
git branch -f main history/rebuild-releases
git switch main
```

## Self-Review

- Source fidelity: the plan imports only local archives and preserves their SHA-256 evidence.
- Missing-version integrity: the plan creates no commit or tag where no source package exists.
- Rollback: the old repository remains reachable on an immutable named backup branch.
- Verification: every tagged release is compared to its archive and the final project is freshly built and tested.
