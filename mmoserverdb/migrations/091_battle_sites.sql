--     python3 tools/reference/battle_sites_sql.py > mmoserverdb/migrations/091_battle_sites.sql
-- 
-- The battle sites are in the base data's map regions (planet_regions, from
-- the client's region files): "TuskenVsJawaBattle" on Tatooine, "Night Sister
-- vs Mountain Clan battlefield" on Dathomir, and others whose sides have no
-- templates yet (Imperial vs Gungan on Naboo; Imperial vs Rebel and Corsec vs
-- Flail on Talus; Poacher vs Creature on Rori). Each side gets half the
-- battlefield (its own spawn area, west or east of the centre) and lairs
-- whose creatures attack the other side on sight (lair_enemies: the other
-- side's social group); both sides replace their dead, so the battle goes on
-- while players are near (creatures sleep when none are). Who fights is the
-- place's people, from the templates already made; how many, and the mix,
-- are reconstructed: data to tune.
-- 
-- Written by tools/reference/battle_sites_sql.py; edit that, not this.
--
--   Tatooine, TuskenVsJawaBattle (300 m):
--     west Tusken Raider          3 x tusken_raider, tusken_sniper, tusken_commoner, tusken_captain; against Jawa
--     east Jawa                   4 x jawa, jawa_henchman, jawa_smuggler, jawa_thief, jawa_engineer, jawa_healer; 1 x jawa_leader, jawa_warlord; against Tusken Raider
--   Dathomir, Night Sister vs Mountain Clan battlefield (400 m):
--     west Nightsister            3 x nightsister_sentry, nightsister_initiate, nightsister_ranger, nightsister_stalker; 1 x nightsister_rancor_tamer, nightsister_rancor; against Singing Mountain clan
--     east Singing Mountain clan  3 x singing_mountain_clan_sentry, singing_mtn_clan_initiate, singing_mtn_clan_scout, singing_mtn_clan_huntress; 1 x singing_mtn_clan_rancor_tamer, singing_mountain_clan_rancor, singing_mtn_clan_dragoon; against Nightsister
--

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.attributes (name, internal, attribute_internal_description)
  VALUES ('lair_enemies', 1, 'A battle: the social groups its creatures attack on sight, separated by commas');

-- Each side's half of its battlefield.
INSERT IGNORE INTO swganh.spawns (id, spawn_x, spawn_z, spawn_width, spawn_length, spawn_planet, spawn_density)
  SELECT 927, x - 150 + 0, z - 150, 150, 300, 8, 1 FROM swganh.planet_regions WHERE planet_id = 8 AND region_name = 'TuskenVsJawaBattle'
  UNION ALL SELECT 928, x - 150 + 150, z - 150, 150, 300, 8, 1 FROM swganh.planet_regions WHERE planet_id = 8 AND region_name = 'TuskenVsJawaBattle'
  UNION ALL SELECT 929, x - 200 + 0, z - 200, 200, 400, 2, 1 FROM swganh.planet_regions WHERE planet_id = 2 AND region_name = 'Night Sister vs Mountain Clan battlefield'
  UNION ALL SELECT 930, x - 200 + 200, z - 200, 200, 400, 2, 1 FROM swganh.planet_regions WHERE planet_id = 2 AND region_name = 'Night Sister vs Mountain Clan battlefield';

INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)
  VALUES (6401, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6402, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6403, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6404, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6405, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6406, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6407, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)
  SELECT 1501, 6401, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_raider')
  UNION ALL SELECT 1502, 6401, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_sniper')
  UNION ALL SELECT 1503, 6401, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_commoner')
  UNION ALL SELECT 1504, 6401, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'tusken_captain')
  UNION ALL SELECT 1505, 6402, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa')
  UNION ALL SELECT 1506, 6402, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa_henchman')
  UNION ALL SELECT 1507, 6402, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa_smuggler')
  UNION ALL SELECT 1508, 6402, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa_thief')
  UNION ALL SELECT 1509, 6402, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa_engineer')
  UNION ALL SELECT 1510, 6402, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa_healer')
  UNION ALL SELECT 1511, 6403, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa_leader')
  UNION ALL SELECT 1512, 6403, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'jawa_warlord')
  UNION ALL SELECT 1513, 6404, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'nightsister_sentry')
  UNION ALL SELECT 1514, 6404, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'nightsister_initiate')
  UNION ALL SELECT 1515, 6404, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'nightsister_ranger')
  UNION ALL SELECT 1516, 6404, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'nightsister_stalker')
  UNION ALL SELECT 1517, 6405, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'nightsister_rancor_tamer')
  UNION ALL SELECT 1518, 6405, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'nightsister_rancor')
  UNION ALL SELECT 1519, 6406, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'singing_mountain_clan_sentry')
  UNION ALL SELECT 1520, 6406, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'singing_mtn_clan_initiate')
  UNION ALL SELECT 1521, 6406, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'singing_mtn_clan_scout')
  UNION ALL SELECT 1522, 6406, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'singing_mtn_clan_huntress')
  UNION ALL SELECT 1523, 6407, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'singing_mtn_clan_rancor_tamer')
  UNION ALL SELECT 1524, 6407, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'singing_mountain_clan_rancor')
  UNION ALL SELECT 1525, 6407, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'singing_mtn_clan_dragoon');

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES
  (6401, 927, 9, 1, 6401, 6401, 3, 0, 0, 0, 1, 0),
  (6402, 928, 9, 1, 6402, 6402, 4, 0, 0, 0, 1, 0),
  (6403, 928, 9, 1, 6403, 6403, 1, 0, 0, 0, 1, 0),
  (6404, 929, 9, 1, 6404, 6404, 3, 0, 0, 0, 1, 0),
  (6405, 929, 9, 1, 6405, 6405, 1, 0, 0, 0, 1, 0),
  (6406, 930, 9, 1, 6406, 6406, 3, 0, 0, 0, 1, 0),
  (6407, 930, 9, 1, 6407, 6407, 1, 0, 0, 0, 1, 0);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 84001 AS id, 6401 AS lair_id, 'lair_fix_position' AS name, '0' AS value
    UNION ALL SELECT 84002, 6401, 'lair_at_poi', '1'
    UNION ALL SELECT 84003, 6401, 'lair_invisible', '1'
    UNION ALL SELECT 84004, 6401, 'lair_enemies', 'Jawa'
    UNION ALL SELECT 84005, 6401, 'lair_wave_size', '4'
    UNION ALL SELECT 84006, 6401, 'lair_passive_waves', '3'
    UNION ALL SELECT 84007, 6401, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84008, 6401, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84009, 6401, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84010, 6401, 'creature_xp', '0'
    UNION ALL SELECT 84011, 6401, 'creature_health', '1000'
    UNION ALL SELECT 84012, 6401, 'creature_strength', '1000'
    UNION ALL SELECT 84013, 6401, 'creature_constitution', '1000'
    UNION ALL SELECT 84014, 6402, 'lair_fix_position', '0'
    UNION ALL SELECT 84015, 6402, 'lair_at_poi', '1'
    UNION ALL SELECT 84016, 6402, 'lair_invisible', '1'
    UNION ALL SELECT 84017, 6402, 'lair_enemies', 'Tusken Raider'
    UNION ALL SELECT 84018, 6402, 'lair_wave_size', '4'
    UNION ALL SELECT 84019, 6402, 'lair_passive_waves', '3'
    UNION ALL SELECT 84020, 6402, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84021, 6402, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84022, 6402, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84023, 6402, 'creature_xp', '0'
    UNION ALL SELECT 84024, 6402, 'creature_health', '1000'
    UNION ALL SELECT 84025, 6402, 'creature_strength', '1000'
    UNION ALL SELECT 84026, 6402, 'creature_constitution', '1000'
    UNION ALL SELECT 84027, 6403, 'lair_fix_position', '0'
    UNION ALL SELECT 84028, 6403, 'lair_at_poi', '1'
    UNION ALL SELECT 84029, 6403, 'lair_invisible', '1'
    UNION ALL SELECT 84030, 6403, 'lair_enemies', 'Tusken Raider'
    UNION ALL SELECT 84031, 6403, 'lair_wave_size', '4'
    UNION ALL SELECT 84032, 6403, 'lair_passive_waves', '3'
    UNION ALL SELECT 84033, 6403, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84034, 6403, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84035, 6403, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84036, 6403, 'creature_xp', '0'
    UNION ALL SELECT 84037, 6403, 'creature_health', '1000'
    UNION ALL SELECT 84038, 6403, 'creature_strength', '1000'
    UNION ALL SELECT 84039, 6403, 'creature_constitution', '1000'
    UNION ALL SELECT 84040, 6404, 'lair_fix_position', '0'
    UNION ALL SELECT 84041, 6404, 'lair_at_poi', '1'
    UNION ALL SELECT 84042, 6404, 'lair_invisible', '1'
    UNION ALL SELECT 84043, 6404, 'lair_enemies', 'Singing Mountain clan'
    UNION ALL SELECT 84044, 6404, 'lair_wave_size', '4'
    UNION ALL SELECT 84045, 6404, 'lair_passive_waves', '3'
    UNION ALL SELECT 84046, 6404, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84047, 6404, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84048, 6404, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84049, 6404, 'creature_xp', '0'
    UNION ALL SELECT 84050, 6404, 'creature_health', '1000'
    UNION ALL SELECT 84051, 6404, 'creature_strength', '1000'
    UNION ALL SELECT 84052, 6404, 'creature_constitution', '1000'
    UNION ALL SELECT 84053, 6405, 'lair_fix_position', '0'
    UNION ALL SELECT 84054, 6405, 'lair_at_poi', '1'
    UNION ALL SELECT 84055, 6405, 'lair_invisible', '1'
    UNION ALL SELECT 84056, 6405, 'lair_enemies', 'Singing Mountain clan'
    UNION ALL SELECT 84057, 6405, 'lair_wave_size', '4'
    UNION ALL SELECT 84058, 6405, 'lair_passive_waves', '3'
    UNION ALL SELECT 84059, 6405, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84060, 6405, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84061, 6405, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84062, 6405, 'creature_xp', '0'
    UNION ALL SELECT 84063, 6405, 'creature_health', '1000'
    UNION ALL SELECT 84064, 6405, 'creature_strength', '1000'
    UNION ALL SELECT 84065, 6405, 'creature_constitution', '1000'
    UNION ALL SELECT 84066, 6406, 'lair_fix_position', '0'
    UNION ALL SELECT 84067, 6406, 'lair_at_poi', '1'
    UNION ALL SELECT 84068, 6406, 'lair_invisible', '1'
    UNION ALL SELECT 84069, 6406, 'lair_enemies', 'Nightsister'
    UNION ALL SELECT 84070, 6406, 'lair_wave_size', '4'
    UNION ALL SELECT 84071, 6406, 'lair_passive_waves', '3'
    UNION ALL SELECT 84072, 6406, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84073, 6406, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84074, 6406, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84075, 6406, 'creature_xp', '0'
    UNION ALL SELECT 84076, 6406, 'creature_health', '1000'
    UNION ALL SELECT 84077, 6406, 'creature_strength', '1000'
    UNION ALL SELECT 84078, 6406, 'creature_constitution', '1000'
    UNION ALL SELECT 84079, 6407, 'lair_fix_position', '0'
    UNION ALL SELECT 84080, 6407, 'lair_at_poi', '1'
    UNION ALL SELECT 84081, 6407, 'lair_invisible', '1'
    UNION ALL SELECT 84082, 6407, 'lair_enemies', 'Nightsister'
    UNION ALL SELECT 84083, 6407, 'lair_wave_size', '4'
    UNION ALL SELECT 84084, 6407, 'lair_passive_waves', '3'
    UNION ALL SELECT 84085, 6407, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84086, 6407, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84087, 6407, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84088, 6407, 'creature_xp', '0'
    UNION ALL SELECT 84089, 6407, 'creature_health', '1000'
    UNION ALL SELECT 84090, 6407, 'creature_strength', '1000'
    UNION ALL SELECT 84091, 6407, 'creature_constitution', '1000'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
