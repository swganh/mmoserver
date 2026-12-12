# Sources for game content

Content (creatures, places, quests, the tutorial) is recreated from the
client's own files and from material published at the time. The leaked SOE
server source is never a source (`docs/SCRIPTING.md`, "Content sources").

## The client's files

Datatables and string files extracted from a pre-CU client (with an IFF/TRE
tool such as Sytner's IFF Editor) are the first source: they are what the
original game used. `tools/client/` reads them:

| Tool | What |
|---|---|
| `datatable.py <file.iff>` | prints a datatable as CSV |
| `stf.py <file.stf>` | prints a string file as `name<TAB>text` lines |
| `city_regions_sql.py <planet> <clientregion/planet.iff>` | writes a migration with the client's city areas (as `003_tatooine_city_areas.sql`) |
| `skills_compare.py <skill/skills.iff> [--sql]` | compares the client's skill table (Publish 14) with the database's skills; `--sql` writes the fix (as `008_skills_from_client.sql`) |
| `../reference/specials_vs_client.py <cmd_d.txt>` | compares the special moves table (An Empire Divided) with the client's command descriptions (`string/en/cmd_d.stf` through `stf.py`); the contradictions became migration 013 |
| `commands_compare.py <command/command_table.iff> [--sql]` | compares the client's command table (Publish 14) with `command_table`: default times, combat queue use; `--sql` writes the fix (as `009_commands_from_client.sql`) |
| `faction_ranks_sql.py <datatables/faction/rank.iff>` | writes the faction ranks table, each rank's promotion cost (as `099_faction_ranks.sql`); a server tunes the costs in the table |
| `loot_templates.py <object/tangible/loot folder>` | lists the client's loot templates with their name and description string ids, for `../reference/loot_sql.py` (as `110_loot.sql`) |
| `../reference/garrisons_sql.py` | writes the city garrisons (as `107_garrisons.sql`): the base data's Crackdown NPCs as guard posts, with the 2004 guide's stats (pp. 186-193) and the reconstructed Rebel ones |
| `tre.py list <client folder> [pattern]`, `tre.py extract <client folder> <pattern> <out folder>` | reads the client's `.tre` archives directly (the archive loaded last wins, by the `.cfg` search order); `--archives <list>` reads only the archives in a list file (in its order) or a client `.cfg` (by its searchTree priorities), e.g. `publish14_archives.txt`, the 50 archives of the Publish 14 client with Jump to Lightspeed; `extract` writes the matching files to a folder outside the repository, for the other tools |
| `jtl_inventory.py <client folder> [--archives <list>]` | lists the Jump to Lightspeed content in the client as Markdown: space zones, ship and component templates, schematics, datatables with row counts and columns, strings (for `docs/JTL.md`) |

The extracted files themselves are not committed: keep them with your
client. Generated data says which client file it came from.

## The guides

Printed strategy guides are the main reference for numbers and places. They
are copyrighted: **never commit the PDFs or copy their text or tables**. Use
the facts (a creature's level, where a quest giver stands) in our own form,
in the data and scripts, with a citation so others can check them.

| Guide | Era | Use it for | Don't use it for |
|---|---|---|---|
| Prima's Official Strategy Guide: *An Empire Divided* (2003, launch) | pre-CU, as the game shipped | combat rules, professions and skills, weapons, armour, creatures, the tutorial | later changes (publishes, the CU) |
| Prima Official Game Guide (2004, the original) | pre-CU, the era this server recreates | creatures, mechanics, skills, planets | post-2004 content |
| The Total Experience (Prima) | post-CU, includes Jump to Lightspeed | places, quests, theme parks, space | mechanics and numbers (changed by the CU and NGE) |

Sections of the 2004 guide (guide page numbers):

| Pages | Section |
|---|---|
| 40-48 | Combat |
| 118-159 | Planets and cities |
| 170-208 | Creatures |

In the PDF of the 2004 guide, the PDF page is the guide page + 1. In the PDF of
*An Empire Divided* (498 pages), the PDF page is the guide page + 3.

Sections of *An Empire Divided* (guide page numbers): New Player
Introduction 5-16, Combat 65-86, Professions 105-320 (Brawler 123,
Marksman 140), Planets 321-376 (Tatooine 324), PvP 377-386, Weapons table
388, Armor table 394, Creature tables 396-483.

## The swganh wiki

wiki.swganh.org, the SWGANH developers' wiki, compiled from the live game,
the guides and players' screenshots, is an approved source: patch notes,
places, and the NPC example pages (with their HAM, damage, armour). Cite
the page and its revision (`oldid`). Its stat pages rarely say which
publish they describe; say so where it matters.

## Transcribed reference data

`mmoserverdb/reference/` holds the guides' tables in our own columns, one
row per entry with its printed page, for migrations to take values from:
`prima_ed/` (An Empire Divided: weapons, armour, specials, a few
creatures) and `prima_2004/` (the 2004 guide's creature, droid and NPC
tables, read from the PDF by `tools/reference/prima2004_tables.py`), and
`swganh_wiki/` (the wiki's Tusken pages). Each
folder's README says what was transcribed and how it was checked.

## Citing

Cite the guide and the printed page next to the data it supports, e.g. in a
CSV column or a comment:

```
-- Prima 2004, p. 171
```

When two sources disagree, prefer the 2004 guide for anything pre-CU, and
say in the citation which one was used.
