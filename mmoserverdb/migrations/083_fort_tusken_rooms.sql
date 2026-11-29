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
--   r1   cell 1189174   -12.7   1.5   45.6  tier 1, 2
--   r2   cell 1189175    -6.1   1.4   -2.8  tier 1, 2
--   r3   cell 1189176   -25.6   2.8    4.2  tier 1, 2
--   r5   cell 1189178     5.7   8.4  -30.5  tier 2, 2
--   r6   cell 1189179   -20.1  13.0  -47.5  tier 2, 2
--   r7   cell 1189180     1.1  22.6  -42.9  tier 2, 2
--   r8   cell 1189181    31.0  22.6  -37.1  tier 2, 2
--   r9   cell 1189182    24.0  21.9    5.7  tier 3, 2
--   r10  cell 1189183     9.1  22.3  -20.0  tier 3, 2
--   r11  cell 1189184     8.9  23.3    0.5  tier 3, 2
--   r12  cell 1189185    -8.2  28.3   20.0  tier 3, 2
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
  VALUES (6201, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6202, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6203, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6204, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6205, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6206, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6207, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6208, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6209, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6210, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6211, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES
  (6201, 901, 9, 1, 6201, 6201, 1, -12.7, 1.5, 45.6, 0.951, -0.309),
  (6202, 901, 9, 1, 6202, 6201, 1, -6.1, 1.4, -2.8, 0.181, 0.983),
  (6203, 901, 9, 1, 6203, 6201, 1, -25.6, 2.8, 4.2, -0.589, 0.808),
  (6204, 901, 9, 1, 6204, 6202, 1, 5.7, 8.4, -30.5, 0.779, 0.627),
  (6205, 901, 9, 1, 6205, 6202, 1, -20.1, 13.0, -47.5, 0.589, 0.808),
  (6206, 901, 9, 1, 6206, 6202, 1, 1.1, 22.6, -42.9, -0.128, 0.992),
  (6207, 901, 9, 1, 6207, 6202, 1, 31.0, 22.6, -37.1, -0.192, 0.981),
  (6208, 901, 9, 1, 6208, 6203, 1, 24.0, 21.9, 5.7, 0.784, -0.621),
  (6209, 901, 9, 1, 6209, 6203, 1, 9.1, 22.3, -20.0, 0.968, 0.250),
  (6210, 901, 9, 1, 6210, 6203, 1, 8.9, 23.3, 0.5, 0.689, 0.725),
  (6211, 901, 9, 1, 6211, 6203, 1, -8.2, 28.3, 20.0, -0.497, 0.868);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 82001 AS id, 6201 AS lair_id, 'lair_cell' AS name, '1189174' AS value
    UNION ALL SELECT 82002, 6201, 'lair_fix_position', '1'
    UNION ALL SELECT 82003, 6201, 'lair_invisible', '1'
    UNION ALL SELECT 82004, 6201, 'lair_wave_size', '2'
    UNION ALL SELECT 82005, 6201, 'lair_passive_waves', '3'
    UNION ALL SELECT 82006, 6201, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82007, 6201, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82008, 6201, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82009, 6201, 'creature_xp', '0'
    UNION ALL SELECT 82010, 6201, 'creature_health', '1000'
    UNION ALL SELECT 82011, 6201, 'creature_strength', '1000'
    UNION ALL SELECT 82012, 6201, 'creature_constitution', '1000'
    UNION ALL SELECT 82013, 6202, 'lair_cell', '1189175'
    UNION ALL SELECT 82014, 6202, 'lair_fix_position', '1'
    UNION ALL SELECT 82015, 6202, 'lair_invisible', '1'
    UNION ALL SELECT 82016, 6202, 'lair_wave_size', '2'
    UNION ALL SELECT 82017, 6202, 'lair_passive_waves', '3'
    UNION ALL SELECT 82018, 6202, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82019, 6202, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82020, 6202, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82021, 6202, 'creature_xp', '0'
    UNION ALL SELECT 82022, 6202, 'creature_health', '1000'
    UNION ALL SELECT 82023, 6202, 'creature_strength', '1000'
    UNION ALL SELECT 82024, 6202, 'creature_constitution', '1000'
    UNION ALL SELECT 82025, 6203, 'lair_cell', '1189176'
    UNION ALL SELECT 82026, 6203, 'lair_fix_position', '1'
    UNION ALL SELECT 82027, 6203, 'lair_invisible', '1'
    UNION ALL SELECT 82028, 6203, 'lair_wave_size', '2'
    UNION ALL SELECT 82029, 6203, 'lair_passive_waves', '3'
    UNION ALL SELECT 82030, 6203, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82031, 6203, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82032, 6203, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82033, 6203, 'creature_xp', '0'
    UNION ALL SELECT 82034, 6203, 'creature_health', '1000'
    UNION ALL SELECT 82035, 6203, 'creature_strength', '1000'
    UNION ALL SELECT 82036, 6203, 'creature_constitution', '1000'
    UNION ALL SELECT 82037, 6204, 'lair_cell', '1189178'
    UNION ALL SELECT 82038, 6204, 'lair_fix_position', '1'
    UNION ALL SELECT 82039, 6204, 'lair_invisible', '1'
    UNION ALL SELECT 82040, 6204, 'lair_wave_size', '2'
    UNION ALL SELECT 82041, 6204, 'lair_passive_waves', '3'
    UNION ALL SELECT 82042, 6204, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82043, 6204, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82044, 6204, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82045, 6204, 'creature_xp', '0'
    UNION ALL SELECT 82046, 6204, 'creature_health', '1000'
    UNION ALL SELECT 82047, 6204, 'creature_strength', '1000'
    UNION ALL SELECT 82048, 6204, 'creature_constitution', '1000'
    UNION ALL SELECT 82049, 6205, 'lair_cell', '1189179'
    UNION ALL SELECT 82050, 6205, 'lair_fix_position', '1'
    UNION ALL SELECT 82051, 6205, 'lair_invisible', '1'
    UNION ALL SELECT 82052, 6205, 'lair_wave_size', '2'
    UNION ALL SELECT 82053, 6205, 'lair_passive_waves', '3'
    UNION ALL SELECT 82054, 6205, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82055, 6205, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82056, 6205, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82057, 6205, 'creature_xp', '0'
    UNION ALL SELECT 82058, 6205, 'creature_health', '1000'
    UNION ALL SELECT 82059, 6205, 'creature_strength', '1000'
    UNION ALL SELECT 82060, 6205, 'creature_constitution', '1000'
    UNION ALL SELECT 82061, 6206, 'lair_cell', '1189180'
    UNION ALL SELECT 82062, 6206, 'lair_fix_position', '1'
    UNION ALL SELECT 82063, 6206, 'lair_invisible', '1'
    UNION ALL SELECT 82064, 6206, 'lair_wave_size', '2'
    UNION ALL SELECT 82065, 6206, 'lair_passive_waves', '3'
    UNION ALL SELECT 82066, 6206, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82067, 6206, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82068, 6206, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82069, 6206, 'creature_xp', '0'
    UNION ALL SELECT 82070, 6206, 'creature_health', '1000'
    UNION ALL SELECT 82071, 6206, 'creature_strength', '1000'
    UNION ALL SELECT 82072, 6206, 'creature_constitution', '1000'
    UNION ALL SELECT 82073, 6207, 'lair_cell', '1189181'
    UNION ALL SELECT 82074, 6207, 'lair_fix_position', '1'
    UNION ALL SELECT 82075, 6207, 'lair_invisible', '1'
    UNION ALL SELECT 82076, 6207, 'lair_wave_size', '2'
    UNION ALL SELECT 82077, 6207, 'lair_passive_waves', '3'
    UNION ALL SELECT 82078, 6207, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82079, 6207, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82080, 6207, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82081, 6207, 'creature_xp', '0'
    UNION ALL SELECT 82082, 6207, 'creature_health', '1000'
    UNION ALL SELECT 82083, 6207, 'creature_strength', '1000'
    UNION ALL SELECT 82084, 6207, 'creature_constitution', '1000'
    UNION ALL SELECT 82085, 6208, 'lair_cell', '1189182'
    UNION ALL SELECT 82086, 6208, 'lair_fix_position', '1'
    UNION ALL SELECT 82087, 6208, 'lair_invisible', '1'
    UNION ALL SELECT 82088, 6208, 'lair_wave_size', '2'
    UNION ALL SELECT 82089, 6208, 'lair_passive_waves', '3'
    UNION ALL SELECT 82090, 6208, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82091, 6208, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82092, 6208, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82093, 6208, 'creature_xp', '0'
    UNION ALL SELECT 82094, 6208, 'creature_health', '1000'
    UNION ALL SELECT 82095, 6208, 'creature_strength', '1000'
    UNION ALL SELECT 82096, 6208, 'creature_constitution', '1000'
    UNION ALL SELECT 82097, 6209, 'lair_cell', '1189183'
    UNION ALL SELECT 82098, 6209, 'lair_fix_position', '1'
    UNION ALL SELECT 82099, 6209, 'lair_invisible', '1'
    UNION ALL SELECT 82100, 6209, 'lair_wave_size', '2'
    UNION ALL SELECT 82101, 6209, 'lair_passive_waves', '3'
    UNION ALL SELECT 82102, 6209, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82103, 6209, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82104, 6209, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82105, 6209, 'creature_xp', '0'
    UNION ALL SELECT 82106, 6209, 'creature_health', '1000'
    UNION ALL SELECT 82107, 6209, 'creature_strength', '1000'
    UNION ALL SELECT 82108, 6209, 'creature_constitution', '1000'
    UNION ALL SELECT 82109, 6210, 'lair_cell', '1189184'
    UNION ALL SELECT 82110, 6210, 'lair_fix_position', '1'
    UNION ALL SELECT 82111, 6210, 'lair_invisible', '1'
    UNION ALL SELECT 82112, 6210, 'lair_wave_size', '2'
    UNION ALL SELECT 82113, 6210, 'lair_passive_waves', '3'
    UNION ALL SELECT 82114, 6210, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82115, 6210, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82116, 6210, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82117, 6210, 'creature_xp', '0'
    UNION ALL SELECT 82118, 6210, 'creature_health', '1000'
    UNION ALL SELECT 82119, 6210, 'creature_strength', '1000'
    UNION ALL SELECT 82120, 6210, 'creature_constitution', '1000'
    UNION ALL SELECT 82121, 6211, 'lair_cell', '1189185'
    UNION ALL SELECT 82122, 6211, 'lair_fix_position', '1'
    UNION ALL SELECT 82123, 6211, 'lair_invisible', '1'
    UNION ALL SELECT 82124, 6211, 'lair_wave_size', '2'
    UNION ALL SELECT 82125, 6211, 'lair_passive_waves', '3'
    UNION ALL SELECT 82126, 6211, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 82127, 6211, 'lair_creatures_max_spawn_distance', '1'
    UNION ALL SELECT 82128, 6211, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 82129, 6211, 'creature_xp', '0'
    UNION ALL SELECT 82130, 6211, 'creature_health', '1000'
    UNION ALL SELECT 82131, 6211, 'creature_strength', '1000'
    UNION ALL SELECT 82132, 6211, 'creature_constitution', '1000'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
