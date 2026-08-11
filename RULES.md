# Our Town — Core Rules v2.1

This is the executable Core profile. Church prayer, identity victory, and load/defend/fire Report are explicitly outside this version.

## 1. Players, agreement, and language options

- Starting HP is configured independently for every player.
- Current HP and initial HP are distinct. Current HP may later exceed initial HP.
- Each player independently chooses whether omitted action parameters receive deterministic defaults.
- The final setup step presents the civilized-play term to every player.
- Failure to agree creates an `ABSENT/DQ` player before turn 1. The player keeps a public record and house but cannot receive action rights or act.
- A two-player match enters Compatibility only when both players are present.

## 2. Map and movement

- Every player has a house with `inside` (height 1), `roof` (height 2), and an outside-door position.
- The central tower has floors 1, 2, and 3. `arena` and `church` are ordinary open ground locations.
- Reachable ground-level locations may be crossed in one action when intervening house doors permit passage.
- A closed/locked destination door intercepts an ordinary attempt to enter that house at its outside position.
- Adjacent tower floors are one action apart.
- `X.inside <-> X.roof` is a bidirectional one-action ladder.
- `X.roof -> X.outside` is a one-way no-damage jump.
- `tower.3 -> X.roof` is a one-way jump. A roof cannot reverse-jump to tower 3.
- `tower.3 -> tower.1` is a direct one-action jump for `-1 HP`.
- Tower 3 has height 3; house roofs have height 2.

### Residential-ownership invariant

Close-the-Door-and-Beat-the-Dog is the only ordinary play rule that checks residential ownership. Every player may otherwise enter, use ladders/roofs, operate legally reachable doors, destroy structures, and attack through any house under the same positional and inventory rules.

## 3. Ordinary versus marked illegal movement

Intent is derived exclusively from surface syntax.

- Ordinary forms include `move`, `go`, bare locations, `>`, and `->`.
- If an ordinary requested transition is legal, it executes normally.
- If an ordinary requested transition is illegal, its location effect is provisionally applied and tagged `accidental`.
- Marked forms include `cheat`, `teleport`, `~~>`, and legacy compact `~>`.
- A marked form is legal only when the underlying requested transition is actually illegal; using a marked form for an ordinary legal transition is rejected atomically.
- A valid marked-illegal transition is provisionally applied and tagged `deliberate`.
- Players and reporters cannot type or override `a/d` intent.
- The terminal does not announce Report availability and does not expose the internal eligibility window in `state`.

## 4. Doors and windows

- Door states: open, closed, locked, destroyed.
- Closing and locking are separate actions.
- A locked door cannot be opened from outside. A player already inside may unlock and open it in one action.
- A destroyed door is a permanent open human passage.
- Window states: intact or destroyed.
- A destroyed window permits projectiles but never becomes a human passage.
- Direct `shooter -> door` or `shooter -> window` fire is forbidden. A structure can be struck only as a layer of a declared door/window interior trajectory.

## 5. Remote geometry and Aim

- Remote weapons cannot be used from inside a house.
- Roofs are open firing areas.
- A remote weapon cannot attack its shooter's same position.
- Flying knife: equal height and different vertical projection.
- Gun: different vertical projection; height may differ.
- Aim persists through opponent actions and environmental changes.
- The aimer's own unrelated action cancels Aim. Aim -> Load -> Fire is compatible.
- Empty-position Aim/fire is legal.

Flying-knife house entry follows currently open/destroyed structures. Gunfire against a house interior must declare `via door` or `via window` no later than Fire.

## 6. Ordered bullet trajectories

Only these two interior collinear models exist.

Door line:

```text
shooter -> X.outside player layer -> X.door entity layer -> X.inside player layer
```

Window line:

```text
shooter -> X.window entity layer -> X.inside player layer
```

The order is normative.

- A closed/locked door is an entity. An open/destroyed door is absent as an entity, but the door line remains valid.
- An intact window is an entity. A destroyed window is absent as an entity, but the window line remains valid.
- Normal ammunition hits the nearest nonempty entity layer and then stops.
- AP ammunition hits every entity layer in sequence.
- When a player layer is hit, every living player at that position except the shooter loses exactly `1 HP`; allies are not protected.
- When a structure layer is hit, that door/window becomes permanently destroyed.
- Therefore, one normal bullet destroys at most one structure and cannot continue beyond the first struck entity layer.
- AP has the same ordered-line effect whether the door/window started intact, open, or destroyed; nonexistent structure layers simply contribute no structure hit.
- `aim X.outside` targets only the outside position and never infers the remaining door line.

## 7. Knives

- A normally acquired knife starts normal.
- Normal knife attacks the actor's position for `1 HP` to every other player there.
- Normal <-> flying conversion costs one action.
- If a player spends two consecutive own action opportunities acquiring knives, the second is forced flying. Opponent opportunities do not break the chain; another action by that player does.
- A fired flying knife lands at the attacked position.
- Self-attack requires a normal knife, deals exactly `1 HP` only to the actor, and does not attack the position.

## 8. Guns and ammunition

- Guns require loaded ammunition and hold at most two rounds.
- Each load costs one action. Loaded rounds cannot be unloaded.
- Normal and AP rounds may be mixed.
- Fire selects and consumes one loaded round; another loaded round remains.
- Two ordinary unloaded bullets combine into one AP round in one action.
- AP may be fired at an ordinary non-interior position, but multi-layer human/structure penetration exists only on the two declared interior trajectories.

## 9. Items

- No inventory quantity limit is defined.
- One action steals exactly one item from a living co-located player.
- Natural death drops all inventory at the death position.
- One pickup action takes the entire local ground pile.
- One drop action may place any selected number of carried items on the ground.
- Inventories, chambers, and ground piles are public.

## 10. Raw, pull-down, and stun

- `Raw` means carrying no items.
- Only Raw players may suplex. Suplex gives every other co-located player `+2 stun`.
- Pull-down requires exact vertical correspondence with the target exactly one floor above. The target moves down and receives `+1 stun`.
- While `S > 0`, a won ordinary action right can only wake, reducing `S` by 1.
- `M` begins at 3 and is future stun tolerance.
- For incoming stun `d`, set `T=S+d` using old `M`:
  - `T < M`: `S=T`, `M` unchanged;
  - `T >= M`: `S=old M`, then `M=M-1`.
- This is mechanical even if current `S > M`.
- `M=0` prevents future new stun; existing `S` must still be woken away.

## 11. Wand and cultivation

- The wand starts on `tower.3` as a ground item.
- It may be picked up or stolen under ordinary item rules.
- Cultivation count belongs to the player and need not be continuous.
- First cultivation creates one special knife; the creation choice is normal or flying.
- Third cultivation gives `+1 HP` and may exceed initial HP.

## 12. Close-the-Door-and-Beat-the-Dog

Trigger:

1. The prospective initiator is the owner and is inside that own house.
2. An enemy stands at that house's outside position.
3. The enemy opens that door.
4. The owner wins the immediately following ordinary contest.
5. The owner selects this reaction instead of another action.

Effect:

- owner moves outside;
- intruder moves inside;
- door becomes closed, not locked.

Another winner, another owner action, or a destroyed door expires/prevents the reaction.

## 13. HP, death, and disciplinary DQ

- `HP <= 0` is natural death and drops inventory.
- Ordinary play has no respawn.
- Every confirmed violation increments the same `V`.
- `V=3` immediately disqualifies the player without natural death and without dropping inventory.
- `ABSENT/DQ` is also not natural death.

## 14. Report

- Report is a global immediate reaction and consumes no ordinary action right.
- Eligibility lasts internally until the next contest winner is submitted, but the runtime provides no reminder.
- False Report costs the reporter `0.5 HP` and adds no violation.
- Report uses Point/RPS only.

Point/RPS adjudication:

- During the first three rounds, the reporter wins immediately by winning any round.
- If the reporter wins none and the accused wins at least one, the accused wins after round 3.
- If all three tie, death mode continues until the first non-tie.

Reporter wins factual adjudication:

- accidental: rollback, accused `-1 HP`, `V+1`, and restore the original action right if the accused remains eligible;
- deliberate: rollback, accused `-2.5 HP`, `V+1`, and the original action right remains spent.

Accused wins C-class adjudication:

- accused still receives `V+1` but no violation HP penalty;
- reporter loses `0.5 HP`;
- illegal changes to another player's state/numbers cannot survive;
- the confirmed preservable special case remains arbitrary illegal self-position movement.

## 15. No-Report CALLBACK

When the next contest winner is entered while an eligible violation remains, the terminal displays `CALLBACK` and performs ex-officio correction.

Common result:

- rollback the illegal movement;
- accused `V+1`;
- no Report-style HP penalty.

Intent-specific action-right result:

- accidental: the just-submitted next winner is cancelled and the original actor receives the restored action right;
- deliberate: the original right remains spent and the submitted next winner receives the new action right;
- if accidental `V+1` causes immediate DQ, restoration is impossible and the submitted winner remains effective.

## 16. 1v1 compatibility

Two present players begin with the joint sequence:

```text
small-knife -> rush-home -> pants -> finish
```

Either player may contribute the expected next step after winning. A wrong/repeated step is rejected. Refusal clears progress, enters Standard, does not consume the current won right, and lets that winner immediately perform the first Standard action. Completing `finish` ends the opponent's entire life/HP.

## 17. Victory and profile boundary

- Public fixed-team elimination determines victory.
- Supported rosters include 1v1, free-for-all, symmetric/asymmetric teams, and arbitrary N/K.
- Church prayer/random effects, identity/role victory, and load/defend/fire Report are not defined in Core v2.1.
