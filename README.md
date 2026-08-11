# Our Town — C++ Terminal Edition v1.0

A single-file C++20 terminal implementation of **Our Town**.

The design goal is to keep the rule engine strict while making the terminal permissive: the same action can usually be written in full English, an abbreviation, or a compact symbolic form.

## Build

No third-party libraries are required.

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pedantic our_town.cpp -o our_town
```

Or:

```bash
make
```

Run the built-in rule tests:

```bash
./our_town --self-test
```

## Start a game

Interactive setup:

```bash
./our_town
```

Quick setup:

```bash
./our_town --players 'A:red,B:red,C:blue,D:blue,E:green,F:green' --hp 4
```

The runtime supports arbitrary **N players / K teams**. Standard victory is team elimination: when only one team still has living, non-disqualified players, that team wins.

A two-player game begins in the recovered classic 1v1 compatibility phase. A winner may enter `refuse` to switch to Standard play without spending that won action right.

## Action-right input

The physical table decides the winner of each ordinary Rock-Paper-Scissors contest. The terminal records the result.

These are equivalent:

```text
A
win A
grant A
>> A
@A
```

You can also combine the winner and action:

```text
win A -> open A
A -> move B.in
```

A legal ordinary action consumes the action right. A rejected action is transactionally rolled back and does not consume it.

## Command style

### Movement

Equivalent examples:

```text
move B.in
mv B.in
go B.in
-> B.in
>B/in
```

Locations accept multiple forms:

```text
A.in       A:inside      ^A/in
A.out      A:outside     ^A/out
A.roof     A:roof        ^A/roof
tower.1    tower:1       t1
arena
church
```

Canonical vertical routes:

- `X.in <-> X.roof`: bidirectional ladder; one action each way.
- `X.roof -> X.out`: one-way downward jump; one action, no HP loss.
- `tower.3 -> X.roof`: one-way downward jump; one action.
- Every player may use these routes at every house; house ownership imposes no ordinary movement restriction.
- Close-the-Door-and-Beat-the-Dog is the sole ownership-sensitive mechanic: its initiator must own the house and be the inside party. All other house interactions use the same rules for owners and non-owners.

### Doors

```text
open B
 o B
 door B open

close B
 c B
 door B close

lock B
 l B
 door B lock
```

Special jump:

```text
jump31
j31
jump
```

Close-the-Door-and-Beat-the-Dog reaction:

```text
dog
ctdbd
!!door
```

### Acquire / inventory

```text
get knife       +knife       +#knife
get gun         +gun         +#gun
get bullet      +bullet      +#bullet

convert #12     toggle #12   ~#12
combine #7 #8   ap #7 #8
load #3 #9      ld #3 #9

drop #3 #8
-#3 -#8

drop all
-#*

pickup
pick
+&*

steal B #12
take B #12
+@B/#12
```

Item selectors may use exact IDs or typed selectors:

```text
#12
gun
gun[2]
knife
knife/n
knife/f
bullet
ap
wand
```

### Combat / control

```text
knife #12       stab #12
self #12        selfhit #12
suplex          sx          !*
pull B          drag B      \@B
wake            w           ~s
```

### Aim / fire

```text
aim #3 B.in
aim #3 B.in door
aim #3 B.in via door
aim #3 B.in window
aim #3 B.in via window

aimdoor #3 B
ad #3 B

aimwindow #3 B
aw #3 B

fire #3 normal
fire #3 ap
shoot #3 ap
!#3 ap

fire #8
throw #8
!#8
```

`fire` with a gun may omit the ammunition type; the first loaded round is used. Explicit ammunition selection remains available when a gun contains mixed normal/AP ammunition.

### Cultivation

First cultivation must choose the created knife's initial state:

```text
cultivate flying
cult f
wand f
```

Later cultivation:

```text
cultivate
cult
wand
```

### Strategic violation / Report

The reconstructed executable strategic violation is arbitrary illegal **self-position teleport**:

```text
cheat move tower.3 deliberate
teleport tower.3 d
~> tower.3 d
```

It is applied provisionally and opens the immediate Report window.

Equivalent Report forms:

```text
report A on B deliberate
rep A B d
@A!@B:d
```

Point-kill rounds use the reporter's throw first and the accused's throw second:

```text
point rock scissors
rps r s
(r:s)
```

Report does not require or consume an ordinary action right. If nobody Reports before the next ordinary contest begins, the engine performs the recovered D-class/ex-officio correction automatically.

### 1v1 compatibility

The recovered sequence is:

```text
cs knife
cs rush
cs pants
cs finish
```

Full forms are also accepted:

```text
compat small-knife
compat rush-home
compat pants
compat finish
```

Refuse compatibility:

```text
refuse
compat off
```

Refusal clears classic progress, enters Standard play, and retains the same won action right.

## Free terminal commands

```text
state       status       :state
me          items
map         locations
log 20      :log 20
undo        :undo
help        ?
quit        exit
```

All game information is public: positions, HP, S/M/V, inventories, loaded rounds, ground items, Aim states, and door/window states.

## Implemented rule groups

The C++ engine includes the recovered executable rules for:

- N-player / K-team public-state play.
- Ground movement, houses, roofs, tower floors, tower-to-roof movement, roof descent, and tower 3 -> tower 1 HP-cost jump.
- Destination-door interception: a reachable ground attempt to enter through a closed/locked destination door stops at that house's outside position.
- Door open/close/lock/unlock behavior and permanent destruction.
- Window destruction and the rule that windows never become human passages.
- Gun / flying-knife remote geometry and indoor remote prohibition.
- Instantaneous door-route and window-route N-point penetration semantics.
- Persistent Aim and the Aim -> Load -> Fire compatible chain.
- Normal/flying knife conversion, consecutive-own-action forced flying knife, thrown-knife landing, and explicit self-attack.
- Two-round gun chamber, mixed ammunition, no unloading, AP synthesis, direct structure destruction, and AP penetration destruction.
- Public inventory, steal-one, drop-many, natural-death drop-all, and ground pickup-all.
- Raw-only suplex, pull-down, S/M stun mechanics, wake-only action rights while stunned, and M=0 future-stun immunity.
- Wand and cultivation persistence, first-cultivation knife choice, and third-cultivation +1 HP.
- Close-the-Door-and-Beat-the-Dog reaction and its one-contest expiration window.
- Natural death and no ordinary respawn.
- Immediate Report, false-Report -0.5 HP, D-class ex-officio correction, point-kill adjudication, accidental vs deliberate penalties, C-class special preservation, shared V count, and third-violation disqualification.
- Classic 1v1 compatibility sequence and same-action-right refusal.

## Historical rules that are still unrecovered

The program does **not fabricate** mechanics whose historical definition is still missing. The following are recognized as known historical material but remain non-executable until their exact rules are recovered:

- Church prayer/random-effect table.
- Conditional victory conditions for Lord/Traitor/Rebel/Loyalist-inspired identity mode.
- Exact special victory conditions for every historical alliance/Boss variant beyond ordinary team elimination.
- Alternate pre-selected Report protocol using the `load / defend / fire` hand game.
- The 1v1 edge case where control changes but both players still attempt to cooperate with the classic sequence.
- Inventory disposition after disciplinary disqualification; inventory is therefore preserved instead of being treated as a natural-death drop.

The `pray` command intentionally returns an explanatory rule error rather than inventing a Church effect.

## Self-tests

`--self-test` currently checks 17 rule groups, including:

- house-to-house sprint,
- closed-door interception,
- bidirectional house ladders and ownership-independent one-way roof jumps,
- tower 3 vs roof flying-knife height,
- mixed gun chamber and AP breach,
- Aim persistence/cancellation,
- forced flying second knife,
- Raw/stun mechanics,
- Close-the-Door-and-Beat-the-Dog,
- Report rollback,
- C-class preservation,
- D-class correction,
- third-violation disqualification,
- false Report,
- cultivation,
- compatibility refusal,
- compatibility finish.
