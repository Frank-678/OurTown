# Our Town — Core Rules v2.0

This file defines the executable **Core profile**. Church prayer, identity victory, and the alternate load/defend/fire Report protocol are explicitly outside this profile; their absence is a profile decision, not a runtime defect.

## 1. Map and movement

- Every player owns a house with `inside` (1F), `roof` (2F/open roof), and a door-outside position.
- The central tower has floors 1, 2, and 3.
- Ground-level horizontal movement is one action between spatially reachable positions.
- If source and destination house doors permit passage, a player may cross directly from one house interior to another in one action.
- A closed/locked destination door intercepts a reachable ground-level attempt at the destination outside position.
- Tower movement between adjacent floors costs one action.
- `X.inside <-> X.roof` by ladder costs one action in either direction.
- `X.roof -> X.outside` is a one-way downward jump costing one action and no HP; `X.outside -> X.roof` is not its reverse route.
- `tower.3 -> X.roof` is a one-way downward jump costing one action; `X.roof -> tower.3` is forbidden.
- Every player may use all of these ladder and jump routes, regardless of who owns house `X`.
- `tower.3 -> tower.1` may be performed directly in one action for `-1 HP`.
- Tower 3F has height 3; house roofs have height 2. They are not the same horizontal plane.

### Residential-ownership invariant

- During play, **Close-the-Door-and-Beat-the-Dog is the only rule whose legality or effect distinguishes a house owner from another player**.
- Every other house-related rule depends only on position, geometry, structure state, inventory, team, and other explicitly stated conditions—not on residential ownership.
- Consequently, any player may enter another house, use its ladder and roof routes, operate its door from a legally permitted side, destroy its structures, or attack through it under exactly the same ordinary conditions as its owner.

## 2. Doors and windows

- Door states: open, closed, locked, destroyed.
- Closing and locking are separate actions.
- A locked door cannot be opened from outside.
- A player already inside the house may unlock + open the locked door in one action.
- A destroyed door no longer exists and is an open passage for people and ordinary remote fire.
- An intact window blocks ordinary gun/flying-knife fire.
- A destroyed window permits ordinary remote fire into the house.
- A window never becomes a human passage, even when destroyed.

## 3. Remote combat geometry

- Remote weapons cannot be used from a house interior.
- Roofs are open firing areas.
- Gun/flying knife cannot be used against the shooter's same position.
- Flying knife: shooter and target must have the same height and different vertical projections.
- Gun: shooter and target must have different vertical projections; guns may cross height levels.
- Position attacks target a position, not a named character. Every player at that position except the initiator is hit, including allies.
- Empty-position Aim/attack is legal.
- Aim persists through opponent actions and environmental changes.
- The aimer's own unrelated action cancels Aim.
- Confirmed compatible chain: Aim -> Load -> Fire.

### Instantaneous N-point house-entry geometry

Door route:

```text
any legal firing position -> X.outside -> X.door -> X.inside
```

Window route:

```text
any legal firing position -> X.window -> X.inside
```

The geometry is evaluated instantaneously at Aim/fire time. It is not a persistent physical ray stored across the map.

## 4. Knives

- A normally acquired knife starts in normal state.
- Normal knife attacks the same position for 1 HP position damage.
- Normal <-> flying conversion costs one action in either direction.
- If a player uses two consecutive **own action opportunities** to acquire a knife, the second acquired knife is forced flying.
- Opponent action opportunities do not break this chain; another action by that same player does.
- A fired flying knife lands at the attacked position as a ground item.
- Self-attack requires a normal knife, costs one action, deals exactly 1 HP only to the actor, and does not position-damage co-located players.

## 5. Guns and ammunition

- Guns require ammunition and explicit loading.
- A gun can hold at most two loaded rounds.
- Each loaded round costs one action to load.
- Loaded rounds cannot be unloaded.
- Normal and AP ammunition may be mixed in one gun.
- Firing selects one currently loaded ammunition type as part of that fire action.
- A second already-loaded round remains available after the first shot.
- Two ordinary unloaded bullets may be combined in one action into one AP round.
- AP may also be used as an ordinary bullet.
- AP declared to penetrate an intact door/window may damage the inside position and permanently destroy the penetrated structure.
- Normal or AP gunfire may directly destroy a door/window.
- At `X.outside`, a shooter is too close to remotely shoot `X.door` itself and must move farther away.

## 6. Items

- No stated inventory quantity limit exists for knives, guns, or ammunition.
- One action may steal exactly one item from a living co-located target.
- Natural death drops all carried items at the death position.
- One action at a ground pile picks up every ground item there.
- One action may voluntarily drop any chosen number of carried items.
- Inventories and ground items are public.

## 7. Raw, control, and stun

- `Raw` means carrying no items at all.
- Only Raw players may use suplex.
- Suplex gives every other player at the same position `+2 stun`; the initiator is excluded and allies are not protected.
- Pull-down requires exact vertical correspondence with the target exactly one floor higher. The target moves to the lower position and receives `+1 stun`.
- `S` is current stun. While `S > 0`, a won ordinary action right can only wake, reducing `S` by 1.
- `M` is future stun tolerance and normally begins at 3.
- For incoming stun `d`, compute `T = S + d` using the old `M`:
  - `T < M`: `S = T`, `M` unchanged.
  - `T = M`: `S = M`, then `M = M - 1`.
  - `T > M`: `S = old M`, then `M = M - 1`.
- This formula is mechanical: if current `S > M`, new stun may reduce `S` back down to the old `M`.
- `M = 0` gives permanent immunity to future new stun. Existing `S` still has to be woken away.

## 8. Wand and cultivation

- The wand begins as a ground item at `tower.3`.
- Picking it up uses the ordinary pickup action.
- A living holder may lose it through the ordinary one-item steal action.
- Cultivation count belongs to the player, not the wand, and does not require continuity.
- First cultivation immediately creates one special knife; only at creation does the player choose normal or flying state.
- Third cultivation gives `+1 HP` and may exceed starting HP.

## 9. Close-the-Door-and-Beat-the-Dog

Every qualifying opening can create this reaction window, not merely the first one.

Trigger:

1. The prospective initiator is the owner of that house and is the inside party, located inside that house.
2. An enemy is at that house's outside position.
3. The enemy opens that door.
4. On the immediately following ordinary contest, the owner wins.
5. The owner chooses the reaction instead of another action.

One-action effect:

- owner moves outside;
- intruder moves inside;
- door becomes closed but not locked.

If another player wins the next contest, or the owner wins but chooses another action, that reaction window expires. A destroyed door cannot support the rule.

## 10. HP and death

- Starting HP belongs to each player and is configured independently.
- A match-level HP value, when supplied, is only the default for players whose personal HP is omitted.
- Current HP and initial HP are distinct fields; cultivation may raise current HP above initial HP.
- `HP <= 0` is natural death.
- Ordinary play has no respawn.

## 11. Report and violations

- Report is an immediate reaction and requires no ordinary action right.
- Report standing expires when the next ordinary action-right contest begins.
- Nobody is punished merely for failing to Report.
- If no Report occurs before that contest, D-class/ex-officio correction rolls back the illegal effect, counts the factual violation, and applies no Report-style HP penalty.
- False Report is legal risk-taking: reporter `-0.5 HP`; it is not itself a violation.
- All confirmed violation classes count toward the same `V`.
- Third confirmed violation causes immediate personal disqualification/loss without point-kill.
- Disciplinary disqualification is not natural death: carried items remain attached to the public disqualified-player record and are not dropped. Because stealing requires a living target, those items are no longer obtainable in Core play.

### Default point-kill adjudication

- Up to the first three RPS rounds are evaluated.
- Reporter wins adjudication immediately by winning any one of those rounds.
- If reporter wins none and accused wins at least one by the end of round 3, accused wins adjudication.
- If all first three rounds tie, death mode continues until the first non-tie.

If reporter wins a factual violation:

- accidental/unfamiliarity: illegal action invalid, `-1 HP`, `V+1`;
- deliberate strategic violation: illegal action invalid/rolled back, original action right remains spent, `-2.5 HP`, `V+1`.

If accused wins (C-class concept):

- factual violation still gives accused `V+1`;
- accused receives no violation HP penalty;
- reporter loses `0.5 HP`;
- effect validity is determined separately;
- illegal changes to another player's state/numeric values cannot survive;
- confirmed preservable special case: arbitrary illegal **self-position teleport** may survive.

The currently reconstructed executable strategic violation is that arbitrary self-position teleport. Other unknown violation mechanics are not invented.

## 12. Public information

At all times, all players may see all operations/results/data, positions, HP/S/M/V, inventories, loaded ammunition, ground items, Aim states, and door/window states.

## 13. 1v1 original compatibility

Classic sequence:

1. `small-knife`
2. `rush-home`
3. `pants`
4. `finish`

Completing `finish` ends the opponent's entire life/HP and bypasses Standard play.

On any won compatibility hand, the winner may refuse further compatibility. Refusal:

- clears prior classic progress;
- switches to Standard play;
- does **not** consume that won action right;
- allows the same winner to use that right immediately for the first Standard action.

Compatibility progress belongs to the joint sequence rather than to one controller. If the next ordinary contest is won by the other player, that player may contribute the next expected compatibility step. A wrong or repeated step is rejected; controller change alone neither resets nor blocks the sequence.

## 14. Core-profile boundary

The runtime supports 1v1, 1v1v1, 2v2, 3v3, asymmetric fixed teams, and arbitrary N-player/K-team play through the same team-elimination rule.

The following optional expansions are deliberately not defined or executable in Core v2.0:

- Church prayer/random-effect table. `church` remains an ordinary ground-level location.
- Identity/role-specific victory conditions. Players have only public fixed-team membership.
- Alternate pre-selected Report protocol using `load / defend / fire`. Core Report uses Point/RPS only.
