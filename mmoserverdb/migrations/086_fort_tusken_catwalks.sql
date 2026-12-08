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
-- Outdoors at a height of their own (lair_keep_height, migration 082): the
-- catwalks (a raider and a sniper each) and the tower (two snipers), at
-- the height marked, standing their ground (migration 086).
--
--   catwalk left cell 0  -3955.4  68.5 6286.8  tier 4, 2
--   tower cell 0  -4008.0  73.1 6293.3  tier 5, 2
--   catwalk right cell 0  -4001.2  68.5 6283.8  tier 4, 2
--

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)
  SELECT 1308, 6204, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_raider')
  UNION ALL SELECT 1309, 6204, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_sniper')
  UNION ALL SELECT 1310, 6205, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_sniper');

INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)
  VALUES (6217, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6218, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6219, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES
  (6217, 901, 9, 1, 6217, 6204, 1, -3955.4, 68.5, 6286.8, 0.764, -0.645),
  (6218, 901, 9, 1, 6218, 6205, 1, -4008.0, 73.1, 6293.3, 0.180, 0.984),
  (6219, 901, 9, 1, 6219, 6204, 1, -4001.2, 68.5, 6283.8, 0.998, 0.070);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 82193 AS id, 6217 AS lair_id, 'lair_keep_height' AS name, '1' AS value
    UNION ALL SELECT 82194, 6217, 'lair_fix_position', '1'
    UNION ALL SELECT 82195, 6217, 'lair_invisible', '1'
    UNION ALL SELECT 82196, 6217, 'lair_wave_size', '2'
    UNION ALL SELECT 82197, 6217, 'lair_passive_waves', '3'
    UNION ALL SELECT 82198, 6217, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82199, 6217, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 82200, 6217, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82201, 6217, 'creature_xp', '0'
    UNION ALL SELECT 82202, 6217, 'creature_health', '1000'
    UNION ALL SELECT 82203, 6217, 'creature_strength', '1000'
    UNION ALL SELECT 82204, 6217, 'creature_constitution', '1000'
    UNION ALL SELECT 82205, 6218, 'lair_keep_height', '1'
    UNION ALL SELECT 82206, 6218, 'lair_fix_position', '1'
    UNION ALL SELECT 82207, 6218, 'lair_invisible', '1'
    UNION ALL SELECT 82208, 6218, 'lair_wave_size', '2'
    UNION ALL SELECT 82209, 6218, 'lair_passive_waves', '3'
    UNION ALL SELECT 82210, 6218, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82211, 6218, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 82212, 6218, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82213, 6218, 'creature_xp', '0'
    UNION ALL SELECT 82214, 6218, 'creature_health', '1000'
    UNION ALL SELECT 82215, 6218, 'creature_strength', '1000'
    UNION ALL SELECT 82216, 6218, 'creature_constitution', '1000'
    UNION ALL SELECT 82217, 6219, 'lair_keep_height', '1'
    UNION ALL SELECT 82218, 6219, 'lair_fix_position', '1'
    UNION ALL SELECT 82219, 6219, 'lair_invisible', '1'
    UNION ALL SELECT 82220, 6219, 'lair_wave_size', '2'
    UNION ALL SELECT 82221, 6219, 'lair_passive_waves', '3'
    UNION ALL SELECT 82222, 6219, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82223, 6219, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 82224, 6219, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82225, 6219, 'creature_xp', '0'
    UNION ALL SELECT 82226, 6219, 'creature_health', '1000'
    UNION ALL SELECT 82227, 6219, 'creature_strength', '1000'
    UNION ALL SELECT 82228, 6219, 'creature_constitution', '1000'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
