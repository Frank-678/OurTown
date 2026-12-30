# Our Town — Core Rules v2.6

This is the executable Core profile. Church prayers have two selectable effects. Identity victory and load/defend/fire Report are outside this version.

## 1. Players, agreement, and language options

- Starting HP is configured independently for every player.
- Current HP and initial HP are distinct. Current HP may later exceed initial HP.
- Each player independently chooses whether omitted action parameters receive deterministic defaults.
- The final setup step presents the civilized-play term to every player.
- Setup asks whether administrator DQ review is enabled. If it is off, failure to agree creates an `ABSENT/DQ` player before turn 1. If it is on, the administrator chooses `confirm`, `keep`, or `retry`: confirm creates `ABSENT/DQ`; keep permits the recorded non-acceptance; retry discards that response and asks again.
- A two-player match enters Compatibility only when both players are present.

## 2. Map and movement

- Every player has a house with `inside` (height 1), `roof` (height 2), and an outside-door position.
- The central tower has `tower.1.inside`, `tower.1.outside`, floors 2 and 3. `t1`/`tower.1` mean the inside node. `arena` and `church` are ordinary open ground locations.
- Reachable ground-level locations may be crossed in one action when intervening house doors permit passage.
- A closed/locked destination door intercepts an ordinary attempt to enter that house at its outside position. If already at that door, walking straight through it instead provisionally enters the interior and is a violation. Report or CALLBACK then applies.
- Ground movement reaches `tower.1.outside`; `tower.1.outside <-> tower.1.inside` is the tower entrance.
- Only `tower.1.inside` connects upward to tower 2. Tower floors 2 and 3 remain adjacent.
- `tower.2 -> tower.1.outside` is a one-way no-damage jump. Its reverse is illegal.
- `X.inside <-> X.roof` is a bidirectional one-action ladder.
- `X.roof -> X.outside` is a one-way no-damage jump.
- `tower.3 -> X.roof` is a one-way jump. A roof cannot reverse-jump to tower 3.
- `tower.3 -> tower.1.inside` is a direct one-action jump for `-1 HP`.
- Tower 3 has height 3; house roofs have height 2.
- `up`, `down`, `in`, and `out` resolve from the actor's current location. `up/down` traverse one vertical link; `in/out` cross a house entrance or the tower-floor-1 entrance. Tower-2 `down` uses the ordinary stair to `tower.1.inside`; the outside jump must target `tower.1.outside` explicitly.
- Normal edges use `move`; jump-only edges use `jump <location>`. Jump-only edges are `tower.2 -> tower.1.outside`, `X.roof -> X.outside`, `tower.3 -> X.roof`, and `tower.3 -> tower.1.inside` (the last costs 1 HP). `jump31`/`j31` is the legacy shorthand for the last edge. `move` on an available jump edge, or `jump` on an ordinary edge, is an immediate action-type error, never a Reportable violation.

### Residential-ownership invariant

Close-the-Door-and-Beat-the-Dog is the only ordinary play rule that checks residential ownership. Every player may otherwise enter, use ladders/roofs, operate legally reachable doors, destroy structures, and attack through any house under the same positional and inventory rules.

## 3. Ordinary versus marked illegal operations

The declaration determines initial intent. Contesting an accidental violation escalates it irrevocably to deliberate.

- The violation-tolerant set contains state-changing actions in Movement/Structures, Items, Cultivation, Combat/Control, and Aim/Fire.
- Ordinary syntax for a well-formed but illegal included action derives `accidental` after a winner/action-right holder exists.
- Prefixing an included action with `cheat` derives `deliberate`; movement additionally accepts `teleport`, `~~>`, and `~>`.
- Winner statements, Report, Point/RPS, shell/meta commands, Compatibility proposal/refusal, and inactive-profile commands are not violation-tolerant.
- Unknown syntax, bad identifiers/parameters, and disabled-default omissions remain errors, restore state, and retain the action right.
- `jump`, `jump31`, `dog`, and `fly` are bounded named abilities, not generic illegal-movement syntax. A wrong source, target, timing, or capability condition for one of them is an error, not a violation. A `move` over a non-edge that is not a named jump edge remains a violation candidate.
- A `cheat` marker never makes an action illegal. The engine classifies the identical unmarked action; if that base action is legal, the entire marked transaction is rejected atomically and the action right is retained.
- Ordinary movement forms include `move`, `go`, bare locations, `>`, and `->`.
- If an ordinary requested transition is legal, it executes normally.
- If an ordinary requested transition is illegal, its location effect is provisionally applied and tagged `accidental`.
- Marked movement forms include `cheat`, `teleport`, `~~>`, and legacy compact `~>`.
- A marked form is legal only when the underlying requested transition is actually illegal; using a marked form for an ordinary legal transition is rejected atomically.
- A valid marked-illegal transition is provisionally applied and tagged `deliberate`.
- Players and reporters cannot type or override `a/d` intent.
- The terminal does not announce Report availability and does not expose the internal eligibility window in `state`.

### Error / violation allocation

| Classification | Actions and conditions | Result |
|---|---|---|
| Violation candidate | `move`/relative movement except a named jump edge; `open`, `close`, `lock`; `get`, convert/combine/load/drop/pickup/steal; cultivate; knife/self/suplex/pull/wake; Aim/Fire/throw; extensions that explicitly opt in | A well-formed rule failure becomes accidental or deliberate (when marked), consumes the right, and creates a provisional case—even when it has no deterministic effect. |
| Error only | `jump`, `jump31`, `dog`, `fly`; mode mismatches (`move` on a jump edge or `jump` on a normal edge); malformed input, unknown IDs, and missing disabled defaults | State rolls back, no `V`/Report case is made, and the right remains. |
| Never a violation candidate | winner submission, Report/Point/RPS, `query`, `check`, `state`, `log`, `undo`, help/language/defaults, Compatibility control, and inactive-profile commands | These are controls or non-actions; each follows its own validation rule and never creates `V`. |

Every deterministic illegal effect is provisionally applied and remains Report-eligible: doors/windows, HP, stun, items and chambers, Aim, cultivation/compatibility progress, other players' locations, and all other world state. A complete pre-action snapshot is retained. If an effect cannot be determined because a target/item is missing, no state object is invented; a no-effect violation is recorded.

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
- The aimer's own unrelated action cancels Aim. Loading preserves Aim only for the exact gun being aimed. Loading a different gun or loading while aiming a flying knife cancels Aim. Firing a gun keeps Aim on the original location, even if its occupants leave. An aimed weapon that changes hands loses Aim.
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
- Consecutive acquisitions by the same player yield an ordinary knife first, then a mandatory flying knife. From the third acquisition onward the player chooses each time with `get knife normal` or `get knife flying`. With parameter defaults on, omitted choices default to normal. The first two use `get knife` without a choice.
- Another player's turn does not interrupt this run. A different completed action by the player resets it. Count personal actions, not knives in inventory. Snapshots restore this progress. OTMAP accepts `knife-run=0|1|2` (2 means at least two).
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

### Church

At church the four actions are `kneel`, `pray`, `pray`, then `pray peace` or `pray rain`. The last choice is immediate. Provisional declarations use the same effects, even outside church. Both timers and all affected positions, doors and prayer progress are included in the pre-action snapshot.

- Peace opens every surviving door, including locks. Closing, locking and ground pickup are blocked for the next 15 ordinary actions.
- Rain bars roofs and tower 3 for the next 10 ordinary actions. Occupants descend one level safely.
- The current implementation uses personal consecutive actions, independent turn deadlines, refresh on repeat and no automatic relocking. These durations are provisional. Report input and Point rounds never advance a timer.

## 12. Close-the-Door-and-Beat-the-Dog

Trigger:

1. The prospective initiator is the owner and is inside that own house.
2. Another player (including a teammate) stands at that house's outside position.
3. That player opens that door.
4. The owner wins the immediately following ordinary contest.
5. The owner selects this reaction instead of another action.

Effect:

- owner moves outside;
- intruder moves inside;
- door becomes closed, not locked.

Another winner, another owner action, or a destroyed door expires/prevents the reaction.

Using Dog arms one hidden `fly` entitlement. The owner must win the immediately next ordinary contest and select `fly <absolute-location>` as that next ordinary action; it then reaches any named location. Any other winner, or any other consumed owner action, expires it. Its availability is never announced; only `query fly` may reveal it to the current actor.

## 13. HP, death, and disciplinary DQ

- `HP <= 0` is natural death and drops inventory.
- Ordinary play has no respawn.
- Every confirmed violation increments the same `V`.
- `V=3` disqualifies the player without natural death and without dropping inventory.
- If a player already has `V=2`, the next violation is resolved at its input instant and Report/Point/RPS are bypassed.
- With administrator DQ review **off**, all provisional effects roll back, `V` becomes 3, DQ occurs immediately, and the action is consumed.
- With administrator DQ review **on**, play pauses at `town/admin/dq>`. The administrator may inspect `state`, `log [N]`, or `audit`, then types `confirm`, `keep`, or `retry` and verifies `OUR_TOWN_ADMIN_PASSWORD`. `confirm` applies the DQ result. `keep` declines DQ, keeps the triggering operation valid/effective, clears its violation case, and leaves `V=2`. `retry` declines DQ, rolls back the triggering operation, leaves `V=2`, restores that player's action right, and requires a new input. An incorrect password changes nothing and leaves the review pending.
- `ABSENT/DQ` is also not natural death.

## 14. Report

- Self-report is an invalid input. It costs no HP, consumes no right and does not close an existing case.
- Report is a global immediate reaction and consumes no ordinary action right.
- Eligibility lasts internally until the next contest winner is submitted, but the runtime provides no reminder.
- False Report costs the reporter `0.5 HP` and adds no violation. Reporting an innocent third party does not close the actual case. This independent penalty survives both Report and CALLBACK rollback.
- Determine Report and next-winner eligibility from the pre-violation world, including independent penalties. A player provisionally reduced to zero HP can still report. Defer victory until adjudication or correction.
- A teammate Report pauses for an opponent to take over via `claim PLAYER`. Use `pass` if nobody claims it. Validate the accusation only after the choice. A false filing costs the original filer 0.5 HP. A valid claim transfers the Point role and Point loss penalty to the claimant. No point, answer or next winner is accepted during this pause.
- A reported accidental violator must choose `admit` or `contest`. Admission revokes the action and costs 1 HP. Contesting upgrades it to deliberate. This decision precedes any Point throw.
- An explicitly deliberate or contested violation requires Point/RPS. The accused may `forfeit` at any time for a loss, with no downgrade. Winning any one of the first three rounds wins the case for the reporter. Three ties continue to the first decisive round. Otherwise the accused wins after three.
- If the reporter wins, or the accused forfeits, revoke the action and charge the accused 2.5 HP. If the accused wins, charge the reporter 0.5 HP and apply the permitted-effect test below. An accused win still confirms the violation.
- Every confirmed violation adds one strike, and the original action remains spent, even on admission. The third strike follows section 13 before a Report can begin.

## 15. No-Report CALLBACK and permitted effects

Entering the next ordinary winner closes the previous case. Neither intent costs Report HP on CALLBACK. The submitted winner receives the next right if eligible.

- An unreported accidental violation always rolls back.
- A deliberate violation may retain its permitted effect either without a Report or by winning Point. The same effect test applies on both paths. A move may retain the actor's landing. Revoking a harmful action undoes its whole effect, including collateral damage and dropped items. Assess harm when the provisional action is applied, before unrelated Report penalties. HP loss, death, disqualification, increased stun or reduced stun tolerance in any other player revoke the whole effect. Stealing a gun alone is permitted. A later attack is evaluated separately.
- A third strike bypasses this exception. A no-effect declaration creates no new item or target.
- The terminal uses `check` for referee inspection. Formal tabletop play exposes no preview and has no undo button.

## 16. 1v1 compatibility

Two present players begin with the joint sequence:

```text
small-knife -> rush-home -> pants -> finish
```

Either player may contribute the expected next step after winning. A wrong/repeated step is rejected. Refusal clears progress, enters Standard, does not consume the current won right, and lets that winner immediately perform the first Standard action. Completing `finish` ends the opponent's entire life/HP.

## 17. Read-only adjudication tools

`check(action)` uses the current action-right holder; `check(A -> action)` names a player explicitly and works before winner submission. It simulates the exact parser/rule transaction and reports `LEGAL`, `INVALID`, or `VIOLATION`, accidental/deliberate intent, severity 0–3, and rollback/preservation consequences. It never changes state, V, turn, or action right and never counts as an action, though the input remains in the audit trail.

## 18. Complete audit and match conclusion

Every input line is append-only operation data, including blank/meta/help/check input, invalid commands, winner statements, actions, Report/RPS, and end-log choices. Each operation receives a match-scoped fixed-width ID and records exact raw/normalized input, UTC receipt/completion timestamps, prompt/actor context, result, action-right consumption, state fingerprints, and related committed event IDs. Internal facts have separate event IDs.

At match conclusion the terminal asks whether to show, save, show-and-save, or decline the log. JSONL schema `our-town-audit/2.0` uses strict RFC3339 UTC microsecond timestamps and fixed-width match/operation/event/turn/player/team IDs.

## 19. OTMAP/1 scenario mode

Scenario mode restores a designed endgame without replaying earlier turns. It may specify players/teams, current and initial HP, position, S/M/V, defaults, cultivation, status, exact inventories and item IDs, loaded gun chambers, ground piles, Aim and route, doors/windows, phase/turn, compatibility progress, dog window, and current action right.

Omitted player values default to HP `4/4`, own interior, `S=0`, `M=3`, `V=0`, defaults on, cultivation 0, alive, no inventory, and no Aim. Omitted world values default to turn 1 Standard, closed doors, intact windows, empty ground (including no automatic wand), and no compatibility/dog/action-right state. The loader validates uniqueness, types, item/chamber rules, Aim references, living action holder, and phase constraints before play starts.

## 20. Extensions and platform boundary

- Extensions register versioned metadata, explicit dependencies, deterministic priority, and exclusive custom verbs before a match starts.
- Registration is atomic. Invalid IDs, incompatible API versions, missing dependencies, duplicate IDs/verbs, and every built-in command or alias are rejected without partly installing the extension.
- Read-only pre-action gates may add rules to built-in or custom actions. Custom execution runs inside the same world-snapshot transaction as Core actions; post-action observers cannot mutate the committed state and their failures are isolated.
- A custom verb becomes an accidental/deliberate violation candidate only when its owner explicitly declares it violation-tolerant and supplies any deterministic provisional effect. Otherwise its rule failure is an ordinary rejection.
- `check(...)`, audit fingerprints, and the match manifest use the same registry and ordering as live execution. The manifest records extension ID, version, API version, and priority.
- Core contains no terminal, graphics, network, store, achievement, or platform dependency. Those capabilities belong to replaceable frontends/adapters over the same authoritative game model.

## 21. Victory and profile boundary

- Public fixed-team elimination determines victory.
- Supported rosters include 1v1, free-for-all, symmetric/asymmetric teams, and arbitrary N/K.
- No random prayer table, identity/role victory or load/defend/fire Report.
