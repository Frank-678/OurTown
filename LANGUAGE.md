# Our Town Language — OTL 1.1

OTL is the executable command language of the C++ Core profile. Many surface forms normalize to one small canonical language. Normalization never bypasses rule validation.

```text
language OTL version 1.1;
profile core;
report point;
victory team-elimination;
church ordinary-location;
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

An action either commits completely or restores the full pre-action snapshot. Parse/rule failure never consumes the current action right.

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
Location       := house-part | tower-floor | arena | church
HousePart      := PLAYER.in | PLAYER.out | PLAYER.roof
TowerFloor     := tower.1 | tower.2 | tower.3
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
  beforeLocation, afterLocation
  originalTurn
}

ReportCase {
  reporter, accused
  intent                 // copied from PendingViolation
  point rounds/results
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

A player who does not enter `AGREE`/`yes` is created as `ABSENT/DQ` before turn 1.

Quick roster syntax:

```ebnf
player_spec ::= NAME ":" TEAM [":" HP [":" ("auto" | "explicit")]] ;
roster      ::= player_spec ("," player_spec)+ ;
```

`auto` enables player-scoped parameter defaults; `explicit` disables them. `--agree-all` is the non-interactive declaration that every listed player accepted the term.

## 6. Statements

```ebnf
statement        ::= meta | winner | winner_action | action
                   | report_statement | point_statement ;

winner           ::= PLAYER | "@" PLAYER | "win" PLAYER
                   | "grant" PLAYER | ">>" PLAYER ;

winner_action    ::= winner "->" action ;

report_statement ::= "report" PLAYER "on" PLAYER
                   | "rep" PLAYER PLAYER
                   | "@" PLAYER "!@" PLAYER ;

point_statement  ::= ("point" | "rps") Throw Throw
                   | "(" Throw (":" | "|") Throw ")" ;
```

Report is global and consumes no ordinary action right. `report ... accidental`, `report ... deliberate`, `@A!@B:a`, and `@A!@B:d` are rejected because the movement syntax already fixed intent.

## 7. Canonical actions

```ebnf
action ::= move | marked_move | jump | door_action | dog | wake
         | get | convert | combine | load | drop | pickup | steal
         | cultivate | knife | self | suplex | pull
         | aim | fire | throw_knife | compat | refuse ;

move          ::= "move" Location ;
marked_move   ::= "marked-move" Location ;
jump          ::= "jump31" ;
door_action   ::= ("open" | "close" | "lock") PLAYER ;
dog           ::= "dog" ;
wake          ::= "wake" ;
get           ::= "get" ("knife" | "gun" | "bullet") ;
convert       ::= "convert" ItemSelector ;
combine       ::= "combine" ItemSelector ItemSelector ;
load          ::= "load" ItemSelector ItemSelector ;
drop          ::= "drop" ("all" | ItemSelector+) ;
pickup        ::= "pickup" ;
steal         ::= "steal" PLAYER ItemSelector ;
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

## 8. Movement source and intent derivation

Ordinary surface family:

```text
move B.in | mv B.in | go B.in | B.in move | B.in | >B.in | ->B.in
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

A marked no-op is rejected. No `a/d` option exists.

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

When defaults are off, omission is a rule error; explicit selectors and all alternative surface syntax remain available. Shell convenience such as `log` showing 20 records is not an actor action and remains global.

## 12. Report and CALLBACK control flow

A PendingViolation remains internally eligible for Report until the next contest winner is entered. No runtime reminder is emitted.

If a factual Report succeeds:

- accidental: rollback, `-1 HP`, `V+1`, restore the original action right if the accused remains eligible;
- deliberate: rollback, `-2.5 HP`, `V+1`, original action right remains spent.

If the next contest winner is entered without Report, the terminal emits `CALLBACK`:

- both intents: rollback, `V+1`, no Report-style HP penalty;
- accidental: cancel the newly submitted winner and restore the original actor's action right;
- deliberate: keep the original right spent and accept the newly submitted winner;
- if accidental reaches `V=3`, the DQ actor cannot regain an action right, so the submitted winner remains effective.

## 13. Compatibility and transactions

A two-present-player match begins in Compatibility. The joint sequence is:

```text
knife? -> rush? -> pants? -> finish?
```

Either player may contribute the next expected step after winning. `~`/`refuse` clears progress, enters Standard, and retains that current action right.

Every action and rejected marked move is atomic. Free shell statements are:

```text
state | me | map | log [N] | undo | language | symbols | defaults | help | quit
```

`defaults` shows every player's immutable pre-match setting.

## 14. Profile boundary

OTL/Core 1.1 intentionally excludes Church prayer/random effects, identity victory, and the alternate load/defend/fire Report protocol. `church` remains an ordinary location; victory uses fixed-team elimination; Report uses Point/RPS.
