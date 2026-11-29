-- Tuskens inside Fort Tusken's rooms (docs/SPAWNS.md, caves and dungeons).
-- Each spot was marked in game with the CSR frog's Mark Spawn Spot
-- (November 2026; tools/reference/fort_tusken_rooms.csv): a lair in that
-- cell (lair_cell), at the spot in the cell's own coordinates and height,
-- whose Tuskens stand within 1 m of it and hold their ground. The lowest
-- rooms have commoners, raiders and snipers; the middle ones captains,
-- chiefs and warlords; the highest elite guards. Reconstructed, and data to
-- tune: who stands where, and how many. Written by
-- tools/reference/fort_tusken_sql.py --rooms; edit that, not this.
--
-- The catwalks' pairs (086) stood side by side, one of each in the wall
-- or railing (a 1.2 m line across the mark's facing on a narrow
-- walkway): one Tusken at each catwalk mark from here on, and a second
-- mark on the right catwalk (migration 090).
--
--   catwalk right cell 0  -4001.8  68.6 6288.6  tier 4, 1
--

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)
  SELECT 1308, 6204, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_raider')
  UNION ALL SELECT 1309, 6204, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_sniper');

INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)
  VALUES (6220, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

UPDATE swganh.lair_attributes la JOIN swganh.attributes a ON a.id = la.attribute_id
   SET la.value = '1' WHERE a.name = 'lair_wave_size' AND la.lair_id IN (6217, 6219);

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES
  (6220, 901, 9, 1, 6220, 6204, 1, -4001.8, 68.6, 6288.6, 0.761, 0.649);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 82229 AS id, 6220 AS lair_id, 'lair_keep_height' AS name, '1' AS value
    UNION ALL SELECT 82230, 6220, 'lair_fix_position', '1'
    UNION ALL SELECT 82231, 6220, 'lair_invisible', '1'
    UNION ALL SELECT 82232, 6220, 'lair_wave_size', '1'
    UNION ALL SELECT 82233, 6220, 'lair_passive_waves', '3'
    UNION ALL SELECT 82234, 6220, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82235, 6220, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 82236, 6220, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82237, 6220, 'creature_xp', '0'
    UNION ALL SELECT 82238, 6220, 'creature_health', '1000'
    UNION ALL SELECT 82239, 6220, 'creature_strength', '1000'
    UNION ALL SELECT 82240, 6220, 'creature_constitution', '1000'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
