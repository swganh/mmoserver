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

import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures_sql import REF, sql_str, stat_rows, stats_2004, stats_ed  # noqa: E402
from planet_lairs_sql import PLANETS  # noqa: E402
from npc_camps_sql import WEAPON_SETS, reach  # noqa: E402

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
    # Migration 092: the lawful CorSec (An Empire Divided pp. 410-411, made
    # here: NEW_NPCS) against the flail gang, on Talus.
    # 175 m as written in 092; migration 094 drew its field in to 75 m.
    ("talus", "Corsec vs. Flail Battle", 175, [
        ("CorSec", [(3, ["corsec_sergeant", "corsec_master_sergeant", "corsec_inspector_sergeant", "corsec_lieutenant"]),
                    (2, ["corsec_captain", "corsec_major", "corsec_chief"]),
                    (1, ["corsec_comissioner", "corsec_major"])]),
        ("flail", [(3, ["flail_cutthroat", "flail_killer", "flail_slayer", "flail_butcher"]),
                   (2, ["flail_boss", "flail_executioner"])]),
    ]),
    # Migration 093: poachers against Rori's wildlife. The Total Experience
    # (post-CU: who, not numbers) calls the poachers hunters; the 2004 guide's
    # hunter (p. 196, made here: NEW_NPCS) is the pre-CU one. The creatures
    # are reconstructed: Rori's own near the hunter's level, one kind a lair.
    # A side of several social groups lists them separated by commas.
    # 200 m as written in 093; migration 095 drew its field in to 75 m.
    ("rori", "Poacher vs. Creature Battle", 200, [
        ("Mercenary", [(4, ["hunter"])]),
        ("Jax,Squall,Vir Vur,kai tok", [(1, ["bearded_jax"]), (1, ["squall_male"]), (1, ["vir_vur"]),
                                         (1, ["female_kai_tok"])]),
    ]),
    # Migration 096, the civil war's first: the Empire against the Gungans
    # on Naboo. The 2004 guide's Imperials near the Gungans' levels (made
    # here: NEW_NPCS): the civil patrol (6-10), the cadets (9-11) and the
    # probots (8-9); its stormtroopers are the cities' Crackdown garrisons,
    # far stronger. The Gungans are An Empire Divided's (Gungan army,
    # 6-14). Who fights is the place's name; the mix is reconstructed.
    ("naboo", "Imperial vs. Gungan Battle", 75, [
        ("Imperial", [(3, ["civilian_patrolman", "civil_patrol_corporal", "civil_patrol_sergeant", "imperial_cadet"]),
                      (2, ["civil_patrol_captain", "imperial_senior_cadet", "probot_drone"]),
                      (1, ["civil_patrol_commander", "imperial_cadet_squadleader", "probot_seeker"])]),
        ("Gungan", [(3, ["gungan_grand_army_soldier", "gungan_guard", "gungan_scout", "gungan_kaadu_rider"]),
                    (2, ["gungan_captain", "gungan_war_chief", "gungan_hunter"]),
                    (1, ["gungan_general", "gungan_bomber"])]),
    ]),
]
# Each battle's migration (the generator's batch).
BATCH = {"TuskenVsJawaBattle": "091", "Night Sister vs Mountain Clan battlefield": "091",
         "Corsec vs. Flail Battle": "092", "Poacher vs. Creature Battle": "093",
         "Imperial vs. Gungan Battle": "096"}

# NPCs made for a battle, from An Empire Divided's table (prima_ed/npcs.csv):
# (batch, guide name, name key, client model). Weapon by level as the ED camps
# (npc_camps_sql.py: pistol below 15, carbine to 29). Reconstructed: the
# model (the CorSec officer's, as the rogue CorSec) and the weapons.
CORSEC_MODEL = "dressed_corsec_officer_human_male_01"
NEW_NPCS = [("092", "CorSec %s" % rank, "corsec_%s" % key, CORSEC_MODEL) for rank, key in (
    ("Sergeant", "sergeant"), ("Master Sergeant", "master_sergeant"), ("Inspector Sergeant", "inspector_sergeant"),
    ("Lieutenant", "lieutenant"), ("Captain", "captain"), ("Major", "major"), ("Chief", "chief"),
    ("Comissioner", "comissioner"))]
# The 2004 guide's hunter (prima_2004/creatures.csv, p. 196): its weapon set
# "Rebel weapons (light)" is a DL-44, as the 2004 camps have it.
NEW_NPCS += [("093", "hunter", "hunter", "dressed_mercenary_weak_hum_m")]
# The name keys as written in 096; migration 097 corrected the civil
# patrol's and the probots' to the client's (imperial_civil_patrol_captain,
# imperial_civil_patrolman, imperial_probot_drone, ...). Check a new key
# against mmoserverdb/swganh/scripts/stf_variable.sql (file 923 is
# mob/creature_names) before using it.
# The 2004 guide's Imperials (prima_2004/creatures.csv, pp. 186, 190, 196)
# for the Naboo battle. Reconstructed: the models (the civil patrol in the
# Imperial soldier's uniform, the cadets in the officer's) and the weapons
# of the guide's sets no camp had (IMPERIAL_WEAPONS).
IMPERIALS = [
    ("civilian patrolman", "civilian_patrolman", "dressed_imperial_soldier_m"),
    ("civil patrol corporal", "civil_patrol_corporal", "dressed_imperial_soldier_m"),
    ("civil patrol sergeant", "civil_patrol_sergeant", "dressed_imperial_soldier_m"),
    ("civil patrol captain", "civil_patrol_captain", "dressed_imperial_soldier_m"),
    ("civil patrol commander", "civil_patrol_commander", "dressed_imperial_soldier_m"),
    ("Imperial cadet", "imperial_cadet", "dressed_imperial_officer_m"),
    ("Imperial senior cadet", "imperial_senior_cadet", "dressed_imperial_officer_m"),
    ("Imperial cadet squadleader", "imperial_cadet_squadleader", "dressed_imperial_officer_m"),
    ("probot drone", "probot_drone", "probot"),
    ("probot seeker", "probot_seeker", "probot"),
]
NEW_NPCS += [("096", name, key, model) for name, key, model in IMPERIALS]
NPC_GUIDE = {"hunter": "2004"}
NPC_GUIDE.update((key, "2004") for _, key, _ in IMPERIALS)
IMPERIAL_WEAPONS = {
    "Imperial weapons (light)": "object/weapon/ranged/pistol/shared_pistol_scout_blaster.iff",
    "Droid ranged weapons": "object/weapon/ranged/pistol/shared_pistol_scout_blaster.iff",
}
NEW_NPC_FIRST = 12101

LAIR_OBJECT = "object/tangible/lair/base/shared_objective_banner_generic_1.iff"  # never shown: invisible
SPAWN_FIRST = 927
LAIR_FIRST = 6401
GROUP_ROW_FIRST = 1501
ATTR_FIRST = 84001
WAVE_SIZE = 4


def _new_npcs(batch):
    """Templates for the NPCs a batch makes (NEW_NPCS): their rows, their
    attributes, and their ids by name key."""
    with open(os.path.join(REF, "prima_ed", "npcs.csv"), newline="") as f:
        table = {r["name"]: r for r in csv.DictReader(f)}
    with open(os.path.join(REF, "prima_2004", "creatures.csv"), newline="") as f:
        table2004 = {r["name"]: r for r in csv.DictReader(f) if r["section"] in ("NPCs", "Androids & Droids")}
    ids, npcs, stats = {}, [], []
    for n, (b, name, key, model) in enumerate(NEW_NPCS):
        npc_id = NEW_NPC_FIRST + n
        ids[key] = npc_id
        if b != batch:
            continue
        faction = 1  # neutral
        if NPC_GUIDE.get(key) == "2004":
            t = table2004[name]
            # The guide's PvP faction: the faction table's ids (2 rebel,
            # 3 imperial), which the client is told (its faction CRC).
            faction = {"Rebel": 2, "Imperial": 3}.get(t["pvp_faction"], 1)
            level = int(t["level"])
            ham, values = stats_2004(t)
            for k in ("res_meat", "creature_meat_qty", "res_hide", "creature_hide_qty",
                      "res_bone", "creature_bone_qty", "creature_milk"):
                values.pop(k, None)
            weapon = WEAPON_SETS.get(t["weapons"]) or IMPERIAL_WEAPONS[t["weapons"]]
        else:
            t = table[name]
            level = int(t["level"])
            ham, values = stats_ed(t)
            weapon = ("object/weapon/ranged/pistol/shared_pistol_dl44.iff" if level < 15 else
                      "object/weapon/ranged/carbine/shared_carbine_e11.iff")
        values.update({"tamable": 0, "creature_weapon": weapon, "creature_humanoid": 1,
                       "creature_damage_max_range": reach(weapon),
                       "creature_is_roaming": 1, "creature_roaming_delay": 30000,
                       "creature_roaming_speed": "1.0", "creature_roaming_max_distance": "30.0"})
        npcs.append("  (%d, 8, 1, 1, %s, %s, 'mob/creature_names', %d, %d, 0, 0, 0, 1)" % (
            npc_id, sql_str("object/mobile/shared_%s.iff" % model), sql_str(key), level, faction))
        stats.extend(stat_rows(npc_id, ham, values))
    return ids, npcs, stats


def main():
    batch = sys.argv[sys.argv.index("--batch") + 1] if "--batch" in sys.argv else "091"
    new_ids, npcs, stats = _new_npcs(batch)
    out = sys.stdout
    if batch == "091":
        out.write(__doc__.split("\n\n", 1)[1].replace("\n", "\n-- ").join(["-- ", "\n"]))
        out.write("-- Written by tools/reference/battle_sites_sql.py; edit that, not this.\n--\n")
    else:
        out.write("-- More battle sites (docs/SPAWNS.md; migration 091 has the first). Written by\n"
                  "-- tools/reference/battle_sites_sql.py --batch %s; edit that, not this.\n--\n" % batch)
    # Ids follow each battle's place in the whole list, so a batch keeps them
    # whatever is added after it.
    spawn_id, lair_id, row, attr_id = SPAWN_FIRST, LAIR_FIRST, GROUP_ROW_FIRST, ATTR_FIRST
    spawns, templates, groups, lairs, attrs = [], [], [], [], []
    for planet, region, half, sides in BATTLES:
        mine = BATCH[region] == batch
        location, planet_id, _ = PLANETS[planet]
        if mine:
            out.write("--   %s, %s (%d m):\n" % (location, region, 2 * half))
        names = [social for social, _ in sides]
        for k, (social, mixes) in enumerate(sides):
            enemy = names[1 - k]
            if mine:
                out.write("--     %-4s %-22s %s; against %s\n" % ("west" if k == 0 else "east", social, "; ".join(
                    "%d x %s" % (n, ", ".join(keys)) for n, keys in mixes), enemy))
                # This side's half of the battlefield: west (k 0) or east (k 1).
                spawns.append("SELECT %d, x - %d + %d, z - %d, %d, %d, %d, 1 FROM swganh.planet_regions"
                              " WHERE planet_id = %d AND region_name = %s" % (
                                  spawn_id, half, k * half, half, half, 2 * half, planet_id, planet_id, sql_str(region)))
            for count, keys in mixes:
                if mine:
                    templates.append("(%d, %s, 'global_outlaw_neutral_none', 'lair_n', '', '')" % (lair_id, sql_str(LAIR_OBJECT)))
                for key in keys:
                    if mine:
                        creature = (str(new_ids[key]) if key in new_ids else
                                    "(SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8"
                                    " AND id >= 3001 AND id < 12001 AND stf_variable_id = %s)" % sql_str(key))
                        groups.append("SELECT %d, %d, %s" % (row, lair_id, creature))
                    row += 1
                if mine:
                    lairs.append("  (%d, %d, 9, 1, %d, %d, %d, 0, 0, 0, 1, 0)" % (lair_id, spawn_id, lair_id, lair_id, count))
                for a, v in (("lair_fix_position", 0), ("lair_at_poi", 1), ("lair_invisible", 1),
                             ("lair_enemies", enemy), ("lair_wave_size", WAVE_SIZE), ("lair_passive_waves", 3),
                             ("lair_respawn_delay", 300000), ("lair_creatures_max_spawn_distance", 20),
                             ("lair_creatures_respawn_delay", 60000), ("creature_xp", 0),
                             ("creature_health", 1000), ("creature_strength", 1000), ("creature_constitution", 1000)):
                    if mine:
                        attrs.append((attr_id, lair_id, a, v))
                    attr_id += 1
                lair_id += 1
            spawn_id += 1
    out.write("--\n\nSET FOREIGN_KEY_CHECKS = 0;\n\n")
    if batch == "091":
        out.write("INSERT IGNORE INTO swganh.attributes (name, internal, attribute_internal_description)\n"
                  "  VALUES ('lair_enemies', 1, 'A battle: the social groups its creatures attack on sight, separated by commas');\n\n")
    if npcs:
        out.write("-- The NPCs this batch makes (%s).\n" % (
            "the 2004 guide's table, prima_2004/creatures.csv" if batch == "096" else
            "An Empire Divided's table, prima_ed/npcs.csv"))
        out.write("INSERT IGNORE INTO swganh.non_persistent_npcs\n"
                  "  (id, family, species_id, loot_group_id, type, stf_variable_id, stf_file_id, level, faction, posture, moodID, state, scale)\n  VALUES\n")
        out.write(",\n".join(npcs) + ";\n\n")
        out.write("INSERT IGNORE INTO swganh.non_persistent_npc_attributes (npc_id, attribute_id, value, `order`)\n"
                  "  SELECT v.npc_id, a.id, v.value, 0 FROM (\n")
        out.write("\n    UNION ALL ".join("    SELECT %d AS npc_id, %s AS name, %s AS value" % (i, sql_str(a), sql_str(v)) if n == 0 else
                                         "SELECT %d, %s, %s" % (i, sql_str(a), sql_str(v)) for n, (i, a, v) in enumerate(stats)))
        out.write("\n  ) v JOIN swganh.attributes a ON a.name = v.name;\n\n")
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
