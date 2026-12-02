# Factions and the Galactic Civil War

Roadmap step 4 (`docs/ROADMAP.md`): joining a side, its ranks, covert and
overt, the side's NPCs, faction points. Built on the `civil-war` branch, a
piece at a time.

## What a player is

- **Faction**: `character_attributes.faction_id` (the `faction` table: 1
  neutral, 2 rebel, 3 imperial), as in the base data.
- **Status** (`character_faction_status.faction_status`, migration 098):
  - 0 **on leave**: a member, left alone by both sides;
  - 1 **covert** (a combatant): the other side's NPCs attack them;
  - 2 **overt** (special forces): the other side's overt players may attack
    them too, and they show as overt (the PvP status's overt flag).
- **Rank** (`character_faction_status.faction_rank`): sent to the client
  (the creature baseline); no row means on leave, rank 0. The ranks are
  `faction_ranks` (migration 099, from the client's
  `datatables/faction/rank.iff`): 22, from recruit (0) to surface marshal
  (21), each with the standing a promotion to it costs over the faction's
  minimum. A server tunes them in the table, for example
  `UPDATE swganh.faction_ranks SET cost = 300 WHERE name = 'lance_corporal';`.

The character sheet shows the status (its faction state field).

## Who fights whom

`src/Common/FactionRules.h` (tested in `faction_rules_unittest.cc`):

- neutrals are nobody's enemy, and a side is not its own;
- a side's NPCs are always combatants: they fight the other side's NPCs
  and its covert and overt players, never one on leave;
- two players fight only when both are overt.

What a player sees follows the same rules: an enemy of their side (an
Imperial NPC to a covert Rebel, an overt Rebel to an overt Imperial) shows
as attackable, aggressive, with a red name (`pvpStatusSeenBy`,
`src/ZoneServer/Faction.h`). A side's NPCs attack an enemy player who comes
within their attack range, aggressive or not (`AttackableCreature`); the
CSR frog's NPC aggression off still keeps them away.

These rules are the common understanding of pre-CU play, to be checked
against the guides' faction chapters (An Empire Divided, the 2004 guide)
when their pages are in; so are the timers and the rank costs still to
come.

## The side's NPCs

Templates carry their side in `non_persistent_npcs.faction` (the same
ids), which the client is told. So far: the 2004 guide's civil patrol,
cadets and probots, at the Imperial vs Gungan battle on Naboo (migrations
096, 097; `docs/SPAWNS.md`, battle sites).

## The recruiters

The 29 recruiters (persistent NPCs, family 6, `Recruiter`; their side is
their faction) talk through conversation 101 (migration 101), whose pages
and options are the client's `string/en/faction_recruiter.stf` keys:

- a neutral may join, as a covert member at rank 0, if their standing with
  the side is at least the join minimum (`join_faction_denied` otherwise);
- a member gets the member's greeting with their rank and the menu: go
  overt (at once), go covert (after `factionCovertHours`), ask for a
  promotion, resign (after `factionResignHours`) or rescind a resignation;
- the other side's members get the brush-off (`greeting_hate`).

A promotion needs the next rank's cost (`faction_ranks`) in standing over
the join minimum, and spends it (reconstructed). Each change is saved at
once (`character_faction_status`, `character_attributes.faction_id`) and
shown to the player and everyone around; a timed change waits in
`pending_change` / `pending_at` and is applied when due (checked every 10
seconds, and when the player next talks to a recruiter).

Settings (the zone's config, e.g. `general.cfg`; reconstructed until the
guides' faction pages give the real values):

```
# The faction standing needed to join a side (and its minimum).
factionJoinMinimum = 0
# Hours to resign, and to go back to covert from overt (0.01 = 36 s; 0 = at once).
factionResignHours = 1
factionCovertHours = 1
# The standing a kill of a side's NPC gives with the other side, and takes
# from its own, per level of the NPC.
factionPointsPerLevel = 1
```

## Faction standing from kills

A player who kills an Imperial or Rebel NPC (their share of the kill, as
for experience: the top damage dealer, or each member of the top group
within range) gains standing with the other side and loses as much with
the NPC's: its level times `factionPointsPerLevel` (reconstructed), told
with the client's `base_player` messages (`prose_award_faction`,
`prose_lose_faction`). The client also has `prose_max_faction` and
`prose_min_faction`, so standing had a cap and a floor: their values are
for the guides' pages. Neutrals earn
it too: that is how a neutral reaches a side's join minimum. Standing is
`character_faction` (one row a faction, made with the character). The
CSR `/kill` deals no damage, so it earns nothing.

Not yet: going on leave (no recruiter option for it in the strings), the
faction shop, hirelings, training, selling intelligence, the shuttle
extraction; and faction points to earn standing (step 2 below), so for now
only a join minimum of 0 lets anyone join.

## Setting a side by hand

A character's side can also be set in the database; it is read when the
character is loaded (a fresh login, or after a zone restart):

```sql
-- Make the character Rebel and covert (2 = overt, 0 = on leave).
UPDATE swganh.character_attributes SET faction_id = 2
  WHERE character_id = (SELECT id FROM swganh.characters WHERE firstname = 'Name');
INSERT INTO swganh.character_faction_status (character_id, faction_status, faction_rank)
  SELECT id, 1, 0 FROM swganh.characters WHERE firstname = 'Name'
  ON DUPLICATE KEY UPDATE faction_status = 1;
```

## Still to do

1. Recruiters: done (above), but for on leave and the faction services.
2. Faction points: earned for kills (above) and spent on ranks; still to
   come, the recruiters' goods and the guides' amounts.
3. TEF (a player who helps an overt player becomes attackable), PvP
   between overt players, death and the faction status.
4. City garrisons: the guide's Crackdown troops in the towns, patrolling
   and guarding, joining a fight on the side of a player in favour.
