#!/usr/bin/env python3
"""Writes migration 107: the city garrisons, the Imperial Crackdown's troops.

    python3 tools/reference/garrisons_sql.py > mmoserverdb/migrations/107_garrisons.sql

The base data places 510 "crackdown" NPCs in the towns of Tatooine, Naboo
and Corellia (persistent_npcs, stf keys crackdown_*), each on its side, but
as townsfolk (family 2) that can't fight. Each one outdoors becomes a guard
post: an invisible lair at its spot (lair_fix_position) holding one trooper
of a fighting template of its kind, replaced after it dies; the townsfolk
row is removed. The few indoors stay as they are.

Publish 6 (11 February 2004, "Imperial Crackdown"): "The Empire will be
searching for members of the Rebel Alliance and anyone with contraband
throughout the galaxy"; the client's faction_recruiter on_leave_complete:
"enemy crackdown troops can expose you". The troops fight by the civil
war's rules (docs/FACTIONS.md): a side's NPCs attack the other side's
covert and overt players.

Templates: the Imperial troops are the 2004 guide's Crackdown rows
(prima_2004/creatures.csv, pp. 186-193), whose level is printed 1 (pre-CU
players never saw levels) and kept so. The guide has one Rebel, the
Crackdown Rebel Commando; every other Rebel trooper takes the stats of the
Imperial one of its rank (REBEL_AS, RECONSTRUCTED), and a key's _hard
variant those of the plain one (RECONSTRUCTED). The standing a kill pays
is creature_faction_points, the HAM's top over 100 (RECONSTRUCTED: the
civil patrol, levels 6-10, pays about its level). Weapons for the guide's
sets no camp had (GARRISON_WEAPONS) and the respawn time are reconstructed
too.
"""

import collections
import csv
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures_sql import REF, sql_str, stat_rows, stats_2004  # noqa: E402
from npc_camps_sql import WEAPON_SETS, reach  # noqa: E402

SCRIPTS = os.path.join(REF, "..", "swganh", "scripts")

# The guide's names where they aren't "Crackdown <Words>" of the key.
GUIDE_NAME = {
    "crackdown_dark_trooper": "Crackdown Dark Trooper (android)",
    "crackdown_elite_dark_trooper": "Crackdown Elite Dk. Troop. (android)",
    "crackdown_stormtrooper_bombardier": "Crackd. Stormtrooper Bombardier",
    "crackdown_stormtrooper_squad_leader": "Crackd. Stormtrooper Squad Leader",
    "crackdown_imperial_warrant_officer_ii": "Crackdown Imperial Warrant Officer",
}
# RECONSTRUCTED: each Rebel garrison trooper as the Imperial one of its rank.
REBEL_AS = {
    "crackdown_rebel_recruit": "crackdown_specialist_noncom",
    "crackdown_rebel_cadet": "crackdown_imperial_noncom",
    "crackdown_rebel_guardsman": "crackdown_command_security_guard",
    "crackdown_rebel_command_security_guard": "crackdown_command_security_guard",
    "crackdown_rebel_comm_operator": "crackdown_comm_operator",
    "crackdown_rebel_corporal": "crackdown_imperial_corporal",
    "crackdown_rebel_sergeant": "crackdown_imperial_sergeant",
    "crackdown_rebel_master_sergeant": "crackdown_imperial_master_sergeant",
    "crackdown_rebel_warrant_officer_ii": "crackdown_imperial_warrant_officer_ii",
    "crackdown_rebel_first_lieutenant": "crackdown_imperial_first_lieutenant",
    "crackdown_rebel_army_captain": "crackdown_imperial_army_captain",
    "crackdown_rebel_guard_captain": "crackdown_imperial_army_captain",
    "crackdown_rebel_colonel": "crackdown_imperial_colonel",
    "crackdown_rebel_command": "crackdown_imperial_colonel",
    "crackdown_rebel_medic": "crackdown_imperial_medic",
    "crackdown_rebel_sharpshooter": "crackdown_imperial_sharpshooter",
    "crackdown_rebel_soldier": "crackdown_stormtrooper",
    "crackdown_rebel_rifleman": "crackdown_stormtrooper_rifleman",
    "crackdown_rebel_squad_leader": "crackdown_stormtrooper_squad_leader",
    "crackdown_rebel_grenadier": "crackdown_stormtrooper_bombardier",
    "crackdown_rebel_heavy_trooper": "crackdown_stormtrooper_bombardier",
    "crackdown_rebel_elite_heavy_trooper": "crackdown_storm_commando",
    "crackdown_rebel_liberator": "crackdown_storm_commando",
    "crackdown_rebel_elite_sand_rat": "crackdown_elite_sand_trooper",
}
# RECONSTRUCTED: one client weapon for each of the guide's sets no camp had.
GARRISON_WEAPONS = {
    "Stormtrooper weapons": "object/weapon/ranged/carbine/shared_carbine_e11.iff",
    "Stormtrooper rifleman": "object/weapon/ranged/rifle/shared_rifle_e11.iff",
    "Stormtrooper sniper": "object/weapon/ranged/rifle/shared_rifle_e11.iff",
    "Stormtrooper bombardier": "object/weapon/ranged/carbine/shared_carbine_e11.iff",
    "Imperial weapons (light)": "object/weapon/ranged/pistol/shared_pistol_scout_blaster.iff",
    "Imperial weapons (hard)": "object/weapon/ranged/rifle/shared_rifle_e11.iff",
}
# The Rebels' weapons, by the Imperial set their stats come from.
REBEL_WEAPON = {
    "light": "object/weapon/ranged/pistol/shared_pistol_dl44.iff",
    "medium": "object/weapon/ranged/carbine/shared_carbine_dh17.iff",
    "hard": "object/weapon/ranged/rifle/shared_rifle_t21.iff",
}

PLANET_SPAWN = {8: 937, 5: 938, 0: 939}  # a spawns row a planet (lairs need one)
NPC_FIRST = 12201
LAIR_TEMPLATE = 7000
LAIR_FIRST = 7001
GROUP_FIRST = 7001       # creature_groups.creature_group_id, one a kind
GROUP_ROW_FIRST = 3101   # creature_groups.id
ATTR_FIRST = 90001
POST_RESPAWN_MS = 300000  # RECONSTRUCTED: a dead trooper's replacement


def posts():
    """The outdoor garrison NPCs: (id, key, model, x, y, z, planet), and
    every crackdown NPC's id (for the attributes)."""
    text = open(os.path.join(SCRIPTS, "persistent_npcs.sql")).read()
    row = re.compile(r"\((\d+),(\d+),(\d+),'([^']*)',(?:'[^']*'|NULL),(?:'[^']*'|NULL),\d+,\d+,\d+,\d+,(\d+),"
                     r"[-\d.]+,[-\d.]+,[-\d.]+,[-\d.]+,([-\d.]+),([-\d.]+),([-\d.]+),(\d+),'(crackdown_[a-z0-9_]+)'")
    out = []
    for m in row.finditer(text):
        npc_id, parent, _, model, _, x, y, z, planet, key = m.groups()
        if parent != "0":
            continue
        out.append((int(npc_id), key, model, float(x), float(y), float(z), int(planet)))
    return out


def guide_rows():
    with open(os.path.join(REF, "prima_2004", "creatures.csv"), newline="") as f:
        return {r["name"]: r for r in csv.DictReader(f)}


def guide_name(key):
    base = key[:-5] if key.endswith("_hard") else key
    if base in GUIDE_NAME:
        return GUIDE_NAME[base]
    words = base[len("crackdown_"):].split("_")
    return "Crackdown " + " ".join(w.capitalize() for w in words)


def template(key, table):
    """(guide row, weapon, faction, source note) for a garrison kind."""
    base = key[:-5] if key.endswith("_hard") else key
    rebel = base.startswith("crackdown_rebel_")
    source = "2004 guide"
    if rebel and base != "crackdown_rebel_commando":
        base = REBEL_AS[base]
        source = "RECONSTRUCTED: as %s" % base
    row = table[guide_name(base)]
    weapons = row["weapons"]
    if rebel:
        level = "hard" if "hard" in weapons or "Stormtrooper" in weapons else ("medium" if "medium" in weapons else "light")
        weapon = WEAPON_SETS.get(weapons) if weapons.startswith("Rebel") else REBEL_WEAPON[level]
    else:
        weapon = WEAPON_SETS.get(weapons) or GARRISON_WEAPONS[weapons]
    if key.endswith("_hard"):
        source += "; _hard as the plain one (RECONSTRUCTED)"
    return row, weapon, 2 if rebel else 3, source


def main():
    table = guide_rows()
    all_posts = posts()
    kinds = collections.OrderedDict()
    models = collections.defaultdict(collections.Counter)
    for p in all_posts:
        kinds.setdefault(p[1], None)
        models[p[1]][p[2]] += 1
    out = sys.stdout
    out.write("-- The city garrisons (docs/FACTIONS.md). Written by\n"
              "-- tools/reference/garrisons_sql.py; edit that, not this. See its notes for\n"
              "-- the sources and what is reconstructed.\n\n"
              "SET FOREIGN_KEY_CHECKS = 0;\n\n")
    out.write("INSERT IGNORE INTO swganh.attributes (name, internal, attribute_internal_description)\n"
              "  VALUES ('creature_faction_points', 1, 'Faction standing a kill pays, instead of its level');\n\n")

    ids, npc_rows, stats, notes = {}, [], [], []
    for n, key in enumerate(kinds):
        npc_id = NPC_FIRST + n
        ids[key] = npc_id
        row, weapon, faction, source = template(key, table)
        ham, values = stats_2004(row)
        for k in ("res_meat", "creature_meat_qty", "res_hide", "creature_hide_qty",
                  "res_bone", "creature_bone_qty", "creature_milk"):
            values.pop(k, None)
        values["creature_social_group"] = "Rebel" if faction == 2 else "Imperial"
        values.update({"tamable": 0, "creature_weapon": weapon, "creature_humanoid": 1,
                       "creature_damage_max_range": reach(weapon), "creature_is_roaming": 0,
                       "creature_faction_points": max(1, int(row["ham_max"]) // 100)})
        model = models[key].most_common(1)[0][0]
        npc_rows.append("  (%d, 8, 1, 1, %s, %s, 'mob/creature_names', %s, %d, 0, 0, 0, 1)" % (
            npc_id, sql_str(model), sql_str(key), int(row["level"]), faction))
        stats.extend(stat_rows(npc_id, ham, values))
        notes.append("--   %-48s %-6s %s" % (key, "Rebel" if faction == 2 else "Imp.", source))

    out.write("-- The kinds (%d):\n%s\n\n" % (len(kinds), "\n".join(notes)))
    out.write("INSERT IGNORE INTO swganh.non_persistent_npcs\n"
              "  (id, family, species_id, loot_group_id, type, stf_variable_id, stf_file_id, level, faction, posture, moodID, state, scale)\n"
              "  VALUES\n" + ",\n".join(npc_rows) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.non_persistent_npc_attributes (npc_id, attribute_id, value, `order`)\n"
              "  SELECT v.npc_id, a.id, v.value, 0 FROM (\n")
    out.write("\n    UNION ALL ".join(("    SELECT %d AS npc_id, %s AS name, %s AS value" if i == 0 else "SELECT %d, %s, %s")
                                     % (nid, sql_str(a), sql_str(v)) for i, (nid, a, v) in enumerate(stats)))
    out.write("\n  ) v JOIN swganh.attributes a ON a.name = v.name;\n\n")

    # A spawns row a planet, the lair template, a creature group a kind.
    out.write("INSERT IGNORE INTO swganh.spawns (id, spawn_x, spawn_z, spawn_width, spawn_length, spawn_planet, spawn_density)\n  VALUES ")
    out.write(", ".join("(%d, 0, 0, 1, 1, %d, 1)" % (s, p) for p, s in sorted(PLANET_SPAWN.items())) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)\n"
              "  VALUES (%d, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');\n\n"
              % LAIR_TEMPLATE)
    groups = {key: GROUP_FIRST + n for n, key in enumerate(kinds)}
    out.write("INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id) VALUES\n")
    out.write(",\n".join("  (%d, %d, %d)" % (GROUP_ROW_FIRST + n, groups[key], ids[key]) for n, key in enumerate(kinds)) + ";\n\n")

    lairs, attrs = [], []
    for n, (npc_id, key, _, x, y, z, planet) in enumerate(all_posts):
        lair_id = LAIR_FIRST + n
        # The lair itself neutral, as the battle sites': the trooper's side
        # is its template's.
        lairs.append("  (%d, %d, 9, 1, %d, %d, 1, %.2f, %.2f, %.2f, 1, 0)" % (
            lair_id, PLANET_SPAWN[planet], LAIR_TEMPLATE, groups[key], x, y, z))
        for a, v in (("lair_fix_position", 1), ("lair_at_poi", 1), ("lair_invisible", 1), ("lair_wave_size", 1),
                     ("lair_passive_waves", 1), ("lair_respawn_delay", POST_RESPAWN_MS),
                     ("lair_creatures_max_spawn_distance", 0), ("lair_creatures_respawn_delay", POST_RESPAWN_MS),
                     ("creature_xp", 0), ("creature_health", 1000), ("creature_strength", 1000),
                     ("creature_constitution", 1000)):
            attrs.append((lair_id, a, v))
    out.write("-- A guard post a garrison NPC outdoors (%d), at its spot.\n" % len(all_posts))
    out.write("INSERT IGNORE INTO swganh.lairs\n"
              "  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)\n"
              "  VALUES\n" + ",\n".join(lairs) + ";\n\n")
    out.write("INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)\n"
              "  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (\n")
    out.write("\n    UNION ALL ".join(("    SELECT %d AS id, %d AS lair_id, %s AS name, %s AS value" if i == 0 else "SELECT %d, %d, %s, %s")
                                     % (ATTR_FIRST + i, lid, sql_str(a), sql_str(v)) for i, (lid, a, v) in enumerate(attrs)))
    out.write("\n  ) v JOIN swganh.attributes a ON a.name = v.name;\n\n")

    # The townsfolk they replace.
    post_ids = ", ".join(str(p[0]) for p in all_posts)
    out.write("-- The townsfolk rows the posts replace (the indoor ones stay).\n")
    out.write("DELETE FROM swganh.persistent_npc_attributes WHERE npc_id IN (%s);\n" % post_ids)
    out.write("DELETE FROM swganh.persistent_npcs WHERE id IN (%s);\n\n" % post_ids)
    out.write("-- Imperial garrison NPCs indoors marked neutral.\n"
              "UPDATE swganh.persistent_npcs SET faction = 3 WHERE stf_variable_id LIKE 'crackdown\\_%' "
              "AND stf_variable_id NOT LIKE 'crackdown\\_rebel\\_%' AND faction = 1;\n\n")
    out.write("SET FOREIGN_KEY_CHECKS = 1;\n")


if __name__ == "__main__":
    main()
