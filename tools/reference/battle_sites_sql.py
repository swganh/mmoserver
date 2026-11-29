#!/usr/bin/env python3
"""Writes migration 091: the battle sites, NPCs fighting each other.

    python3 tools/reference/battle_sites_sql.py > mmoserverdb/migrations/091_battle_sites.sql

The battle sites are in the base data's map regions (planet_regions, from
the client's region files): "TuskenVsJawaBattle" on Tatooine, "Night Sister
vs Mountain Clan battlefield" on Dathomir, and others whose sides have no
templates yet (Imperial vs Gungan on Naboo; Imperial vs Rebel and Corsec vs
Flail on Talus; Poacher vs Creature on Rori). Each side gets half the
battlefield (its own spawn area, west or east of the centre) and lairs
whose creatures attack the other side on sight (lair_enemies: the other
side's social group); both sides replace their dead, so the battle goes on
while players are near (creatures sleep when none are). Who fights is the
place's people, from the templates already made; how many, and the mix,
are reconstructed: data to tune.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures_sql import sql_str  # noqa: E402
from planet_lairs_sql import PLANETS  # noqa: E402

# planet, region, half-size of the battlefield (m), then for each side
# (west, east): its social group, and (lairs, [name keys]) mixes.
BATTLES = [
    ("tatooine", "TuskenVsJawaBattle", 150, [
        ("Tusken Raider", [(3, ["tusken_raider", "tusken_sniper", "tusken_commoner", "tusken_captain"])]),
        ("Jawa", [(4, ["jawa", "jawa_henchman", "jawa_smuggler", "jawa_thief", "jawa_engineer", "jawa_healer"]),
                  (1, ["jawa_leader", "jawa_warlord"])]),
    ]),
    ("dathomir", "Night Sister vs Mountain Clan battlefield", 200, [
        ("Nightsister", [(3, ["nightsister_sentry", "nightsister_initiate", "nightsister_ranger", "nightsister_stalker"]),
                         (1, ["nightsister_rancor_tamer", "nightsister_rancor"])]),
        ("Singing Mountain clan", [(3, ["singing_mountain_clan_sentry", "singing_mtn_clan_initiate", "singing_mtn_clan_scout",
                                        "singing_mtn_clan_huntress"]),
                                   (1, ["singing_mtn_clan_rancor_tamer", "singing_mountain_clan_rancor", "singing_mtn_clan_dragoon"])]),
    ]),
]

LAIR_OBJECT = "object/tangible/lair/base/shared_objective_banner_generic_1.iff"  # never shown: invisible
SPAWN_FIRST = 927
LAIR_FIRST = 6401
GROUP_ROW_FIRST = 1501
ATTR_FIRST = 84001
WAVE_SIZE = 4


def main():
    out = sys.stdout
    out.write(__doc__.split("\n\n", 1)[1].replace("\n", "\n-- ").join(["-- ", "\n"]))
    out.write("-- Written by tools/reference/battle_sites_sql.py; edit that, not this.\n--\n")
    spawn_id, lair_id, row, attr_id = SPAWN_FIRST, LAIR_FIRST, GROUP_ROW_FIRST, ATTR_FIRST
    spawns, templates, groups, lairs, attrs = [], [], [], [], []
    for planet, region, half, sides in BATTLES:
        location, planet_id, _ = PLANETS[planet]
        out.write("--   %s, %s (%d m):\n" % (location, region, 2 * half))
        names = [social for social, _ in sides]
        for k, (social, mixes) in enumerate(sides):
            enemy = names[1 - k]
            out.write("--     %-4s %-22s %s; against %s\n" % ("west" if k == 0 else "east", social, "; ".join(
                "%d x %s" % (n, ", ".join(keys)) for n, keys in mixes), enemy))
            # This side's half of the battlefield: west (k 0) or east (k 1).
            spawns.append("SELECT %d, x - %d + %d, z - %d, %d, %d, %d, 1 FROM swganh.planet_regions"
                          " WHERE planet_id = %d AND region_name = %s" % (
                              spawn_id, half, k * half, half, half, 2 * half, planet_id, planet_id, sql_str(region)))
            for count, keys in mixes:
                templates.append("(%d, %s, 'global_outlaw_neutral_none', 'lair_n', '', '')" % (lair_id, sql_str(LAIR_OBJECT)))
                for key in keys:
                    groups.append("SELECT %d, %d, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8"
                                  " AND id >= 3001 AND id < 12001 AND stf_variable_id = %s)" % (row, lair_id, sql_str(key)))
                    row += 1
                lairs.append("  (%d, %d, 9, 1, %d, %d, %d, 0, 0, 0, 1, 0)" % (lair_id, spawn_id, lair_id, lair_id, count))
                for a, v in (("lair_fix_position", 0), ("lair_at_poi", 1), ("lair_invisible", 1),
                             ("lair_enemies", enemy), ("lair_wave_size", WAVE_SIZE), ("lair_passive_waves", 3),
                             ("lair_respawn_delay", 300000), ("lair_creatures_max_spawn_distance", 20),
                             ("lair_creatures_respawn_delay", 60000), ("creature_xp", 0),
                             ("creature_health", 1000), ("creature_strength", 1000), ("creature_constitution", 1000)):
                    attrs.append((attr_id, lair_id, a, v))
                    attr_id += 1
                lair_id += 1
            spawn_id += 1
    out.write("--\n\nSET FOREIGN_KEY_CHECKS = 0;\n\n")
    out.write("INSERT IGNORE INTO swganh.attributes (name, internal, attribute_internal_description)\n"
              "  VALUES ('lair_enemies', 1, 'A battle: the social groups its creatures attack on sight, separated by commas');\n\n")
    out.write("-- Each side's half of its battlefield.\n")
    out.write("INSERT IGNORE INTO swganh.spawns (id, spawn_x, spawn_z, spawn_width, spawn_length, spawn_planet, spawn_density)\n  ")
    out.write("\n  UNION ALL ".join(spawns) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)\n  VALUES ")
    out.write(",\n         ".join(templates) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)\n  ")
    out.write("\n  UNION ALL ".join(groups) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.lairs\n"
              "  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)\n  VALUES\n")
    out.write(",\n".join(lairs) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)\n"
              "  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (\n")
    out.write("\n    UNION ALL ".join("    SELECT %d AS id, %d AS lair_id, %s AS name, %s AS value" % (i, l, sql_str(a), sql_str(v)) if n == 0 else
                                     "SELECT %d, %d, %s, %s" % (i, l, sql_str(a), sql_str(v)) for n, (i, l, a, v) in enumerate(attrs)))
    out.write("\n  ) v JOIN swganh.attributes a ON a.name = v.name;\n\n")
    out.write("SET FOREIGN_KEY_CHECKS = 1;\n")


if __name__ == "__main__":
    main()
