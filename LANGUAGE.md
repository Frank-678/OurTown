# Our Town Language (OTL) 1.0

## 1. Normative declaration

```otl
language OTL version 1.0;
profile core;
report point;
victory team-elimination;
church ordinary-location;
identity off;
ldf-report off;
```

OTL is the executable domain-specific language of the Our Town terminal. A surface statement is never executed directly. It is tokenized, normalized to a canonical statement, type-checked, validated against the current game state, and only then committed as one transaction.

The words **MUST**, **MUST NOT**, **SHOULD**, and **MAY** are normative.

## 2. Semantic architecture

```text
source text
  -> punctuation canonicalization
  -> token sequence
  -> syntactic desugaring
  -> contextual default insertion
  -> canonical command
  -> static entity/type resolution
  -> dynamic rule validation
  -> atomic state transition or rollback
```

Surface aliases do not define additional game actions. For example, `move B.in`, `B.in move`, `B.in`, and `>B/in` all produce the same canonical command:

```otl
move B.inside
```

## 3. Lexical model

### 3.1 Identifiers

`PLAYER` and `TEAM` are case-insensitive during input resolution but preserve their declared spelling for display. Player names MUST be unique case-insensitively and MUST NOT begin with `@` or contain `:`.

### 3.2 Numbers

`INTEGER` is a non-negative base-10 integer. `NUMBER` is a finite decimal number. Personal initial HP MUST be positive.

### 3.3 Whitespace and field separators

Whitespace separates tokens. `|` and `,` are equivalent field separators outside a compact adjudication expression:

```otl
aim gun B.inside door
aim|gun|B.inside|door
aim,gun,B.inside,door
```

In `(r|s)`, `|` separates the reporter's and accused's Point/RPS gestures.

### 3.4 Full-width punctuation

The lexer canonicalizes the following full-width characters before parsing:

| Full-width | ASCII | Role |
|---|---|---|
| `！` | `!` | execution/fire |
| `？` | `?` | compatibility proposal |
| `～` | `~` | reversal/refusal |
| `｜` | `\|` | field separator |
| `，` | `,` | field separator |
| `：` | `:` | qualifier/pair separator |
| `（ ）` | `( )` | adjudication pair |
| `＃` | `#` | item identity |
| `＋` | `+` | acquisition/pickup |
| `－` | `-` | drop/removal |
| `＞` | `>` | movement/action flow |
| `＜` | `<` | pull direction |
| `＠` | `@` | player identity |
| `．` | `.` | entity member/location part |
| `／` | `/` | subtype/path separator |

## 4. Entity and value types

### 4.1 Primitive types

```text
Bool      := false | true
HP        := NUMBER
Count     := INTEGER
PlayerId  := PLAYER
TeamId    := TEAM
ItemId    := "#" INTEGER
```

### 4.2 Enumerations

```text
Phase       := compatibility | standard
DoorState   := open | closed | locked | destroyed
WindowState := intact | destroyed
KnifeMode   := normal | flying
AmmoType    := normal | ap
ItemKind    := knife | gun | bullet | wand
Intent      := accidental | deliberate
Throw       := rock | paper | scissors
LifeState   := alive | dead | disqualified
```

### 4.3 Records

Conceptually, the engine state contains these records:

```text
Player {
  id: PlayerId,
  team: TeamId,
  hp: HP,
  initialHp: HP,
  location: Location,
  stun: Count,
  stunCap: Count,
  violations: Count,
  inventory: List<Item>,
  aim: Aim?,
  cultivationCount: Count,
  life: LifeState
}

House {
  owner: PlayerId,
  door: DoorState,
  window: WindowState
}

Item {
  id: ItemId,
  kind: ItemKind,
  knifeMode: KnifeMode?,
  ammoType: AmmoType?,
  loaded: List<AmmoType>
}

Aim {
  weapon: ItemId,
  target: Location | Structure,
  path: door | window | none
}

Match {
  players: Map<PlayerId, Player>,
  houses: Map<PlayerId, House>,
  ground: Map<Location, List<Item>>,
  phase: Phase,
  turn: Count,
  pendingActionRight: PlayerId?,
  pendingViolation: Violation?,
  reportCase: ReportCase?
}
```

Residential ownership is data, but Core rules MUST consult it only for Close-the-Door-and-Beat-the-Dog.

## 5. Location type

```ebnf
location      ::= house_inside | house_outside | house_roof
                | tower | "arena" | "church" ;
house_inside ::= PLAYER (".inside" | ".in" | ":inside" | ":in") ;
house_outside::= PLAYER (".outside" | ".out" | ":outside" | ":out") ;
house_roof   ::= PLAYER (".roof" | ".r" | ":roof" | ":r") ;
tower        ::= "tower." FLOOR | "tower:" FLOOR | "t" FLOOR ;
FLOOR        ::= "1" | "2" | "3" ;
```

`/` may replace `.` or `:` in compact location spelling. A bare player name used as a location means that player's house interior.

Canonical forms are `A:inside`, `A:outside`, `A:roof`, and `tower:1..3`.

## 6. Item-selector type

```ebnf
item_selector ::= ItemId
                | typed_selector ["[" ordinal "]"] ;
typed_selector ::= "gun" | "knife" | "knife/n" | "knife/f"
                 | "normal-knife" | "flying-knife"
                 | "bullet" | "ammo" | "ap" | "wand" ;
ordinal       ::= INTEGER ;
```

An exact ID resolves exactly one carried item. A typed selector without an ordinal resolves the first matching item in inventory order; `[2]` resolves the second match. Resolution failure is an error, never an implicit acquisition.

## 7. Statements

```ebnf
statement       ::= meta_statement | grant_statement | turn_statement
                  | action | report_statement | point_statement ;

grant_statement ::= PLAYER | "@" PLAYER | ("win" | "grant" | ">>") PLAYER
                  | ">>" PLAYER ;

turn_statement  ::= (PLAYER | "@" PLAYER | ("win" | "grant") PLAYER)
                    "->" action ;

report_statement::= "report" PLAYER "on" PLAYER [intent]
                  | "rep" PLAYER PLAYER [intent]
                  | "@" PLAYER "!@" PLAYER [":" intent] ;

point_statement ::= ("point" | "rps") throw throw
                  | "(" throw (":" | "|") throw ")" ;

intent           ::= "accidental" | "a" | "deliberate" | "d" ;
throw            ::= "rock" | "r" | "paper" | "p" | "scissors" | "s" ;
```

Report and Point statements are global immediate statements and do not consume an ordinary action right.

## 8. Canonical actions

```ebnf
action ::= move | jump | door_action | dog | wake
         | get | convert | combine | load | drop | pickup | steal
         | cultivate | knife | self | suplex | pull
         | aim | aim_structure | fire | throw_knife
         | teleport | compat | refuse ;

move          ::= "move" location ;
jump          ::= "jump31" ;
door_action   ::= ("open" | "close" | "lock") PLAYER ;
dog           ::= "dog" ;
wake          ::= "wake" ;
get           ::= "get" ("knife" | "gun" | "bullet") ;
convert       ::= "convert" item_selector ;
combine       ::= "combine" item_selector item_selector ;
load          ::= "load" item_selector item_selector ;
drop          ::= "drop" ("all" | item_selector+) ;
pickup        ::= "pickup" ;
steal         ::= "steal" PLAYER item_selector ;
cultivate     ::= "cultivate" [KnifeMode] ;
knife         ::= "knife" item_selector ;
self          ::= "self" item_selector ;
suplex        ::= "suplex" ;
pull          ::= "pull" PLAYER ;
aim           ::= "aim" item_selector location ["via" ("door" | "window")] ;
aim_structure ::= ("aimdoor" | "aimwindow") item_selector PLAYER ;
fire          ::= "fire" item_selector [AmmoType] ;
throw_knife   ::= "throw" item_selector ;
teleport      ::= "teleport" location Intent ;
compat        ::= "compat" ("small-knife" | "rush-home" | "pants" | "finish") ;
refuse        ::= "refuse" ;
```

The canonical grammar is intentionally smaller than the accepted surface language.

## 9. Operator semantics

| Operator | Category | Meaning | Examples |
|---|---|---|---|
| `?` | postfix proposal | Submit a classic compatibility step | `knife?`, `rush?` |
| `!` | execute/fire | Execute a defaultable action or fire a weapon | `knife!`, `gun!`, `!#3`, `!` |
| `~` | reversal/refusal | Convert a knife, wake, or leave compatibility | `~#3`, `~knife`, `~s`, `~compat`, `~` |
| `\|` | field separator | Separate action fields; inside `(...)`, separate throws | `aim\|gun\|B.in`, `(r\|s)` |
| `+` | acquisition | Create an ordinary item, pick up, or steal | `+knife`, `+*`, `+@B/#3` |
| `-` | drop | Drop selected or all inventory | `-#3`, `-*` |
| `>` | movement | Move to a location | `>B.in`, `->B.roof` |
| `<@` | pull | Pull the named player downward | `<@B` |
| `@` | player sigil | Mark a player reference | `@A`, `@A!@B:d` |
| `#` | item sigil | Mark an exact item ID | `#12` |
| `^` | location sigil | Optionally mark a location | `^B/roof` |
| `/` | subtype/path | Qualify item mode or location part | `knife/f`, `B/in` |
| `[]` | ordinal | Select the nth item of a type | `gun[2]` |

### 9.1 `?` disambiguation

`?` alone is shell help. A postfix `?` on `knife`, `rush`, `pants`, or `finish` is a compatibility proposal. No other action is silently converted into compatibility.

### 9.2 `!` disambiguation

- `knife!` means canonical `knife <default-normal-knife>`.
- `<item>!`, `!<item>`, or `!` means canonical `fire ...`.
- `!*` means `suplex`.
- `!!door` means `dog`.

### 9.3 `~` disambiguation

- `~knife`, `knife~`, and `~#id` mean `convert`.
- `~s` means `wake`.
- `~`, `~compat`, and `compat~` mean `refuse`.
- `~>location` is the compact spelling of the explicitly illegal strategic self-teleport; it is provisional and opens the Report window.

## 10. Word order and aliases

The following families normalize identically:

```text
move B.in | mv B.in | go B.in | move to B.in | B.in move | B.in
open B | o B | door B open | B door open | B open door
aim gun B.out | gun aim B.out
fire gun ap | gun fire ap | fire gun with ap | gun!
convert knife | knife convert | toggle knife | ~knife
pull B | B pull | drag B | <@B
```

Aliases are lexical sugar. They MUST NOT bypass phase, inventory, geometry, ownership, stun, Aim, or structure validation.

## 11. Contextual defaults

Defaults are applied after syntax normalization and before rule validation.

| Canonical family | Omitted field | Default |
|---|---|---|
| quick roster | personal HP | `--hp`, independently for that player |
| `open/close/lock` | house | actor's current inside/outside house |
| `get` | kind | `knife` |
| `convert` | knife | first carried knife |
| `combine` | bullets | first two ordinary unloaded bullets |
| `load` | gun | first carried gun with chamber capacity |
| `load` | bullet | first carried unloaded bullet |
| `drop` | items | all carried items |
| `steal PLAYER` | item | target's first carried item |
| first `cultivate` | knife mode | `normal` |
| `knife/self` | knife | first carried normal knife |
| `pull` | player | the sole eligible target; error unless unique |
| `aim LOCATION` | weapon | first gun, otherwise first flying knife |
| `aimdoor/aimwindow HOUSE` | gun | first carried gun |
| `fire` | weapon | actor's currently aimed weapon |
| gun `fire` | ammo | first loaded round |
| `throw` | knife | actor's currently aimed flying knife |
| `teleport` | intent | `deliberate` |
| `compat` | step | current expected compatibility step |
| `log` | count | `20` |

Defaults are deterministic. A default that cannot resolve, or requires uniqueness but is ambiguous, produces an error.

## 12. Phase and transaction rules

### 12.1 Compatibility phase

A two-player match begins in compatibility. Only the next expected classic step or refusal is accepted. Progress belongs to the joint sequence, so either player may contribute after winning the corresponding ordinary contest.

### 12.2 Standard phase

Ordinary canonical actions are available subject to Core rules. `compat` is not available after the match has entered Standard.

### 12.3 Atomicity

Every ordinary action is evaluated against a full pre-action snapshot:

1. parse and normalize;
2. resolve entities and defaults;
3. validate all preconditions;
4. apply effects;
5. commit and consume the action right.

Any exception before commit restores the snapshot. The action right remains available. A free metacommand never changes rule state except explicit administrative `undo`.

## 13. Rule-profile boundary

OTL/Core 1.0 intentionally has no syntax or runtime semantics for:

- Church prayer/random-effect tables;
- identity/role-specific victory;
- load/defend/fire Report adjudication.

`church` remains a valid ordinary location. Victory uses public fixed teams. Report uses Point/RPS.
