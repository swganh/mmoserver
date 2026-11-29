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
-- More spots (migration 084), to the groups of 083.
--
--   r4   cell 1189177   -17.6   5.8  -15.6  tier 1, 2
--   r5   cell 1189178     7.2   8.3  -31.9  tier 2, 2
--   r5   cell 1189178     0.7   8.4  -29.2  tier 2, 2
--   r5   cell 1189178     5.3   8.2  -37.0  tier 2, 2
--   r5   cell 1189178     1.6   8.3  -35.2  tier 2, 2
--

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)
  SELECT 1301, 6201, 12001
  UNION ALL SELECT 1302, 6201, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_raider')
  UNION ALL SELECT 1303, 6201, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_sniper')
  UNION ALL SELECT 1304, 6202, 12002
  UNION ALL SELECT 1305, 6202, 12003
  UNION ALL SELECT 1306, 6202, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_warlord')
  UNION ALL SELECT 1307, 6203, 12004;

INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)
  VALUES (6212, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6213, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6214, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6215, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6216, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES
  (6212, 901, 9, 1, 6212, 6201, 1, -17.6, 5.8, -15.6, -0.360, 0.933),
  (6213, 901, 9, 1, 6213, 6202, 1, 7.2, 8.3, -31.9, 0.319, 0.948),
  (6214, 901, 9, 1, 6214, 6202, 1, 0.7, 8.4, -29.2, 0.888, -0.460),
  (6215, 901, 9, 1, 6215, 6202, 1, 5.3, 8.2, -37.0, 0.952, -0.304),
  (6216, 901, 9, 1, 6216, 6202, 1, 1.6, 8.3, -35.2, 0.997, -0.083);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 82133 AS id, 6212 AS lair_id, 'lair_cell' AS name, '1189177' AS value
    UNION ALL SELECT 82134, 6212, 'lair_fix_position', '1'
    UNION ALL SELECT 82135, 6212, 'lair_invisible', '1'
    UNION ALL SELECT 82136, 6212, 'lair_wave_size', '2'
    UNION ALL SELECT 82137, 6212, 'lair_passive_waves', '3'
    UNION ALL SELECT 82138, 6212, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82139, 6212, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82140, 6212, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82141, 6212, 'creature_xp', '0'
    UNION ALL SELECT 82142, 6212, 'creature_health', '1000'
    UNION ALL SELECT 82143, 6212, 'creature_strength', '1000'
    UNION ALL SELECT 82144, 6212, 'creature_constitution', '1000'
    UNION ALL SELECT 82145, 6213, 'lair_cell', '1189178'
    UNION ALL SELECT 82146, 6213, 'lair_fix_position', '1'
    UNION ALL SELECT 82147, 6213, 'lair_invisible', '1'
    UNION ALL SELECT 82148, 6213, 'lair_wave_size', '2'
    UNION ALL SELECT 82149, 6213, 'lair_passive_waves', '3'
    UNION ALL SELECT 82150, 6213, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82151, 6213, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82152, 6213, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82153, 6213, 'creature_xp', '0'
    UNION ALL SELECT 82154, 6213, 'creature_health', '1000'
    UNION ALL SELECT 82155, 6213, 'creature_strength', '1000'
    UNION ALL SELECT 82156, 6213, 'creature_constitution', '1000'
    UNION ALL SELECT 82157, 6214, 'lair_cell', '1189178'
    UNION ALL SELECT 82158, 6214, 'lair_fix_position', '1'
    UNION ALL SELECT 82159, 6214, 'lair_invisible', '1'
    UNION ALL SELECT 82160, 6214, 'lair_wave_size', '2'
    UNION ALL SELECT 82161, 6214, 'lair_passive_waves', '3'
    UNION ALL SELECT 82162, 6214, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82163, 6214, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82164, 6214, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82165, 6214, 'creature_xp', '0'
    UNION ALL SELECT 82166, 6214, 'creature_health', '1000'
    UNION ALL SELECT 82167, 6214, 'creature_strength', '1000'
    UNION ALL SELECT 82168, 6214, 'creature_constitution', '1000'
    UNION ALL SELECT 82169, 6215, 'lair_cell', '1189178'
    UNION ALL SELECT 82170, 6215, 'lair_fix_position', '1'
    UNION ALL SELECT 82171, 6215, 'lair_invisible', '1'
    UNION ALL SELECT 82172, 6215, 'lair_wave_size', '2'
    UNION ALL SELECT 82173, 6215, 'lair_passive_waves', '3'
    UNION ALL SELECT 82174, 6215, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82175, 6215, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82176, 6215, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82177, 6215, 'creature_xp', '0'
    UNION ALL SELECT 82178, 6215, 'creature_health', '1000'
    UNION ALL SELECT 82179, 6215, 'creature_strength', '1000'
    UNION ALL SELECT 82180, 6215, 'creature_constitution', '1000'
    UNION ALL SELECT 82181, 6216, 'lair_cell', '1189178'
    UNION ALL SELECT 82182, 6216, 'lair_fix_position', '1'
    UNION ALL SELECT 82183, 6216, 'lair_invisible', '1'
    UNION ALL SELECT 82184, 6216, 'lair_wave_size', '2'
    UNION ALL SELECT 82185, 6216, 'lair_passive_waves', '3'
    UNION ALL SELECT 82186, 6216, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82187, 6216, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82188, 6216, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82189, 6216, 'creature_xp', '0'
    UNION ALL SELECT 82190, 6216, 'creature_health', '1000'
    UNION ALL SELECT 82191, 6216, 'creature_strength', '1000'
    UNION ALL SELECT 82192, 6216, 'creature_constitution', '1000'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
