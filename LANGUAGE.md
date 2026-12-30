# Our Town Language — OTL 1.6

OTL is the executable command language of the C++ Core profile. Many surface forms normalize to one small canonical language. Normalization never bypasses rule validation.

```text
language OTL version 1.6;
profile core;
report point;
victory team-elimination;
church peace-rain;
identity off;
ldf-report off;
```

## 1. Processing model

```text
UTF-8 punctuation canonicalization
  -> lexical fields
  -> symbol/alias/object-order recognition
  -> movement-source derivation
  -> player-scoped parameter defaults
  -> canonical action
  -> atomic rule transaction
```

Syntax, unresolved identifiers, invalid parameters, and a disabled parameter omission restore the pre-input state and do not consume the action right. After a winner exists, a well-formed actor action in the violation-tolerant instruction set may instead create a provisional violation and consume that right.

## 2. Lexical layer

ASCII and full-width forms are equivalent:

```text
! ！  ? ？  ~ ～  | ｜  , ，  : ：  ( （  ) ）
# ＃  + ＋  - －  > ＞  < ＜  @ ＠  . ．  / ／
```

`|` and `,` separate fields outside parentheses. In `(r|s)`, `|` separates the reporter and accused Point gestures.

Identifiers are case-insensitive at resolution time. Exact item IDs use `#N`; players may use `@name`; locations may use `^location`.

## 3. Semantic types

```text
PlayerId       := declared player name
TeamId         := declared fixed team name
HP             := positive real number
ItemId         := positive integer
Location       := house-part | tower-part | arena | church
HousePart      := PLAYER.in | PLAYER.out | PLAYER.roof
TowerPart      := tower.1.in | tower.1.out | tower.2 | tower.3
RelativeMove   := up | down | in | out
MovementTarget := Location | RelativeMove
ItemSelector   := #N | gun[N] | knife[/n|/f] | bullet | ap | wand
AmmoType       := normal | ap
KnifeMode      := normal | flying
Trajectory     := via door | via window
MovementSource := ordinary | marked
Intent         := derived(accidental) | derived(deliberate)
Throw          := rock | paper | scissors
```

`Intent` is internal derived data. It is not a writable command argument.

## 4. Runtime records

```text
LanguageOptions {
  parameterDefaults: bool
}

Player {
  name, team
  initialHp, hp
  location
  stun, stunCap, violations
  inventory, aim, cultivationCount
  alive, disqualified, absent, termsAccepted
  language: LanguageOptions
}

Aim {
  weaponId, weaponKind
  targetLocation
  trajectory?: door | window
}

PendingViolation {
  accused
  intent                 // derived only
  operation
  beforeLocation, afterLocation
  beforeWorld            // complete state snapshot
  effectApplied
  originalTurn
}

ReportCase {
  reporter, accused
  intent                 // copied from PendingViolation
  point rounds/results
}

AuditOperation {
  operationId, sequence
  receivedAtUtc, completedAtUtc
  turnId, promptContext, actor
  rawInput, normalizedInput
  classification, outcome, detail
  actionRightConsumed
  beforeStateFingerprint, afterStateFingerprint
  relatedEventIds[]
}
```

Each player's language options belong to that player, not to the match. HP is also independent per player.

## 5. Setup language

Interactive setup collects, in order:

1. `N`, `K`, match fallback HP, and team names;
2. each player's name, team, personal HP, and `parameterDefaults` choice;
3. the mandatory pre-match term as the final setup step.

Required term:

```text
Civilized play: I will use the declared language in good faith,
keep the game civil, and accept public rule adjudication.
```

At the beginning of interactive setup, the administrator selects `dq-review on|off`. A player who does not enter `AGREE`/`yes` is created as `ABSENT/DQ` before turn 1 when review is off. When it is on, the administrator chooses `confirm` (DQ), `keep` (record and allow the non-acceptance), or `retry` (discard the response and ask again).

Quick roster syntax:

```ebnf
player_spec ::= NAME ":" TEAM [":" HP [":" ("auto" | "explicit")]] ;
roster      ::= player_spec ("," player_spec)+ ;
```

`auto` enables player-scoped parameter defaults; `explicit` disables them. `--agree-all` is the non-interactive declaration that every listed player accepted the term.

## 6. Statements

```ebnf
statement        ::= meta | check | winner | winner_action | action
                   | report_statement | report_control | point_statement ;

check            ::= "check(" action ")"
                   | "check(" PLAYER "->" action ")" ;

winner           ::= PLAYER | "@" PLAYER | "win" PLAYER
                   | "grant" PLAYER | ">>" PLAYER ;

winner_action    ::= winner "->" action ;

report_statement ::= "report" PLAYER "on" PLAYER
                   | "rep" PLAYER PLAYER
                   | "@" PLAYER "!@" PLAYER ;

report_control   ::= "claim" PLAYER | "pass" | "admit" | "contest" | "forfeit" ;

point_statement  ::= ("point" | "rps") Throw Throw
                   | "(" Throw (":" | "|") Throw ")" ;
```

Report is global and consumes no ordinary action right. Self-report is invalid. `report ... accidental`, `report ... deliberate`, `@A!@B:a`, and `@A!@B:d` are rejected because a reporter cannot assign intent.

## 7. Canonical actions

```ebnf
action ::= move | marked_move | jump | door_action | dog | fly | wake
         | get | convert | combine | load | drop | pickup | steal
         | kneel | pray | cultivate | knife | self | suplex | pull
         | aim | fire | throw_knife | compat | refuse ;

move          ::= "move" MovementTarget ;
marked_move   ::= "marked-move" MovementTarget ;
jump          ::= "jump" Location | "jump31" ;
door_action   ::= ("open" | "close" | "lock") PLAYER ;
dog           ::= "dog" ;
fly           ::= "fly" Location ;
wake          ::= "wake" ;
get           ::= "get" ("knife" [KnifeMode] | "gun" | "bullet") ;
convert       ::= "convert" ItemSelector ;
combine       ::= "combine" ItemSelector ItemSelector ;
load          ::= "load" ItemSelector ItemSelector ;
drop          ::= "drop" ("all" | ItemSelector+) ;
pickup        ::= "pickup" ;
steal         ::= "steal" PLAYER ItemSelector ;
kneel         ::= "kneel" ;
pray          ::= "pray" ["peace" | "rain"] ;
cultivate     ::= "cultivate" [KnifeMode] ;
knife         ::= "knife" ItemSelector ;
self          ::= "self" ItemSelector ;
suplex        ::= "suplex" ;
pull          ::= "pull" PLAYER ;
aim           ::= "aim" ItemSelector Location [Trajectory] ;
fire          ::= "fire" ItemSelector [AmmoType] [Trajectory] ;
throw_knife   ::= "throw" ItemSelector ;
compat        ::= "compat" ("small-knife" | "rush-home" | "pants" | "finish") ;
refuse        ::= "refuse" ;
```

Direct `aimdoor`/`aimwindow` is not a canonical action. A door or window may only be struck as an entity in a declared interior trajectory.

## 8. Violation-tolerant actions and intent derivation

The violation-tolerant set consists of general state-changing actor actions in Movement/Structures, Items, Cultivation, Combat/Control, and Aim/Fire. `jump`, `jump31`, `dog`, and `fly` are deliberately excluded bounded abilities: a wrong source/edge/window/target is an error, never a violation. Winner submission, Report, Point/RPS, shell/meta commands, Compatibility proposal/refusal, and inactive-profile commands are also excluded.

For every included action, ordinary syntax derives `accidental` only when the well-formed action violates an active rule. Prefixing the same action with `cheat` does not itself establish illegality: the engine evaluates the identical unmarked base action. Only a base action that is currently illegal may become `deliberate`. If the base action is legal, the marked transaction is rejected atomically and retains the action right.

Movement also has dedicated deliberate spellings:

Ordinary surface family:

```text
move B.in | mv B.in | go B.in | B.in move | B.in | >B.in | ->B.in
up | down | in | out | move up | >down
```

Marked surface family:

```text
cheat B.in | cheat move B.in | cheat -> B.in
teleport B.in | ~~>B.in | ~>B.in
```

Normalization attaches an immutable source:

| Source | If underlying move is legal | If underlying move is illegal |
|---|---|---|
| ordinary | commit ordinary legal movement | provisionally apply and derive `accidental` |
| marked | reject atomically; retain action right | provisionally apply and derive `deliberate` |

A marked no-op is rejected. The same legality invariant applies to all included actions, not only movement: for example, `cheat open A` is rejected when ordinary `open A` is legal. No `a/d` option exists.

### 8.1 Tower-floor-1 and relative resolution

`tower.1` is no longer one undifferentiated location:

```text
t1 | t1.in | tower.1 | tower.1.in   -> tower.1.inside
t1.out | tower.1.out                -> tower.1.outside
```

Legal tower edges are:

```text
ground <-> tower.1.outside <-> tower.1.inside <-> tower.2 <-> tower.3
                                      tower.2 -> tower.1.outside  # no-damage jump
```

The jump edge is one-way. In particular, `tower.1.outside -> tower.2` is illegal; only `tower.1.inside` may go upstairs.

Relative words are resolved after the actor is known:

| Actor location | `in` | `out` | `up` | `down` |
|---|---|---|---|---|
| `X.out` | `X.in` | — | — | — |
| `X.in` | — | `X.out` | `X.roof` | — |
| `X.roof` | — | — | — | `X.in` |
| `t1.out` | `t1.in` | — | — | — |
| `t1.in` | — | `t1.out` | `t2` | — |
| `t2` | — | — | `t3` | `t1.in` |
| `t3` | — | — | — | `t2` |

`t2 -> t1.out` is selected explicitly with `jump t1.out`; `down` means the ordinary one-floor descent to `t1.in`. All directed jump edges require `jump <location>` (`jump31`/`j31` remains the `t3 -> t1.in` shorthand). A `move` spelling for a jump edge, and a `jump` spelling for an ordinary/no edge, are action-type errors, not violations. A relative word whose table cell is `—` remains syntactically valid but violates the positional rule, so it enters the ordinary accidental/deliberate violation transaction rather than becoming an unknown command.

For non-movement actions, use `cheat <action>`, for example `cheat open B`, `cheat steal B #12`, or `cheat fire gun ap`. The command must still be syntactically complete and its identifiers/selectors must resolve. A malformed command is `ERROR`, not a violation.

An illegal action's deterministic effects are provisionally applied. Door/window state, HP, stun, inventory, Aim, cultivation progress, another player's location, and all other effects remain visible and Report-eligible. The complete pre-action world snapshot is retained for adjudication. If no deterministic effect can be computed, the violation is still recorded as a no-effect attempt; the runtime never invents a missing target or item.

The provisional action result and typed input remain public, but the terminal does not announce a Report opportunity and does not expose an internal `report-window` field.

## 9. Bullet trajectories

Interior gunfire must identify one ordered line at Aim or Fire time:

```text
aim gun B.in via door
aim gun B.in
shoot gun ap via door
shoot via window
```

The second form stores only the target; its later Fire must supply `via door` or `via window`.

Door line:

```text
shooter -> B.out player layer -> B.door entity layer -> B.in player layer
```

Window line:

```text
shooter -> B.window entity layer -> B.in player layer
```

Entity existence:

- a closed/locked door is an entity in the door layer;
- an open/destroyed door is not an entity, but the door trajectory still exists;
- an intact window is an entity;
- a destroyed window is not an entity, but the window trajectory still exists.

Normal ammunition hits the first nonempty entity layer and stops. AP hits every entity layer in order. A hit player layer deals exactly `-1 HP` to every living player at that position except the shooter. A struck structure is destroyed. Thus one normal bullet can destroy at most one structure. AP line behavior is identical whether the structure began intact or destroyed.

`aim B.out` attacks only the outside position. It never infers a continuation through the door. This is sufficient for a normal bullet whose intended nearest target is already outside.

## 10. Operators and aliases

| Form | Canonical meaning |
|---|---|
| `knife?`, `rush?`, `pants?`, `finish?` | compatibility step |
| `knife!` | knife attack using a selector/default |
| `!`, `gun!`, `#3!`, `!#3` | Fire |
| `~knife`, `~#3` | knife conversion |
| `~s` | wake |
| `~`, `~compat` | refuse compatibility |
| `+knife`, `+gun`, `+bullet` | acquire item |
| `+*` | pick up ground pile |
| `+@B/#3` | steal exact item |
| `-#3`, `-*` | drop selected/all |
| `<@B` | pull down B |
| `!*` | Raw suplex |
| `!!door` | Close-the-Door-and-Beat-the-Dog |

Word-order alternatives remain equivalent:

```text
door B open | B door open | B open door | open B
gun aim B.out | aim gun B.out
gun fire ap | fire gun ap | shoot gun ap
knife convert | convert knife | ~knife
B pull | pull B | <@B
```

## 11. Player-scoped parameter defaults

Defaults are applied only when the current actor has `parameterDefaults=on`.

| Family | Omitted field | Default |
|---|---|---|
| `open/close/lock` | house | actor's adjacent house |
| `get` | item kind | knife |
| `get knife` from the third consecutive personal draw | knife mode | normal |
| `convert` | knife | first matching knife |
| `combine` | bullets | first two ordinary bullets |
| `load` | gun/bullet | first compatible items |
| `drop` | items | all inventory |
| `steal PLAYER` | item | target's first item |
| first `cultivate` | knife mode | normal |
| `knife/self` | knife | first normal knife |
| `pull` | player | sole eligible target |
| `aim LOCATION` | weapon | first gun, otherwise first flying knife |
| `fire/shoot` | weapon | currently aimed weapon |
| gun `fire/shoot` | ammo | first loaded round |
| `throw` | knife | currently aimed flying knife |
| `compat` | step | current expected step |

When defaults are off, omission is a command error; explicit selectors and all alternative surface syntax remain available. Shell convenience such as `log` showing 20 records is not an actor action and remains global.

## 12. Report and CALLBACK control flow

A PendingViolation remains internally eligible for Report until the next contest winner is entered. No runtime reminder is emitted. Judge eligibility in the pre-action world. False reports each cost 0.5 HP independently of rollback and leave the actual case open.

If a teammate files, `claim PLAYER` or `pass` must precede adjudication. False-report liability stays with the filer. An accepted claimant plays Point if the case is real. An accidental case requires `admit` (rollback, 1 HP) or `contest` (irrevocable escalation) before any throws. A deliberate case accepts `point` or `forfeit`. A lost or forfeited defense revokes the action and costs 2.5 HP. An accused win costs the reporter 0.5 HP and uses the permitted-effect rule. None of these responses return the original action right.

If the accused already has `V=2`, the violating instant bypasses Report and Point/RPS. With `dq-review off`, restore the complete snapshot, set `V=3`, disqualify immediately, and consume the action. With `dq-review on`, suspend at `town/admin/dq>`: `confirm` performs that DQ; `keep` accepts the triggering operation as valid with V still 2; `retry` rolls it back and restores the accused's action right for a new input.

If the next contest winner is entered without Report, the terminal emits `CALLBACK`:

- both intents add a strike with no Report HP penalty. Accidental effects roll back. Deliberate effects follow the same limits as a successful defense (see RULES.md section 15).
- the violating action right remains spent, which forcibly skips the violator's corrected turn;
- the newly submitted next-contest winner receives the current action right if still eligible.

`help` is player-contextual. With an action-right holder, it reads that player's immutable `parameter-defaults` option: enabled help adds legal omission forms and their deterministic bindings; disabled help shows only explicit universal forms. Without a current holder, `help` shows explicit universal forms, the defaults-on/off player groups, and labels omission shortcuts as conditional on the submitted winner.

## 13. Compatibility and transactions

A two-present-player match begins in Compatibility. The joint sequence is:

```text
knife? -> rush? -> pants? -> finish?
```

Either player may contribute the next expected step after winning. `~`/`refuse` clears progress, enters Standard, and retains that current action right.

Every action and rejected marked operation is atomic. Free shell statements are:

```text
check(...) | query dog|fly | query move <Location> | query jump <Location>
query me|state|map|log [N] | state | me | map | log [N] | history [N] | admin review | undo | language | symbols | defaults | help | quit
```

`defaults` shows every player's immutable pre-match setting.

`check(action)` simulates against the current action-right holder. `check(A -> action)` supplies a player explicitly and is therefore valid while waiting for a winner. It returns `LEGAL`, `INVALID`, or `VIOLATION`, derived intent, severity, and rollback/preservation consequences. Severity 0 is legal/rejected-marker, 1 is no-effect or self-position-only, 2 is a general provisional world effect, and 3 is the `V=2` third-strike case (immediate DQ when review is off, administrator review when it is on). Check never changes state, V, turn, or action right and never counts as an action; the input itself remains audit-recorded.

## 14. Complete audit log

Every non-EOF input line is append-only audit data, including blank input, winner submissions, actor actions, `check`, help/meta commands, errors, Report/RPS, CALLBACK-related winner input, and the end-log choice/path. Each operation preserves exact raw and normalized text, prompt/actor context, outcome, action-right consumption, before/after state fingerprints, and related committed event IDs. Dog/Fly eligibility arming and expiry never appear as event text; only an explicit `query dog` or `query fly` reports availability.

At natural match conclusion the terminal asks to show, save, show-and-save, or decline the complete audit. Saved JSONL uses schema `our-town-audit/2.0`, RFC3339 UTC timestamps with exactly six fractional digits, strictly increasing issuance, and match-scoped fixed-width IDs for operations, events, turns, players, and teams. The default filename is `our_town_<match_id>.jsonl`; a supplied destination may be a file or directory.

`admin review` may be opened from any winner, action, or Report prompt after entering `OUR_TOWN_ADMIN_PASSWORD`. Its `state`, `log [N]`, and `audit` commands are read-only and `resume` returns to the interrupted prompt. An enabled DQ review requires the same password after each `confirm`, `keep`, or `retry` selection. If `OUR_TOWN_USER_NAME` and `OUR_TOWN_USER_PASSWORD` are configured, startup verifies them and writes the final complete JSONL to `OUR_TOWN_HISTORY_DIR/<user>/` (default `our_town_history/<user>/`). Password text is neither an audit operation nor an event.

## 15. OTMAP/1 scenario language

`--scenario FILE` loads a designed endgame; `--scenario-code TEXT` loads the same grammar inline; `--validate-scenario FILE` parses and prints the restored public state without starting play; `--print-scenario-template` emits a commented example.

```ebnf
scenario       ::= "OTMAP/1" directive* ;
directive      ::= player | door | window | inventory | ground | aim
                 | turn | phase | dq_review | action_right | compat | dog_window | fly_window ;
player         ::= "player" NAME (key "=" value)* ;
inventory      ::= "inventory" PLAYER ["="] item* ;
ground         ::= "ground" Location ["="] item* ;
aim            ::= "aim" PLAYER ("none" | selector Location ["via=" Trajectory]) ;
item           ::= "knife" ["#" ItemId] [":" KnifeMode]
                 | "gun" ["#" ItemId] ["[" AmmoType ["," AmmoType] "]"]
                 | "bullet" ["#" ItemId] [":" AmmoType]
                 | "wand" ["#" ItemId] ;
```

Supported player keys are `team`, `hp=CURRENT[/INITIAL]`, `loc`, `s`, `m`, `v`, `defaults`, `cult`, `status`, and `last`. Status is `alive`, `dead`, `dq`, or `absent`. World directives accept all public door/window states, turn/phase, `dq-review on|off`, exact current action right, compatibility step/last contributor, and live dog/fly windows.

Scenario locations use absolute coordinates. `t1`/`tower.1` load `tower.1.inside`; use `t1.out`/`tower.1.out` for the distinct exterior node. Relative movement words are live actions and are not valid saved coordinates.

Omitted player state defaults to team=self, HP `4/4`, own interior, S/V/cultivation 0, M=3, defaults on, alive, empty inventory, and no Aim. Omitted world state defaults to turn 1 Standard, closed doors, intact windows, empty ground (no implicit wand), and no current action right/progress/window. Item IDs may be fixed with `#N`; omitted IDs are allocated without colliding with any reserved explicit ID. Gun chamber lists preserve round order and hold at most two rounds.

Because Aim selects an inventory weapon, each player's `inventory` directive must precede that player's non-`none` `aim` directive. Scenario validation rejects an unresolved weapon rather than inventing one.

## 16. Extension surface

An `IActionExtension` may claim one or more non-reserved canonical verbs. All built-in verbs, aliases, meta/report/RPS words, and intent markers are reserved. Commands are normalized first and then routed through the immutable match registry.

Every live action follows the same extension-aware pipeline: ordered read-only pre-action gates, atomic built-in or custom execution, rule/violation classification, snapshot resolution, then failure-isolated read-only observers. `check(...)` runs a copied game through that identical pipeline. Pre-action gates, owned execution, and illegal-effect calculation receive the unmarked base command so an extension cannot make `cheat` self-justifying; observers may inspect the final classified command. An extension command is eligible for `cheat` and accidental violation handling only when it explicitly opts into violation tolerance; its illegal effect must be deterministic and state-model based.

The v1 interface is a statically registered C++ API. Content definitions, scenario directives, localization, bots, UI panels, replay analysis, server policy, achievements, and platform services are intended as separate registries/adapters. A dynamic-library ABI is deliberately deferred until version negotiation, trust, permissions, and process isolation have a concrete design.

## 17. Profile boundary

The church supports two named effects. No random prayer table, identity victory or alternate load/defend/fire Report protocol is active.
