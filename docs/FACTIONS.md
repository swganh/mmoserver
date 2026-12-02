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

## Testing before the recruiters

Until recruiters work, set a character's side in the database; it is read
when the character logs in:

```sql
-- Make the character Rebel and covert (2 = overt, 0 = on leave).
UPDATE swganh.character_attributes SET faction_id = 2
  WHERE character_id = (SELECT id FROM swganh.characters WHERE firstname = 'Name');
INSERT INTO swganh.character_faction_status (character_id, faction_status, faction_rank)
  SELECT id, 1, 0 FROM swganh.characters WHERE firstname = 'Name'
  ON DUPLICATE KEY UPDATE faction_status = 1;
```

## Still to do

1. Recruiters: join and resign, go covert, overt or on leave (with the
   timers), promotions; their conversation from the client's strings.
2. Faction points: earned for kills of the other side, spent on ranks
   and the recruiters' goods.
3. TEF (a player who helps an overt player becomes attackable), PvP
   between overt players, death and the faction status.
4. City garrisons: the guide's Crackdown troops in the towns, patrolling
   and guarding, joining a fight on the side of a player in favour.
