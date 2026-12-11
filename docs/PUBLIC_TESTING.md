# Public testing

Thank you for helping test. This server recreates Star Wars Galaxies as it
was at Publish 14.1 (March 2005), the last publish before the Combat
Upgrade. It is a work in progress: things will be missing or wrong, and
finding them is the point. Official news and the bug threads are on the
forum; this page says what to try and how to report it.

## Connecting

You need a Publish 14 client (the last pre-CU client). Point its
`login.cfg` at the test server:

```
[ClientGame]
loginServerAddress0=<server address, from the forum>
loginServerPort0=44990
```

Accounts are given out on the forum (or made on the portal, when it is
open). The test server may be wiped or restarted at any time; nothing you
build or earn is kept for the real launch.

## The frog

Every test character can use the character builder terminal (the "frog")
to skip the grind: experience, professions, credits, items, buffs,
resources. Its first menu, **Currently testing**, holds what the current
test pass needs, including Rebel and Imperial faction standing.

Please use it: a report about a Master Rifleman's special attack is worth
more than a fortnight's grinding to get there.

## For staff (CSR accounts)

A CSR account's characters show GOD MODE: `/setGodMode 0` turns it off
(you then take damage and NPCs attack you as anyone else), `/setGodMode 1`
on again, and `/setGodMode` alone says the current level. In god mode you
take no damage and NPCs leave you alone unless you attack them. The admin
commands (`/kill` ...) need the account's in-game CSR flag (the portal's
CSR setting, not its staff permissions), a fresh login, and the client's
admin switch in its `.cfg` (`[ClientGame] 0fd345d9=true`, which also shows
object IDs in names): without it the client answers "No such mood or chat
type" to every admin command.

## What to test

The headline items for this pass. Each comes with what should happen; if
something else happens, that is a report.

### The civil war

The full rules are in `docs/FACTIONS.md`.

- **Joining:** you need 200 standing with a side (the frog gives it), then
  talk to one of its recruiters. Below 200 they turn you away.
- **Declaring:** at your recruiter, declare. Type YES in the box. You
  become Special Forces after 5 minutes. Going back to covert is the same,
  with 30 seconds.
- **Who attacks whom:**
  - The other side's NPCs attack a covert or overt member on sight.
  - Two players can fight only if both are Special Forces on opposing
    sides, or in a duel.
  - A medic can't heal a member of the other side.
- **Standing:** killing the other side's NPCs gives you standing with
  your side, shared by damage done. It also takes half as much again from
  the side you killed. Your standing has a cap that rises with your rank.
- **Promotions:** for Special Forces only, bought from your recruiter with
  standing.
- **Cloning** puts a member on leave. **Resigning** at a recruiter makes
  you neutral again.
- `/gcwStatus` tells you where to find the war's status.
- **A battle to visit:** the Imperial vs Gungan battle on Naboo, at
  4825, -3820.

### Creatures and the world

- **Lairs:** they should never sit in water. Creatures shouldn't wade into
  lakes or swamps on their own; one chasing you may follow. A destroyed
  lair comes back after a few minutes, not straight away.
- **Behaviour:** creatures wander, pack animals help each other, and
  aggressive ones attack on sight.
- **Attack sounds:** a creature plays its own attack and you hear it
  (a womp rat's bite). Tell us any creature that attacks in silence (the
  krayt dragon is known).
- **Line of sight:** a creature or NPC can't hit you while a hill, a dune,
  a building or a city's walls, pillars and archways are between you; it
  comes on until it can see you. Archways and doorways can be shot through.
- **Pathfinding (new):** a creature or NPC chasing you goes round buildings
  and walls, out of recesses and courtyards, rather than through them. It
  follows you into a building by its door, room to room over the floor
  (round the bar, the booths and the walls) and out again. One that loses
  you beyond its leash gives up after a few seconds and walks home, out by
  the door if it is indoors. Report one that walks through a wall, gets
  stuck, or shoots you through one: where you both were (`/loc`), the
  building or wall, and what it did.
- **City life (new):** astromech, power and repair droids wander about near
  their spots, indoors and out. The old marching troopers round Bestine are
  gone.

### Corpses and loot

- **Looting:** killed creatures and NPCs carry credits and sometimes items:
  humanoids drop odds and ends, krayt dragons rarer things. Open the corpse
  and drag an item into your inventory, or use Loot All.
- **Harvesting:** only a creature with meat, hide or bone offers Harvest,
  and only once.
- **A looted corpse** goes away soon after it's empty.

### Camps

- **The basic and improved camps** should look as they did: a fire among
  the camp's pieces, chairs you can sit in (you sit in the chair, facing
  the fire), and a control panel by the tent with Status (and Disband for
  its owner).
- **The larger camps** (the Ranger kits) have their tents and furniture,
  but where their fire, chairs and panel stood is our best guess. If you
  remember them, stand where a piece should be, `/loc`, and post it with a
  screenshot: that is how the basic camp was put right.

### Entertainers and gatherers

- **A musician hears their own music** while playing, as do listeners.
- **Sampling** at low concentration sometimes gives nothing; tell us if it
  feels wrong against how live was. Sampling into a full container fills
  it to the brim.

### Combat

- **Incapacitation:** the first incap in 10 minutes lasts 30 s, the
  second 60 s, and the third kills.
- **Area and cone specials** hit everything in their reach.
- **Combat ends** when your last opponent dies; you shouldn't need
  `/peace`.

### Anything else

Play your profession and report what's wrong: crafting, entertaining,
scouting, medicine, missions, travel. `docs/KNOWN_ISSUES.md` lists what is
already known, so check there first.

## Reporting a bug

Post on the forum's bug board, one report per problem, with:

1. **What happened**, and **what you expected** (the guide's word, or how
   you remember live, is welcome).
2. **Where:** the planet and your position. Type `/loc`, or read it under
   the radar.
3. **When:** the time, so the server's logs can be matched.
4. **The build:** the "Running build ..." line in your chat window when you
   log in.
5. A screenshot if it shows the problem. A short video helps for movement
   or combat.
6. Whether it happens again: what you did, step by step.

A crash or a disconnect is always worth reporting, even with nothing else
to go on: the time is enough to find it in the logs.
