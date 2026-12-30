# Our Town C++ Terminal v2.7

C++17 rules engine and interpreter for **Our Town Language (OTL) 1.6**. The rules engine and terminal build without third-party libraries; the optional experimental Linux/X11 graphical frontend uses the system X11 development package.

## 直接玩离线版

在 GitHub 的 **Actions → Offline board** 里打开一次成功的构建，下载 **OurTown**，解压后用浏览器打开 `OurTown.html`。所有人共用一台设备，断网也能玩。原来的终端和 X11 入口保留。

1. 先试练习局。小麦和阿蓝各有 2 血，大橘有 5 血。大家在桌上猜拳，点赢家的名字。
2. 选小麦，点「开门」并确认。下次小麦赢，直接点地图上的竞技场，选「移动」。地图也可以换成地点列表。
3. 想尝试其他走法，按 `/` 搜索动作。可以按类别选物品和目标，也能直接输入单条 OTL 动作。玩家按界面字母 A 到 L 指代。
4. 从「新对局」设置 2 至 12 人、队伍、初始血量和指令补全。两人开局可以接龙。五人以上改用地点列表。
5. 正式局没有行动预览和自由撤回。怀疑上一步违规，自己在录入下一把赢家前点「举报」。裁决时双方同时出拳，再记录结果。

[中文规则和裁决示例](docs/PLAY_ZH.md) · [完整核心规则](RULES.md) · [OTL 语法](LANGUAGE.md)

进度保存在当前浏览器，能否从本地文件恢复取决于浏览器的存储设置。新对局会替换旧进度。该版本用于线下共屏，由参与者如实录入胜者和出拳。账号、完整审计、管理员复核、扩展和自定义残局请用终端。

### Build the single-file tabletop

With Emscripten, Node.js and Python 3 on PATH, run from the repository root.

```bash
bash scripts/build_browser.sh
# Output: build/OurTown.html
# Optional with Python Playwright and its Chromium installed
python3 tests/browser_smoke.py
```

The build compiles the same C++ engine and OTL parser, runs the WebAssembly transaction tests, then embeds the engine, scripts and vector tiles in a single HTML file. Open the packaged file. The source template in `web/index.html` requires packaging. The native `make board` target reads the same line protocol on stdin for debugging.

## Build and verify

Prerequisites: a C++17 compiler. CMake 3.16+ is the portable build path; GNU Make is a POSIX fallback. The legacy desktop window is Linux/X11 only. Every platform can run the terminal game.

```bash
cmake -S . -B build -DOT_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Minimal fallback without CMake:

```bash
make test
make our_town
```

The Make build now compiles individual files under `build/make/`; a second build only recompiles files whose source or headers changed.

### Windows (terminal game)

Install **Visual Studio 2022 Build Tools** with the *Desktop development with C++* workload and CMake, then run from a Developer PowerShell:

```powershell
cmake -S . -B build -A x64 -DOT_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\our_town.exe --gui off
```

If `cmake` is not recognized, install CMake first (for example, `winget install Kitware.CMake`) and open a new terminal.

## Optional X11 command window

The graphical frontend is deliberately only a command-window UI: it draws the authoritative engine's output in a window and accepts the same OTL commands. It does not duplicate rules or infer capability status.

```bash
./our_town                 # asks whether to enable it for an interactive match
./our_town --gui on        # enable explicitly
./our_town --gui off       # force terminal mode
```

On Arch Linux, install `libx11` before compiling to include it. When X11 headers or a usable display are unavailable, `--gui on` now prints a warning and automatically continues in terminal mode; it no longer exits the game.

## Administrator review and user history

Administrator actions use an environment-provided password. It is never accepted as a CLI argument and is never written to the game audit.

```bash
export OUR_TOWN_ADMIN_PASSWORD='choose-a-secret'
```

- Type `admin review` at any winner, action, or Report prompt, then enter the password. The review console provides `state`, `log [N]`, `audit`, `query ...`, and `resume`.
- When a third-strike or term-refusal DQ review is enabled, each `confirm`, `keep`, or `retry` decision asks for this password after the decision word. The DQ prompt itself also accepts `state`, `log [N]`, and `audit` before a decision.
- Do not enable administrator review without configuring this variable; processing a protected decision then remains pending instead of being bypassed.

An optional single local player session uses the same environment-only setup. It authenticates at match start and saves the complete JSONL audit automatically when the terminal session ends.

```bash
export OUR_TOWN_USER_NAME='alice'
export OUR_TOWN_USER_PASSWORD='alice-secret'
export OUR_TOWN_HISTORY_DIR="$PWD/our_town_history"   # optional; this is the default
./our_town --gui off
```

Use `history [N]` after authentication to list that user's saved records. Credentials are not stored in the project or history files; the JSONL history itself is not encrypted, so protect the chosen history directory with normal OS permissions.

The canonical build compiles `OurTown::Core` (platform-neutral rules/scenario/audit/extensions), `OurTown::Cli` (terminal frontend), the executable, and a separate test target. The tiny `our_town.cpp` remains only as a compatibility amalgamation for one-command builds.

Installed consumers can use stable exported targets:

```cmake
find_package(OurTown 2.6 REQUIRED)
target_link_libraries(my_frontend PRIVATE OurTown::Core) # or OurTown::Cli
```

## Project structure and extension API

Rules are split by feature under `src/game_*.cpp`; terminal responsibilities are split under `src/terminal_*.cpp`; public API headers live under `include/ot/`. Core has no dependency on terminal input/output, so future GUI, server, replay, or platform frontends can share the same simulation.

`IActionExtension` supports strict versioned metadata/dependencies, deterministic priority, collision-checked custom verbs, pre-action rule gates, post-action observers, violation-tolerant commands, custom provisional effects, and `check(...)` parity. See `docs/ARCHITECTURE.md`, `docs/EXTENSIONS.md`, and `CONTRIBUTING.md`.

`examples/bless_extension.cpp` is a complete first-party integration that constructs its own registry and terminal without modifying Core. Build it with `-DOT_BUILD_EXAMPLES=ON`.

## Start a match

Interactive setup first asks whether administrator DQ review is enabled, then collects N/K, team names, each player's independent HP, and each player's parameter-default setting. The final step presents the mandatory civilized-play term. A refusal produces `ABSENT/DQ` before turn 1 when review is off; when it is on, the administrator chooses `confirm`, `keep`, or `retry`.

```bash
./our_town
```

Quick roster:

```bash
./our_town \
  --players 'A:red:5:auto,B:blue:6:explicit,C:blue:3.5:auto' \
  --agree-all
```

- `auto`: omitted action fields receive deterministic defaults for this player.
- `explicit`: every normally defaultable action field must be written by this player.
- If personal HP is omitted, `--hp` supplies it independently.
- Without `--agree-all`, quick setup still presents the final term to every player.

## Violations and derived intent

After a winner exists, any syntactically valid but illegal state-changing action in Movement/Structures, Items, Cultivation, Combat/Control, or Aim/Fire becomes an `accidental` provisional violation instead of an error. Prefix an included action with `cheat` to derive `deliberate`, for example `cheat open B`.

Malformed input, unresolved parameters, and disabled-default omissions remain errors. A marked action that would be legal is rejected with the action right retained.

Movement also has compact intent-aware forms.

Ordinary syntax:

```text
move B.in
mv B.in
B.in
>B.in
->B.in
```

An illegal transition written ordinarily is provisionally applied as `accidental`.

Marked syntax:

```text
cheat B.in
cheat move B.in
teleport B.in
~~>B.in
~>B.in
```

Marked syntax derives `deliberate`, but only after the engine proves that the identical unmarked action is currently illegal. If the base action is legal, the marked transaction is fully rolled back and the action right is retained. This invariant also applies to non-movement forms such as `cheat open A` and `cheat get knife`. `a/d` cannot be supplied to movement or Report.

## Tower floor 1 and relative movement

Tower floor 1 has two distinct positions:

```text
t1.in  | tower.1.in   # interior; t1 and tower.1 default here
t1.out | tower.1.out  # exterior ground position
```

- Ground movement reaches `t1.out`; entering is `t1.out -> t1.in`.
- Only `t1.in` connects upward to `t2`.
- `t2 -> t1.out` is a one-way no-damage jump, written `jump t1.out` rather than `move t1.out`.
- `t2 -> t1.in` is the ordinary one-floor descent.

Actor-relative movement is available through `up`, `down`, `in`, and `out`. For example, `up` maps `X.in -> X.roof`, `t1.in -> t2`, and `t2 -> t3`; `down` reverses those vertical links. `in/out` cross a house entrance or the `t1.out <-> t1.in` boundary. `jump <location>` exclusively owns the directed jump edges (`t2 -> t1.out`, roof -> own outside, `t3 -> roof`, `t3 -> t1.in`); using `move` on such an edge is an error, not a violation.

The runtime never announces Report availability. If the next contest winner is entered first, `CALLBACK` appears automatically:

- both intents add a strike without a Report HP penalty. Accidental actions roll back and deliberate actions may retain permitted effects.
- the violating action right remains spent, forcing that corrected turn to be skipped;
- the submitted next-contest winner receives the current action right if eligible.

Illegal effects are provisional, including doors/windows, HP, stun, inventory, Aim, progress, and other players' positions. An accused win allows non-harmful effects under [the same rule](RULES.md) as an unreported deliberate action. Setup (or `--admin-dq-review on|off`) selects the `V=2` third-strike policy: off applies immediate rollback / `V=3` / DQ; on pauses for administrator `confirm`, `keep`, or `retry`.

Dog and Fly are hidden-window abilities: the terminal never announces Dog or Fly availability. After a legal Dog, the same player may use `fly <absolute-location>` as their immediately next ordinary action if they win that next contest. `query dog` and `query fly` reveal only the current actor's capability on demand.

## Ordered gunfire

Aim and Fire remain separate actions:

```text
aim gun B.in via door
shoot gun ap

aim gun B.in
shoot gun ap via window
```

Concise defaulted Fire is available only to a player with defaults enabled:

```text
shoot via door
shoot via window
```

Ordered lines:

```text
shooter -> B.out people -> B.door -> B.in people
shooter -> B.window -> B.in people
```

- Normal ammunition hits the nearest nonempty layer and stops.
- AP hits every layer.
- Every player in a hit player layer loses 1 HP except the shooter.
- A hit structure is destroyed.
- Destroyed/open structures disappear as entity layers, but the declared trajectory remains valid.
- Direct `aimdoor`/`aimwindow` shooting is rejected.
- `aim B.out` targets only outside and never infers a continuation into the house.

## Church

Play `kneel` at church, then `pray`, `pray`, and either `pray peace` or `pray rain`. Each is a separate action. The final choice is part of the third prayer. A direct out-of-sequence declaration such as `cheat pray rain` enters the normal provisional transaction. See [the tabletop guide](docs/PLAY_ZH.md) for durations and examples.

## Report

```text
report A on B
rep A B
@A!@B

claim C | pass
admit | contest
point rock scissors | (r|s) | forfeit
```

A teammate Report allows an opponent to claim the case. Otherwise pass. An accused player may admit an accidental violation or contest it at deliberate stakes. A deliberate case proceeds to Point or forfeit. No response restores the spent action right.

## Player-scoped defaults

For an `auto` player:

```text
get                 # knife
open                # adjacent house
load                # first compatible gun + bullet
knife               # first normal knife
aim B.out           # first gun, otherwise flying knife
shoot via door      # aimed weapon + first loaded gun round
drop                # all inventory
```

For an `explicit` player, those omissions fail atomically while complete forms still work:

```text
get knife
open B
load gun bullet
knife knife/n
aim gun B.out
shoot gun ap via door
drop all
```

Use `defaults` to view every player's immutable match setting.

`help` is specialized to the current action-right holder. An `auto` player's help includes the omission forms and their selected defaults; an `explicit` player's help omits those shortcuts and shows only fully parameterized forms. With no current holder, help shows the universal explicit forms.

## Read-only `check(...)`

```text
check(open B)             # current action-right holder
check(A -> open B)        # explicit actor, including before winner submission
```

The result includes legal/invalid/violation status, derived intent, severity 0–3, and rollback/preservation consequences. Check is audit-recorded but never changes state, V, turn, or action right.

## OTMAP/1 scenario/endgame mode

Generate a commented map template, validate it, or open it directly:

```bash
./our_town --print-scenario-template > my_endgame.otmap
./our_town --validate-scenario my_endgame.otmap
./our_town --scenario my_endgame.otmap
./our_town --scenario-code 'OTMAP/1\nplayer A\nplayer B'
```

Example:

```text
OTMAP/1
player A team=red hp=3/5 loc=tower.3 s=1 v=1 defaults=on cult=2
player B team=blue
inventory A = gun#10[normal,ap] knife#11:flying
ground arena = bullet#20:ap
aim A #10 B.in via=door
door B destroyed
turn 9
action-right A
```

Missing player state defaults to HP 4/4, own interior, S/V=0, M=3, defaults on, alive, and no items/Aim. Missing world state defaults to turn 1 Standard, closed doors, intact windows, empty ground (no implicit wand), and no current action right. See `scenario_template.otmap` for the supported directives.

## Complete audit log

Every input line is recorded, including help/check/meta input, errors, winner submissions, actions, Report/RPS, and end-log choices. Each operation stores exact raw and normalized input, strict IDs/timestamps, prompt and actor, outcome, action-right consumption, before/after state fingerprints, and related event IDs. Hidden Dog/Fly eligibility transitions are not rendered as audit events; query them explicitly when needed.

At match conclusion choose show, save, both, or neither. Saved JSONL uses schema `our-town-audit/2.0`; the default name is `our_town_<match_id>.jsonl`, or enter a file/directory path.

## Other compact forms

```text
knife? | rush? | pants? | finish?
+knife | +gun | +bullet | +* | +@B/#12
~knife | ~#12 | ~s | ~compat
-#3 | -*
knife! | gun! | !#12 | !*
<@B | !!door
```

ASCII and full-width punctuation are equivalent.

## Free shell statements

```text
check(...) | query dog|fly | query move <loc> | query jump <loc>
query me|state|map|log [N] | state | me | map | log [N] | history [N] | admin review | undo
language | symbols | defaults | help | quit
```

See `LANGUAGE.md` for the normative type system, grammar, normalization, defaults, and CALLBACK flow. See `RULES.md` for game semantics.

## Explicitly inactive in Core v2.6

- Random prayer effects beyond the two defined choices
- Identity/role victory
- load/defend/fire Report protocol
