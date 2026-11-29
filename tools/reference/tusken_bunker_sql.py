#!/usr/bin/env python3
"""Writes migration 087: Tuskens in the Tusken bunker on Tatooine.

    python3 tools/reference/tusken_bunker_sql.py > mmoserverdb/migrations/087_tusken_bunker.sql

The bunker (building 4235596 at -1474, -175; cells 4235597-4235606 = r1-r10)
had the Tusken King and five elite guards in its last room (the swganh
wiki's elite guard page). Spots marked in game with the CSR frog's Mark
Spawn Spot (November 2026), tools/reference/tusken_bunker_rooms.csv: the
courtyard outside (a raider and a sniper at their own height), two Tuskens
at each spot inside graded by depth as in Fort Tusken (fort_tusken_sql.py
--rooms, whose groups 6201-6204 this uses), and the King's room r10: one
lair in waves of one, the King at the deepest spot (#30) and an elite
guard at each of the others and beside him (lair_slot_positions), all
back together 5 minutes after the last falls. Reconstructed, and data to
tune: who stands where, and how many.
"""

import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures_sql import REF, sql_str  # noqa: E402
from fort_tusken_sql import NPC_FIRST, LAIR_OBJECT, CYCLE_MS, ROOM_GROUP_FIRST  # noqa: E402

SPAWN = 801            # Tatooine's whole-map spawn area (087 was written with 809,
                       # Talus's, by mistake; 088 moved its lairs here)
LAIR_FIRST = 6301
KING_GROUP = 6306
KING_GROUP_ROW = 1401
ATTR_FIRST = 83001     # 16 per lair


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "tusken_bunker_rooms.csv"), newline="") as f:
        marks = list(csv.DictReader(f))
    with open(os.path.join(REF, "swganh_wiki", "tuskens.csv"), newline="") as f:
        wiki_ids = {r["key"]: NPC_FIRST + n for n, r in enumerate(csv.DictReader(f))}
    king = "(SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < %d AND stf_variable_id = 'tusken_king')" % NPC_FIRST

    out = sys.stdout
    out.write(__doc__.split("\n\n", 2)[2].replace("\n", "\n-- ").join(["-- ", "\n"]))
    out.write("-- Written by tools/reference/tusken_bunker_sql.py; edit that, not this.\n--\n")
    for m in marks:
        out.write("--   #%-3s %-14s cell %-8s %8s %6s %7s  %s\n" % (m["mark"], m["room"], m["cell"], m["x"], m["y"], m["z"],
                                                              "King's room" if m["tier"] == "king" else "tier %s, %s" % (m["tier"], m["size"])))
    out.write("--\n\nSET FOREIGN_KEY_CHECKS = 0;\n\n")
    out.write("INSERT IGNORE INTO swganh.attributes (name, internal, attribute_internal_description)\n"
              "  VALUES ('lair_slot_positions', 1, 'A lair''s spots for its wave slots, x,y,z;x,y,z in its own coordinates');\n\n")
    out.write("-- The King's room: an elite guard, then the King (its leader, lair_wave_boss).\n")
    out.write("INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)\n"
              "  SELECT %d, %d, %d\n  UNION ALL SELECT %d, %d, %s;\n\n" % (
                  KING_GROUP_ROW, KING_GROUP, wiki_ids["tusken_elite_guard"], KING_GROUP_ROW + 1, KING_GROUP, king))

    templates, lairs, attrs = [], [], []
    king_spots = [m for m in marks if m["tier"] == "king"]
    n = 0
    for m in marks:
        if m["tier"] == "king" and m["size"] == "0":
            continue      # a guard's spot: a slot of the King's lair
        lair_id = LAIR_FIRST + n
        attr_id = ATTR_FIRST + 16 * n
        n += 1
        if m["tier"] == "king":
            group, size = KING_GROUP, len(king_spots) + 1
        else:
            group, size = ROOM_GROUP_FIRST + int(m["tier"]) - 1, int(m["size"])
        templates.append("(%d, %s, 'global_outlaw_neutral_none', 'lair_n', '', '')" % (lair_id, sql_str(LAIR_OBJECT)))
        lairs.append("  (%d, %d, 9, 1, %d, %d, 1, %s, %s, %s, %s, %s)" % (lair_id, SPAWN, lair_id, group, m["x"], m["y"], m["z"], m["oY"], m["oW"]))
        values = [("lair_cell", m["cell"]) if m["cell"] != "0" else ("lair_keep_height", 1),
                  ("lair_fix_position", 1), ("lair_invisible", 1), ("lair_wave_size", size), ("lair_passive_waves", 3),
                  ("lair_respawn_delay", CYCLE_MS), ("lair_creatures_max_spawn_distance", 0),
                  ("lair_creatures_respawn_delay", 60000 if m["tier"] != "king" else 3000),
                  ("creature_xp", 0), ("creature_health", 1000), ("creature_strength", 1000), ("creature_constitution", 1000)]
        if m["tier"] == "king":
            # Slot 0 the King at this spot; then a guard at each of the others,
            # and the last beside the King.
            spots = ["%s,%s,%s" % (m["x"], m["y"], m["z"])]
            spots += ["%s,%s,%s" % (g["x"], g["y"], g["z"]) for g in king_spots if g is not m]
            spots.append("%.1f,%s,%.1f" % (float(m["x"]) + 1.5, m["y"], float(m["z"]) - 1.0))
            values += [("lair_wave_stages", "2"), ("lair_wave_boss", 1), ("lair_wave_delay", 30000),
                       ("lair_slot_positions", ";".join(spots))]
        for a, v in values:
            attrs.append((attr_id, lair_id, a, v))
            attr_id += 1

    out.write("INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)\n  VALUES ")
    out.write(",\n         ".join(templates) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.lairs\n"
              "  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)\n  VALUES\n")
    out.write(",\n".join(lairs) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)\n"
              "  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (\n")
    out.write("\n    UNION ALL ".join("    SELECT %d AS id, %d AS lair_id, %s AS name, %s AS value" % (i, l, sql_str(a), sql_str(v)) if k == 0 else
                                     "SELECT %d, %d, %s, %s" % (i, l, sql_str(a), sql_str(v)) for k, (i, l, a, v) in enumerate(attrs)))
    out.write("\n  ) v JOIN swganh.attributes a ON a.name = v.name;\n\n")
    out.write("SET FOREIGN_KEY_CHECKS = 1;\n")


# Around the bunker: wandering Tuskens placed at random in a square around
# it (as the points of interest's lairs, migration 073), the low rooms' mix.
OUTSIDE_SPAWN = 926
OUTSIDE_HALF = 100
OUTSIDE_LAIR = 6311
OUTSIDE_LAIRS = 3
OUTSIDE_ATTR_FIRST = 83201


def outside():
    """Migration 089, Tuskens around the bunker:

    python3 tools/reference/tusken_bunker_sql.py --outside > mmoserverdb/migrations/089_tusken_bunker_outside.sql
    """
    out = sys.stdout
    out.write("""\
-- Tuskens around the Tusken bunker (docs/SPAWNS.md): its courtyard's pair
-- (087) looked sparse from outside. %d wandering groups of three, the
-- bunker's low rooms' mix (commoners, raiders and snipers, group %d), placed
-- at random in a %d m square centred on the bunker (spawn area %d) as the
-- points of interest's lairs are (073: lair_at_poi). Reconstructed, and data
-- to tune: how many, and who. Written by tools/reference/tusken_bunker_sql.py
-- --outside; edit that, not this.

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.spawns (id, spawn_x, spawn_z, spawn_width, spawn_length, spawn_planet, spawn_density)
  SELECT %d, x - %d, z - %d, %d, %d, 8, 1 FROM swganh.buildings WHERE id = 4235596;

""" % (OUTSIDE_LAIRS, ROOM_GROUP_FIRST, 2 * OUTSIDE_HALF, OUTSIDE_SPAWN, OUTSIDE_SPAWN, OUTSIDE_HALF, OUTSIDE_HALF, 2 * OUTSIDE_HALF, 2 * OUTSIDE_HALF))
    out.write("INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)\n"
              "  VALUES (%d, %s, 'global_outlaw_neutral_none', 'lair_n', '', '');\n\n" % (OUTSIDE_LAIR, sql_str(LAIR_OBJECT)))
    out.write("INSERT IGNORE INTO swganh.lairs\n"
              "  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)\n"
              "  VALUES (%d, %d, 9, 1, %d, %d, %d, 0, 0, 0, 1, 0);\n\n" % (OUTSIDE_LAIR, OUTSIDE_SPAWN, OUTSIDE_LAIR, ROOM_GROUP_FIRST, OUTSIDE_LAIRS))
    attrs = [("lair_fix_position", 0), ("lair_at_poi", 1), ("lair_invisible", 1),
             ("lair_wave_size", 3), ("lair_passive_waves", 3),
             ("lair_respawn_delay", CYCLE_MS), ("lair_creatures_max_spawn_distance", 15),
             ("lair_creatures_respawn_delay", 60000), ("creature_xp", 0),
             ("creature_health", 1000), ("creature_strength", 1000), ("creature_constitution", 1000)]
    out.write("INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)\n"
              "  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (\n")
    out.write("\n    UNION ALL ".join("    SELECT %d AS id, %d AS lair_id, %s AS name, %s AS value" % (OUTSIDE_ATTR_FIRST + k, OUTSIDE_LAIR, sql_str(a), sql_str(v)) if k == 0 else
                                     "SELECT %d, %d, %s, %s" % (OUTSIDE_ATTR_FIRST + k, OUTSIDE_LAIR, sql_str(a), sql_str(v)) for k, (a, v) in enumerate(attrs)))
    out.write("\n  ) v JOIN swganh.attributes a ON a.name = v.name;\n\n")
    out.write("SET FOREIGN_KEY_CHECKS = 1;\n")


if __name__ == "__main__":
    if "--outside" in sys.argv[1:]:
        outside()
    else:
        main()
