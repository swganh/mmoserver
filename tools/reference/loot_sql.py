#!/usr/bin/env python3
"""Writes migration 110: loot, the client's own items on corpses.

    python3 tools/client/loot_templates.py <extracted client>/object/tangible/loot > loot_templates.tsv
    python3 tools/reference/loot_sql.py loot_templates.tsv > mmoserverdb/migrations/110_loot.sql

The sources say what dropped, not how often: humanoid NPCs dropped junk
(broken tools, odds and ends) and, from Publish 11.3 (29 November 2004),
"loot that drops from all sorts of NPC's" for the loot kits; "special loot
items for a number of creature types ... only found on specific creatures"
(May 2004), at most 10 from one creature. The per-creature tables were the
server's own, so the pools below and every chance are RECONSTRUCTED and
are data to tune (loot_pool_items, loot_rules). The items are the client's
templates (object/tangible/loot), named by their own string ids; quest,
dungeon, collectible and rare items are left out.
"""

import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures_sql import sql_str  # noqa: E402

ITEM_TYPE_FIRST = 3001
FAMILY = 9  # generic

# pool: template paths under object/tangible/loot/ (without shared_ / .iff)
JUNK = ["tool/%s" % n for n in (
    "binoculars_broken_s1", "binoculars_broken_s2", "calibrator_broken", "comlink_naboo_broken", "datapad_broken",
    "impulse_detector_broken_s1", "impulse_detector_broken_s2", "impulse_detector_broken_s3", "recording_rod_broken",
    "sandstat_broken", "taloscope_broken", "viewscreen_broken_s1", "viewscreen_broken_s2")] + ["misc/%s" % n for n in (
    "bowl_s01", "briefcase_s01", "cage_s01", "camera_s01", "damaged_datapad", "datadisk_corrupt", "decryptor_broken_s01",
    "dermal_analyxer", "firework_dud_s1", "firework_dud_s2", "glass_heirloom_s01", "hyperdrive_part_s01",
    "inkpen_engraved_s01", "insects_rare_s01", "keepsakes", "key_electronic_s01", "ledger_s01", "ornamental_sconce",
    "personal_effects", "picture_handheld_s01", "picture_handheld_s02", "proclamation_s01", "recording_rod_s01",
    "shisa_decorative_s01", "slave_collar", "speaker_s01", "spectrum_recorder", "sports_award_s01",
    "ticket_collectors_item_s01", "ticket_expired", "toxic_rations", "worklight")]
KIT_PARTS = ["simple_kit/%s" % n for n in (
    "battery_cheap_copper", "datadisk", "datadisk_repair_kit", "datapad_backlight", "datapad_battery", "datapad_casing",
    "datapad_connectors", "empty_datapad", "feed_tubes", "firework_casing", "firework_fixer", "flat_canvas",
    "heating_element", "magnetic_burner", "magnetic_reader", "motor_small_blue", "motor_small_red", "paint_cartridge",
    "paint_disperser", "picture_printer", "powder_pack", "processor_attachments", "pulverizer", "recovery_software",
    "spinning_blade", "tumble_blender", "viewscreen_printer", "viewscreen_reader", "wiring", "wiring_blue",
    "wiring_red")]
POOLS = {
    "junk": [(p, 2) for p in JUNK] + [(p, 1) for p in KIT_PARTS],
    "krayt": [("misc/loot_krayt_%s" % n, 3) for n in ("arm1", "arm2", "foot", "leg1", "leg2", "spine1", "spine2", "spine3")]
             + [("misc/loot_skull_krayt1", 1), ("misc/loot_skull_krayt2", 1)],
    "voritor": [("misc/loot_skull_voritor", 1)],
    "thune": [("misc/loot_skull_thune", 1)],
    "bol": [("misc/loot_skull_bol", 1)],
    "gungan": [("misc/gungan_lance", 1), ("misc/gungan_signet", 2)],
    "jawa": [("misc/jawa_beads", 1)],
}
# Who drops from a pool: "humanoid" (an NPC that fights with a weapon, its
# template's creature_humanoid) or an stf name pattern (SQL LIKE on the
# creature's name key); the chance of a first item, of each one more, and
# the most from one corpse (the notes' 10 at most). RECONSTRUCTED.
RULES = [
    ("junk", "humanoid", 0.30, 0.10, 3),
    ("krayt", "%krayt_dragon%", 0.60, 0.40, 4),
    ("voritor", "%voritor%", 0.10, 0.0, 1),
    ("thune", "%thune%", 0.10, 0.0, 1),
    ("bol", "%bol", 0.10, 0.0, 1),
    ("gungan", "gungan%", 0.15, 0.0, 1),
    ("jawa", "jawa%", 0.15, 0.0, 1),
]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    templates = {}
    with open(sys.argv[1], newline="") as f:
        for row in csv.reader(f, delimiter="\t"):
            path, name_file, name_key, detail_file, detail_key = row
            short = path.replace("object/tangible/loot/", "").replace("shared_", "").replace(".iff", "")
            templates[short] = (path, name_file, name_key, detail_file, detail_key)

    wanted = []
    for pool in POOLS.values():
        for short, _ in pool:
            if short not in wanted:
                wanted.append(short)
    missing = [s for s in wanted if s not in templates]
    if missing:
        sys.exit("not in the template list: %s" % ", ".join(missing))
    ids = {short: ITEM_TYPE_FIRST + n for n, short in enumerate(wanted)}

    out = sys.stdout
    out.write("-- Loot (docs/KNOWN_ISSUES.md #62): the client's loot items on corpses. Written\n"
              "-- by tools/reference/loot_sql.py; edit that, not this. The pools and every\n"
              "-- chance are RECONSTRUCTED (see its notes); a server tunes them here.\n\n"
              "SET FOREIGN_KEY_CHECKS = 0;\n\n")
    out.write("INSERT IGNORE INTO swganh.item_types (id, object_string, stf_name, stf_file, stf_detail_name, stf_detail_file,"
              " bazaar_category, equipSlots, equipRestrictions, complete, b_isSitable, container) VALUES\n")
    rows = []
    for short in wanted:
        path, nf, nk, df, dk = templates[short]
        rows.append("  (%d, %s, %s, %s, %s, %s, 8203, '0', 0, 'No', 0, 0)" % (
            ids[short], sql_str(path), sql_str(nk), sql_str(nf), sql_str(dk or nk), sql_str(df or nf.replace("_n", "_d"))))
    out.write(",\n".join(rows) + ";\n\n")
    out.write("-- Their default attribute (volume 1), which the item factories need.\n"
              "INSERT IGNORE INTO swganh.item_family_attribute_defaults"
              " (family_id, item_type_id, attribute_id, attribute_value, attribute_value_max, attribute_order, attribute_type) VALUES\n")
    out.write(",\n".join("  (%d, %d, 1, '1', '', 3, 0)" % (FAMILY, ids[s]) for s in wanted) + ";\n\n")

    out.write("CREATE TABLE IF NOT EXISTS swganh.loot_pool_items (\n"
              "  pool varchar(32) NOT NULL,\n"
              "  item_type_id int(11) unsigned NOT NULL,\n"
              "  item_family int(11) unsigned NOT NULL,\n"
              "  weight int(10) unsigned NOT NULL DEFAULT 1,\n"
              "  PRIMARY KEY (pool, item_type_id)\n"
              ") ENGINE=InnoDB DEFAULT CHARSET=utf8;\n\n"
              "CREATE TABLE IF NOT EXISTS swganh.loot_rules (\n"
              "  id int(10) unsigned NOT NULL AUTO_INCREMENT,\n"
              "  pool varchar(32) NOT NULL,\n"
              "  npc_match varchar(64) NOT NULL COMMENT 'humanoid, or a LIKE pattern on the name key',\n"
              "  chance_first float NOT NULL,\n"
              "  chance_more float NOT NULL,\n"
              "  max_items int(10) unsigned NOT NULL,\n"
              "  PRIMARY KEY (id)\n"
              ") ENGINE=InnoDB DEFAULT CHARSET=utf8;\n\n")
    out.write("INSERT IGNORE INTO swganh.loot_pool_items (pool, item_type_id, item_family, weight) VALUES\n")
    out.write(",\n".join("  (%s, %d, %d, %d)" % (sql_str(pool), ids[s], FAMILY, w)
                         for pool, items in POOLS.items() for s, w in items) + ";\n\n")
    out.write("DELETE FROM swganh.loot_rules;\n"
              "INSERT INTO swganh.loot_rules (pool, npc_match, chance_first, chance_more, max_items) VALUES\n")
    out.write(",\n".join("  (%s, %s, %.2f, %.2f, %d)" % (sql_str(p), sql_str(m), a, b, n) for p, m, a, b, n in RULES) + ";\n\n")
    out.write("SET FOREIGN_KEY_CHECKS = 1;\n")


if __name__ == "__main__":
    main()
