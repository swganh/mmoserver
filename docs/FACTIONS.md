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
  The 2004 guide's military titles (p. 166) give the same costs, Recruit
  10 to Colonel 6000, so the client's table is the era's.

The character sheet shows the status (its faction state field).

## Who fights whom

`src/Common/FactionRules.h` (tested in `faction_rules_unittest.cc`):

- neutrals are nobody's enemy, and a side is not its own;
- a side's NPCs are always combatants: they fight the other side's NPCs
  and its covert and overt players, never one on leave;
- two players fight only when both are overt.

Combat follows them (`playersMayFight`, `src/ZoneServer/Faction.h`): a
player may attack another player in a duel, or when both are Special Forces
of opposing sides, and may then deal the death blow. Medics and doctors
cannot heal a member of the other side ("Medics and Doctors of one faction
cannot heal members of the opposing faction", *An Empire Divided*, p. 380;
`healing:pvp_no_help`), one on leave excepted. Since Publish 13.1 a TEF
"no longer make[s] players vulnerable to PvP without declaring faction",
so a covert or on-leave player can't be attacked by a player.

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
  overt, go covert (from overt, or back from on leave) (both through the client's confirm box, below), ask for a
  promotion (overt only: "Special Forces characters can purchase military
  titles", the 2004 guide, p. 166), resign (after `factionResignHours`) or
  rescind a resignation, or train (below);
- the other side's members get the brush-off (`greeting_hate`).

A promotion needs the next rank's cost (`faction_ranks`) in standing over
the join minimum, and spends it: titles are bought with faction points like
the other perks (p. 166), and a member must keep the 200 (*An Empire
Divided*, p. 380). Each change is saved at
once (`character_faction_status`, `character_attributes.faction_id`) and
shown to the player and everyone around; a timed change waits in
`pending_change` (1 covert, 2 resign, 3 overt) / `pending_at` and is applied when due (checked every
second, and when the player next talks to a recruiter).

Settings (the zone's config, e.g. `general.cfg`):

```
# The faction standing needed to join a side, and to stay in it: "You must
# collect 200 faction points to join a side, and you must maintain at least
# 200 faction points to remain a member" (An Empire Divided, p. 380).
factionJoinMinimum = 200
# Hours to resign, and to go back to covert from overt (0.01 = 36 s; 0 = at once).
factionResignHours = 1
factionCovertHours = 1
# The standing a kill of a side's NPC gives with the other side, per level
# of the NPC, and what its own side takes, times the gain (the swganh wiki's
# NPC Factions page: a CL 100 Rebel gives 100 Imperial, takes 150 Rebel).
factionPointsPerLevel = 1
factionLossRatio = 1.5
# Publish 13.1 and after (the client's gcw.stf): going overt or covert at a
# recruiter opens the client's confirm box ("Type YES in this box"); overt
# then takes factionOvertSeconds, covert factionCovertSeconds, as the box
# says. false: the pre-13.1 recruiter, overt at once and covert after
# factionCovertHours.
factionStatusBoxes = true
factionOvertSeconds = 300
factionCovertSeconds = 30
# Cloning puts a member on leave ("Upon cloning all players will be reset to
# on-leave status", update notes, 25 February 2005).
factionCloneOnLeave = true
# Training: the standing a point of experience costs (reconstructed; the
# client's amount_to_spend_too_small says it is more than 1).
factionTrainingCost = 2
# The standing a faction terminal's mission pays, per difficulty step
# (easy 1, medium 2, hard 3; reconstructed).
factionMissionPoints = 25
# The most standing a player can have with a faction other than their own
# side (with their side, their rank's cap, below); its negative is the
# least (0 = no limit). The swganh wiki's NPC Factions page: "a number
# ranging from 5000 to -5000".
factionStandingMax = 5000
```

The resign and covert hours are reconstructed too.

A cap of 5000 and a join minimum of 200 put Lieutenant (5000) and the ranks
above it out of reach, unless the cap was different for the two sides or
grew with rank. Publish 13's notes say it did (below), with no amounts;
raise `factionStandingMax` (or set 0) for the whole ladder.

## Requisition

"What items are available for requisition?" on the member's menu (covert
and overt; `not_member` on leave) shows the client's categories, each
opening its "Faction Item Requisition" list of the side's items with their
costs; a pick costs its standing (keeping the join minimum) and the item
goes to the inventory (`item_purchase_complete`). The items are
`faction_perk_items` (migration 105): the swganh wiki's Imperial and Rebel
Faction Perk Listings, which name the recruiters as where they came from.
So far furniture (technical furniture; Imperial data terminals), the
Imperial uniform (boots, jacket, pants, hat: 200 a piece, the 2004 guide
p. 166) and weapons and armour (Stormtrooper armour and E11, Power5, sword;
Marine armour and backpack, Laser Carbine, metal staff, Scout Blaster; both
the rocket launcher and mines). Every cost but the uniform's is
RECONSTRUCTED (furniture 100, armour and weapons 300, the rocket launcher
1000, mines 50) and is the server's to tune in the table. Still to come:
installations (the guide's p. 166 costs, once player bases exist),
hirelings (the guide's soldiers, with pets), droid schematics, wearing
rules (`must_be_declared`: a uniform only while Special Forces), and the
Publish 14 prices that follow the planet's GCW standing.

Where: the base data's 29 recruiters. The Imperial fort at Bestine's south
edge (about -1138, -3891; building 1279918) has none in the base data,
though players remember one or two there; to add once someone places them.

## The war's status

`/gcwStatus` (gcw.stf): "To see the status of the Galactic Civil War,
either talk to your local factional recruiter, or read the newsnet
terminals in your nearest starport." Each planet's zone keeps a score for
each side (`gcw_score`, migration 109): a kill of a side's NPC adds the
standing it paid to the other side's score, a faction mission its standing
to its side's. The scores fade by `factionWarFadePerHour` (0.99 an hour,
about half in three days; RECONSTRUCTED) so the war can turn, and are saved
every minute.

- **Newsnet terminals** (the base data's 14: Tatooine 6, Corellia 8): using
  one shows the planet's paper (gcw.stf `naboo_newsnet_name`,
  `corellia_newsnet_name`, `general_newsnet_name` elsewhere) with the
  headline for the state: even (`headline_<feed>_equal`) or the Rebellion
  winning or losing in four steps (`_rebel_winning_1` ... `_4`). The
  balance is (Rebel - Imperial) / (both + 1000); even under 0.1, then a
  step each 0.225 (RECONSTRUCTED).
- **Requisition prices** follow it: "Items on a planet you are losing now
  cost more" (Publish 14, 9 March 2005); by up to `factionWarPriceRise`
  (30%, RECONSTRUCTED; the 12 August 2003 notes' 30% went the other way,
  the bug Publish 14 fixed).
- Not yet: the 12 August 2003 notes' 15% more experience for the side
  winning (whether it lasted to Publish 14 is unknown), the recruiters
  telling the state, PvP kills and bases counting.

```
# The share of the war score kept each hour, and requisition's rise at the
# worst on a planet a side is losing (both reconstructed).
factionWarFadePerHour = 0.99
factionWarPriceRise = 0.3
```

## City garrisons

Publish 6, "The Imperial Crackdown" (11 February 2004): "The Empire will
be searching for members of the Rebel Alliance and anyone with contraband
throughout the galaxy"; "Imperials are now more prevalent in Cantinas";
"Stormtroopers will now occasionally enter cantinas to harass rebel
players". The guide (*An Empire Divided*, p. 382): "Depending on the town,
stormtroopers or Rebel NPCs will attack you based on your faction", and
towns lean to a side (Bestine Imperial, Anchorhead safe for Rebels).

The base data places the garrisons: 510 "crackdown" NPCs in the towns of
Tatooine, Naboo and Corellia, each on its side (Bestine's 32 Imperials,
Moenia's 31 Rebels, ...), but as townsfolk that couldn't fight. Migration
107 (`tools/reference/garrisons_sql.py`) makes each one outdoors a guard
post: an invisible lair at its spot holding one trooper, who stands his
post (no roaming), fights by the civil war's rules (attacks the other
side's covert and overt players who come within his weapon's reach; on
leave and neutral players are left alone) and is replaced 5 minutes after
dying (RECONSTRUCTED). The 3 indoors stay townsfolk for now.

- **Stats:** the Imperial troops are the 2004 guide's Crackdown rows
  (pp. 186-193: HAM 1500-14000, to-hit, damage, XP 30-45, weapons, Killer
  and Pack); its level, printed 1 for all (pre-CU players never saw
  levels), is kept. The guide has one Rebel, the Crackdown Rebel Commando;
  the other Rebel troopers (guardsman, soldier, liberator, sand rat ...)
  take the stats of the Imperial one of their rank, and the `_hard` kinds
  those of the plain one: RECONSTRUCTED, listed in the migration.
- **Standing a kill:** `creature_faction_points` (the trooper's HAM top
  over 100: a stormtrooper 88, a dark trooper 105; RECONSTRUCTED) in place
  of level times `factionPointsPerLevel`.

Still to come: the scans (a trooper cross-referencing an on-leave member
and turning them back into a combatant, `prose_covert_uncloak`; the
smugglers' contraband scans, `smuggler_scan_fail` / `_success`), patrols
and cantina visits, and the faction destroy missions against them.

## Faction missions

"Faction mission terminals give credits and faction points you can save to
join the Empire or Rebellion and purchase perks" (*An Empire Divided*,
p. 380). The mission terminals were told apart by the length of their
name, so an Imperial terminal offered nothing and a Rebel one scout recon
missions; they go by the name now. A terminal with no links of its own
(`mission_terminal_mission_types`, which the base data has for one
terminal) offers its kind's missions, from the client's `mission/` files
in `mission_types`:

- a general terminal: neutral deliveries, and on Tatooine (where destroy
  missions' lairs exist) neutral destroy missions;
- an Imperial or Rebel terminal: its side's deliveries
  (`mission_deliver_imperial_easy` ...), with the side's own giver; a
  member of the other side gets nothing from it. On completion it pays
  standing with that side as well as credits: easy 1, medium 2, hard 3
  times `factionMissionPoints` (25; reconstructed).

The faction destroy missions (`mission_destroy_imperial_military_*`, enemy
depots and outposts) wait for the sides' camps to be their targets.

## Training

"You can convert faction points into experience points in any desired
experience type to use it for military training in that area. Players can
then learn the skill from any standard skill trainer" (the 2004 guide,
p. 167). A covert or overt member (`not_member` for one on leave) picks
one of their own experience types (not the Jedi's or the Force's) from the
client's `faction_training` list, then the standing to spend; each point
of experience costs `factionTrainingCost` standing, and they must keep the
join minimum (`not_enough_standing_spend`). Migration 104.

## Faction standing from kills

Each player who damaged an Imperial or Rebel NPC that dies, and is still
near it, gains standing with the other side in proportion to their share of
the damage ("10% of the damage to an npc worth 100 faction points will only
receive 10 faction points", the swganh wiki's *NPC Factions*), and loses
`factionLossRatio` times that with the NPC's side. An NPC is worth its
level times `factionPointsPerLevel`. The wiki says the exact GCW amounts
are not known; its example is what these settings give. It is told
with the client's `base_player` messages (`prose_award_faction`,
`prose_lose_faction`). At the cap or the floor (`factionStandingMax`) the
client's `prose_max_faction` or `prose_min_faction` says so instead.
Neutrals earn it too: that is how a neutral reaches a side's join minimum. Standing is
`character_faction` (one row a faction, made with the character). The
CSR `/kill` deals no damage, so it earns nothing.

Not yet: going on leave (no recruiter option for it in the strings), the
faction shop, hirelings, training, selling intelligence, the shuttle
extraction, and the faction mission terminals: "faction mission terminals
give credits and faction points you can save to join the Empire or
Rebellion" (*An Empire Divided*, p. 380). Until they come, a neutral
reaches 200 by killing the other side's NPCs, or a test server sets
`factionJoinMinimum = 0`.

## Testing with the frog

The frog's "Currently testing" menu starts with faction standing entries:
Rebel or Imperial +100, +1000 and -100, and both back to 0. They go through
the same rules as a kill (the caps and the floor) and show the client's
messages.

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

## From the publish notes

The swganh wiki's publish notes (`PublishList`):

- Publish 13 (10 February 2005): smugglers buying faction points have no
  artificial cap, "their actual point cap", and "rising in rank raises the
  cap as normal": the cap on standing grows with rank. The client's
  `datatables/faction` holds only `rank.iff`, with no cap column: the caps
  were the server's. The rule is in the notes of 12 August 2003 (below). Also the option to show the faction
  rank over a character.
- 25 February 2005: "Upon cloning all players will be reset to on-leave
  status" (built, `factionCloneOnLeave`). The client's older
  `covert_respawn_*` strings (reset to combatant when cloning outside a
  friendly facility) are the rule it replaced.
- 26 February 2005: "Recruiters will be placed in all the stronghold
  cities"; "Removed /declare command" (the field declare; the client's
  command table has none), so status changes go through the recruiter.
- 13.1 (24 February 2005): TEFs redesigned; they "no longer make players
  vulnerable to PvP without declaring faction". The planetary GCW tracking
  begins.
- Publish 14 (9 March 2005): perk costs follow the planet's GCW standing
  (dearer where a side is losing); coverts may wear faction armour; base
  changes.
- 14.1 (24 March 2005): faction HQ terminals lose the donate-resource
  option.

## From the retail patch history

The retail patch notes up to December 2004, as collected in "SWG Retail
Complete Patch History" (eqsanctum.com, topic 322; copies of SOE's notes):

- 12 August 2003: "Faction point caps are now variable for your aligned
  faction. The amount of faction you can have is equal to the cost to reach
  your current rank times 10.1. This means at the rank of Colonel, which
  costs 6000 faction to achieve, you can have up to 66,000 faction points
  stored up." Built: `faction_ranks.standing_cap` (migration 103) is the
  rank's cost times 10.1 (Colonel 60,600; the note's 66,000 is 11 times),
  but never under 5000 (RECONSTRUCTED: recruit's 10 times 10.1 is under the
  200 a member keeps). A server tunes it there; 0 uses `factionStandingMax`.
  The same notes: the side winning the GCW gets 15% more experience, the
  losing side 30% off faction perks; static factional dungeons and the
  player HQs count towards control; attacking a factioned player gives a
  faction enemy flag.
- 31 October 2003: "Temporary enemy flags now only last 5 minutes"; a
  player with one may not enter player structures other than factional
  bases.
- 8 October 2003 (Publish 3): `/delegateFactionPoints`, its "conversion
  ratio is based on the delegating players rank" (`rank.iff`'s delegate
  ratios); recruiters warn that resigning loses factional items; faction
  missions from HQ terminals give 5% more faction points.
- Publish 11.2 (16 November 2004): "Overt players are now only forced
  covert when cloning" (then on leave, 25 February 2005, above).

## From the guides, for later

- **On leave** (2004 guide, p. 167): "While on leave, you do not act as a
  member of your faction, and you aren't identified as such in any way, but
  you retain all of your faction points. If you choose to rejoin your
  faction at any time, you may."
- **Quitting** (p. 167): at a recruiter; "you can't join the opposing
  faction until you earn enough faction points".
- **Perks** (pp. 166–167), bought from a recruiter with faction points:
  military titles (above); installations, placed only by Special Forces and
  firing on Special Forces enemies (minefield 250, turrets 1000–2000, HQs
  5000–40,000, S.F. HQs 7500–60,000); Imperial uniforms, 200 a piece,
  worn only while Special Forces; hired soldiers (Imperial: trooper 150 to
  AT-ST 13,500; Rebel: trooper 150 to 450); training (points into
  experience); furniture (banners); Special Forces weapons; armour
  (Imperial only); armorsmith schematics (Rebel assault, battle and marine;
  Imperial assault, scout and stormtrooper); a bye on smuggling searches.
  The guide's tables have each item's cost.
- **Species** (*An Empire Divided*, p. 381): the Empire "imposes a faction
  point-earning penalty to species other than human and Zabrak"; the
  Rebels take all species. The size of the penalty isn't given.
- **Healing** (p. 380): medics and doctors of one faction cannot heal
  members of the other.
- **Towns** (p. 382): many lean to a side (Bestine Imperial, Anchorhead
  safe for Rebels); depending on the town, its stormtroopers or Rebel NPCs
  attack an overt player of the other side.
- **Battlefields** (pp. 382–383): PvE and PvP ones around player-built
  installations, held by the side owning the building.
- **Publish 13.1 / 14** (the swganh wiki, *Declaring Faction status*
  PRE- and POST-Pub 13.1): before, the recruiter changes the status, overt
  at once and back to covert after "about %DI hours" (what is built here).
  After, the client's `gcw.stf` and `player_faction.stf` messages: going
  overt by a command, only as a combatant within 50 m of a friendly
  player-placed faction HQ, taking 5 minutes; going covert in 30 seconds;
  and no becoming a combatant in the field ("Go talk to a faction
  recruiter"). The Publish 14 client has `string/en/gcw.stf` with these
  messages, so they are the client's era. Its command table (ours, 773
  commands, matches it) has `declareOvert` (the HQ one,
  `player_faction.stf`) and `gcwStatus`, but no `/pvp`. The boxes are
  server-sent windows, so a server script opened them: the recruiter
  opens them here (`factionStatusBoxes`); an HQ's (`declareOvert`) waits
  for player bases. `/gcwStatus` is built: it gives the client's
  `gcw_status_info` (talk to a recruiter or read a newsnet terminal). The 30
  seconds can be had now with `factionCovertHours = 0.0083`.
- **Other factions** (the wiki's *NPC Factions*; *An Empire Divided*,
  p. 382): every NPC faction (CorSec, the Nightsisters, thugs...) has a
  standing on the same -5000 to 5000 scale, hidden from the player; Like
  3000 to 5000, Dislike -2999 to 2999, Hate -5000 to -3000. Aggressive NPCs
  attack unless they Like the player, others only if they Hate them; a kill
  costs 10 times the target's level with its faction and gives half that
  with its enemies. Imperial and Rebel are the two shown, and their NPCs
  attack enemy combatants whatever their standing.
- The client's `base_player` strings for what comes next: `prose_tef`
  (a temporary enemy flag), `prose_covert_uncloak` (a scan revealing a
  covert operative), `covert_respawn_outside` / `_unaligned` /
  `_unfriendly` (cloning outside a friendly facility resets an overt player
  to combatant), `must_be_declared`, `prose_coa_bonus`.

## Still to do

1. Recruiters: done (above), but for on leave and the faction services.
2. Faction points: earned for kills (above) and spent on ranks; still to
   come, the recruiters' goods and the guides' amounts.
3. TEF (a player who helps an overt player becomes attackable), PvP
   between overt players, death and the faction status.
4. City garrisons: the guide's Crackdown troops in the towns, patrolling
   and guarding, joining a fight on the side of a player in favour.
