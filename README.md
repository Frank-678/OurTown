# Our Town — C++ Terminal v2.0

This package contains a C++20 rules engine and an interactive interpreter for **Our Town Language (OTL) 1.0**. The engine is strict and transactional; the language accepts canonical English, abbreviations, object-first forms, contextual defaults, and compact symbols, then normalizes all of them to one canonical action.

## Build and test

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pedantic our_town.cpp -o our_town
./our_town --self-test
```

No third-party library is required.

## Start a match

Interactive setup asks for N players, K teams, a fallback HP, then each player's name, team, and personal HP.

```bash
./our_town
```

Quick setup supports independent HP values:

```bash
./our_town --players 'A:red:4,B:red:5,C:blue:6,D:blue:3.5'
```

If a player's HP is omitted, `--hp` supplies that player's default independently:

```bash
./our_town --players 'A:red:5,B:blue,C:green' --hp 4
```

This means A starts at 5, while B and C each start at 4. HP is never a single shared match field.

## Language declaration

At startup the interpreter declares its active language and rule profile:

```text
language OTL version 1.0;
profile core;
report point;
victory team-elimination;
church ordinary-location;
identity off;
ldf-report off;
```

The normalization pipeline is:

```text
Unicode punctuation
  -> lexical fields
  -> aliases and object order
  -> contextual defaults
  -> canonical action
  -> transactional rule execution
```

See `LANGUAGE.md` for the normative grammar, types, operators, defaults, and ambiguity rules. See `RULES.md` for game semantics.

## Action rights

Equivalent winner statements:

```text
A
@A
win A
grant A
>>A
```

Winner and action may share one line:

```text
A -> B.in
win A -> move B.in
```

A successful ordinary action consumes the right. A parse or rule error restores the complete previous state and keeps the action right.

## Compact examples

### Compatibility

```text
knife?
rush?
pants?
finish?
```

The four steps form a joint sequence. Either 1v1 player may contribute the next expected step after winning the next ordinary contest. `~`, `~compat`, or `refuse` switches to Standard play and retains that same action right.

### Movement and houses

```text
move B.in
mv to B.in
B.in move
B.in
>B/in

open B
door B open
B door open
B open door
open                 # adjacent house is inferred

B.roof               # from B.in: bidirectional ladder
B.out                 # from B.roof: one-way downward jump
```

Every player may use every house's ladder, roof, door, and window rules. Close-the-Door-and-Beat-the-Dog is the only ownership-sensitive rule.

### Items and defaults

```text
get                  # get knife
+gun
+bullet
convert              # first carried knife
~#12
combine              # first two ordinary bullets
load                 # first gun with capacity + first bullet
drop                 # all carried items
-#3|-#8
pickup
+*
steal B              # B's first carried item
+@B/#12
```

Selectors:

```text
#12  gun  gun[2]  knife  knife/n  knife/f  bullet  ap  wand
```

Typed selectors choose the oldest/lowest-ID matching carried item unless an ordinal is supplied.

### Combat, Aim, and fire

```text
knife                # first normal knife
knife!
self
suplex
!*
pull                 # only when exactly one eligible target exists
<@B
wake
~s

aim B.out            # first gun, otherwise first flying knife
aim gun B.in via door
aim|gun|B.in|window
aimdoor B            # first gun
aimwindow gun B
fire                 # currently aimed weapon; first loaded gun round
!
gun!
#12!
!#12 ap
```

### Report

```text
teleport tower.3 d
~>tower.3 d

report A on B deliberate
rep A B d
@A!@B:d

point rock scissors
rps r s
(r:s)
(r|s)
```

Report is immediate and consumes no ordinary action right. Core v2.0 uses Point/RPS only.

## Symbol policy

ASCII and full-width forms are equivalent, including:

```text
! ！   ? ？   ~ ～   | ｜   , ，   : ：   ( （   ) ）
# ＃   + ＋   - －   > ＞   < ＜   @ ＠   . ．   / ／
```

Examples such as `knife？`, `＞B．roof`, and `＋knife` therefore work directly.

## Free shell statements

```text
state | status | :state
me | items
map | locations
log [N] | :log [N]
language | grammar | symbols | defaults | rules
undo | :undo
help | ?
quit | exit
```

## Core-profile boundary

These are intentionally not part of this version:

- Church prayer/random-effect table; `church` remains a normal map location.
- Identity/role-specific victory rules; fixed teams use team elimination.
- The alternate `load/defend/fire` Report protocol.

They are excluded by definition rather than listed as broken runtime features.
