-- The bunker (building 4235596 at -1474, -175; cells 4235597-4235606 = r1-r10)
-- had the Tusken King and five elite guards in its last room (the swganh
-- wiki's elite guard page). Spots marked in game with the CSR frog's Mark
-- Spawn Spot (November 2026), tools/reference/tusken_bunker_rooms.csv: the
-- courtyard outside (a raider and a sniper at their own height), two Tuskens
-- at each spot inside graded by depth as in Fort Tusken (fort_tusken_sql.py
-- --rooms, whose groups 6201-6204 this uses), and the King's room r10: one
-- lair in waves of one, the King at the deepest spot (#30) and an elite
-- guard at each of the others and beside him (lair_slot_positions), all
-- back together 5 minutes after the last falls. Reconstructed, and data to
-- tune: who stands where, and how many.
-- 
-- Written by tools/reference/tusken_bunker_sql.py; edit that, not this.
--
--   #20  courtyard      cell 0         -1482.2   41.0  -191.8  tier 4, 2
--   #21  r2             cell 4235598       0.3    0.2     3.5  tier 1, 2
--   #22  r4             cell 4235600       3.2   -3.2     5.2  tier 1, 2
--   #23  r5             cell 4235601      -4.5  -10.2    -5.7  tier 2, 2
--   #24  r7             cell 4235603      -4.9  -13.8     6.7  tier 2, 2
--   #25  r9             cell 4235605       0.8  -20.7     6.6  tier 3, 2
--   #30  r10 the King   cell 4235606       1.5  -20.8    33.8  King's room
--   #26  r10 guard      cell 4235606      -3.3  -20.8    19.0  King's room
--   #27  r10 guard      cell 4235606       5.9  -20.8    18.9  King's room
--   #28  r10 guard      cell 4235606      -3.1  -20.8    28.9  King's room
--   #29  r10 guard      cell 4235606       6.3  -20.8    30.0  King's room
--

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.attributes (name, internal, attribute_internal_description)
  VALUES ('lair_slot_positions', 1, 'A lair''s spots for its wave slots, x,y,z;x,y,z in its own coordinates');

-- The King's room: an elite guard, then the King (its leader, lair_wave_boss).
INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)
  SELECT 1401, 6306, 12004
  UNION ALL SELECT 1402, 6306, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_king');

INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)
  VALUES (6301, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6302, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6303, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6304, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6305, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6306, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6307, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES
  (6301, 809, 9, 1, 6301, 6204, 1, -1482.2, 41.0, -191.8, 0.982, -0.188),
  (6302, 809, 9, 1, 6302, 6201, 1, 0.3, 0.2, 3.5, -0.397, 0.918),
  (6303, 809, 9, 1, 6303, 6201, 1, 3.2, -3.2, 5.2, 0.999, -0.036),
  (6304, 809, 9, 1, 6304, 6202, 1, -4.5, -10.2, -5.7, 0.246, 0.969),
  (6305, 809, 9, 1, 6305, 6202, 1, -4.9, -13.8, 6.7, 0.716, 0.698),
  (6306, 809, 9, 1, 6306, 6203, 1, 0.8, -20.7, 6.6, 0.983, 0.184),
  (6307, 809, 9, 1, 6307, 6306, 1, 1.5, -20.8, 33.8, 1.000, -0.004);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 83001 AS id, 6301 AS lair_id, 'lair_keep_height' AS name, '1' AS value
    UNION ALL SELECT 83002, 6301, 'lair_fix_position', '1'
    UNION ALL SELECT 83003, 6301, 'lair_invisible', '1'
    UNION ALL SELECT 83004, 6301, 'lair_wave_size', '2'
    UNION ALL SELECT 83005, 6301, 'lair_passive_waves', '3'
    UNION ALL SELECT 83006, 6301, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83007, 6301, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 83008, 6301, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 83009, 6301, 'creature_xp', '0'
    UNION ALL SELECT 83010, 6301, 'creature_health', '1000'
    UNION ALL SELECT 83011, 6301, 'creature_strength', '1000'
    UNION ALL SELECT 83012, 6301, 'creature_constitution', '1000'
    UNION ALL SELECT 83017, 6302, 'lair_cell', '4235598'
    UNION ALL SELECT 83018, 6302, 'lair_fix_position', '1'
    UNION ALL SELECT 83019, 6302, 'lair_invisible', '1'
    UNION ALL SELECT 83020, 6302, 'lair_wave_size', '2'
    UNION ALL SELECT 83021, 6302, 'lair_passive_waves', '3'
    UNION ALL SELECT 83022, 6302, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83023, 6302, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 83024, 6302, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 83025, 6302, 'creature_xp', '0'
    UNION ALL SELECT 83026, 6302, 'creature_health', '1000'
    UNION ALL SELECT 83027, 6302, 'creature_strength', '1000'
    UNION ALL SELECT 83028, 6302, 'creature_constitution', '1000'
    UNION ALL SELECT 83033, 6303, 'lair_cell', '4235600'
    UNION ALL SELECT 83034, 6303, 'lair_fix_position', '1'
    UNION ALL SELECT 83035, 6303, 'lair_invisible', '1'
    UNION ALL SELECT 83036, 6303, 'lair_wave_size', '2'
    UNION ALL SELECT 83037, 6303, 'lair_passive_waves', '3'
    UNION ALL SELECT 83038, 6303, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83039, 6303, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 83040, 6303, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 83041, 6303, 'creature_xp', '0'
    UNION ALL SELECT 83042, 6303, 'creature_health', '1000'
    UNION ALL SELECT 83043, 6303, 'creature_strength', '1000'
    UNION ALL SELECT 83044, 6303, 'creature_constitution', '1000'
    UNION ALL SELECT 83049, 6304, 'lair_cell', '4235601'
    UNION ALL SELECT 83050, 6304, 'lair_fix_position', '1'
    UNION ALL SELECT 83051, 6304, 'lair_invisible', '1'
    UNION ALL SELECT 83052, 6304, 'lair_wave_size', '2'
    UNION ALL SELECT 83053, 6304, 'lair_passive_waves', '3'
    UNION ALL SELECT 83054, 6304, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83055, 6304, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 83056, 6304, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 83057, 6304, 'creature_xp', '0'
    UNION ALL SELECT 83058, 6304, 'creature_health', '1000'
    UNION ALL SELECT 83059, 6304, 'creature_strength', '1000'
    UNION ALL SELECT 83060, 6304, 'creature_constitution', '1000'
    UNION ALL SELECT 83065, 6305, 'lair_cell', '4235603'
    UNION ALL SELECT 83066, 6305, 'lair_fix_position', '1'
    UNION ALL SELECT 83067, 6305, 'lair_invisible', '1'
    UNION ALL SELECT 83068, 6305, 'lair_wave_size', '2'
    UNION ALL SELECT 83069, 6305, 'lair_passive_waves', '3'
    UNION ALL SELECT 83070, 6305, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83071, 6305, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 83072, 6305, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 83073, 6305, 'creature_xp', '0'
    UNION ALL SELECT 83074, 6305, 'creature_health', '1000'
    UNION ALL SELECT 83075, 6305, 'creature_strength', '1000'
    UNION ALL SELECT 83076, 6305, 'creature_constitution', '1000'
    UNION ALL SELECT 83081, 6306, 'lair_cell', '4235605'
    UNION ALL SELECT 83082, 6306, 'lair_fix_position', '1'
    UNION ALL SELECT 83083, 6306, 'lair_invisible', '1'
    UNION ALL SELECT 83084, 6306, 'lair_wave_size', '2'
    UNION ALL SELECT 83085, 6306, 'lair_passive_waves', '3'
    UNION ALL SELECT 83086, 6306, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83087, 6306, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 83088, 6306, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 83089, 6306, 'creature_xp', '0'
    UNION ALL SELECT 83090, 6306, 'creature_health', '1000'
    UNION ALL SELECT 83091, 6306, 'creature_strength', '1000'
    UNION ALL SELECT 83092, 6306, 'creature_constitution', '1000'
    UNION ALL SELECT 83097, 6307, 'lair_cell', '4235606'
    UNION ALL SELECT 83098, 6307, 'lair_fix_position', '1'
    UNION ALL SELECT 83099, 6307, 'lair_invisible', '1'
    UNION ALL SELECT 83100, 6307, 'lair_wave_size', '6'
    UNION ALL SELECT 83101, 6307, 'lair_passive_waves', '3'
    UNION ALL SELECT 83102, 6307, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83103, 6307, 'lair_creatures_max_spawn_distance', '0'
    UNION ALL SELECT 83104, 6307, 'lair_creatures_respawn_delay', '3000'
    UNION ALL SELECT 83105, 6307, 'creature_xp', '0'
    UNION ALL SELECT 83106, 6307, 'creature_health', '1000'
    UNION ALL SELECT 83107, 6307, 'creature_strength', '1000'
    UNION ALL SELECT 83108, 6307, 'creature_constitution', '1000'
    UNION ALL SELECT 83109, 6307, 'lair_wave_stages', '2'
    UNION ALL SELECT 83110, 6307, 'lair_wave_boss', '1'
    UNION ALL SELECT 83111, 6307, 'lair_wave_delay', '30000'
    UNION ALL SELECT 83112, 6307, 'lair_slot_positions', '1.5,-20.8,33.8;-3.3,-20.8,19.0;5.9,-20.8,18.9;-3.1,-20.8,28.9;6.3,-20.8,30.0;3.0,-20.8,32.8'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
