# Our Town C++ Terminal v2.1

C++20 rules engine and interpreter for **Our Town Language (OTL) 1.1**. No third-party dependency is required.

## Build and verify

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pedantic our_town.cpp -o our_town
./our_town --self-test
```

## Start a match

Interactive setup asks for N/K, team names, each player's independent HP, and each player's parameter-default setting. The final step presents the mandatory civilized-play term; refusal produces `ABSENT/DQ` before turn 1.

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

## Movement and derived intent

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

Marked syntax derives `deliberate`, but is rejected when the underlying movement is actually legal. `a/d` cannot be supplied to movement or Report.

The runtime never announces Report availability. If the next contest winner is entered first, `CALLBACK` appears automatically:

- accidental restores the original action right and cancels the submitted new winner;
- deliberate leaves the original right spent and accepts the new winner;
- both roll back, add `V+1`, and apply no Report HP penalty.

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

## Report

```text
report A on B
rep A B
@A!@B

point rock scissors
(r|s)
```

Do not append `accidental`, `deliberate`, `a`, or `d`; intent came from the accused movement syntax.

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
state | me | map | log [N] | undo
language | symbols | defaults | help | quit
```

See `LANGUAGE.md` for the normative type system, grammar, normalization, defaults, and CALLBACK flow. See `RULES.md` for game semantics.

## Explicitly inactive in Core v2.1

- Church prayer/random-effect table (`church` remains an ordinary location)
- Identity/role victory
- load/defend/fire Report protocol
