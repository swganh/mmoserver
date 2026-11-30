-- More battle sites (docs/SPAWNS.md; migration 091 has the first). Written by
-- tools/reference/battle_sites_sql.py --batch 093; edit that, not this.
--
--   Rori, Poacher vs. Creature Battle (400 m):
--     west Mercenary              4 x hunter; against Jax,Squall,Vir Vur,kai tok
--     east Jax,Squall,Vir Vur,kai tok 1 x bearded_jax; 1 x squall_male; 1 x vir_vur; 1 x female_kai_tok; against Mercenary
--

SET FOREIGN_KEY_CHECKS = 0;

-- The NPCs this batch makes (An Empire Divided's table, prima_ed/npcs.csv).
INSERT IGNORE INTO swganh.non_persistent_npcs
  (id, family, species_id, loot_group_id, type, stf_variable_id, stf_file_id, level, faction, posture, moodID, state, scale)
  VALUES
  (12109, 8, 1, 1, 'object/mobile/shared_dressed_mercenary_weak_hum_m.iff', 'hunter', 'mob/creature_names', 9, 1, 0, 0, 0, 1);

INSERT IGNORE INTO swganh.non_persistent_npc_attributes (npc_id, attribute_id, value, `order`)
  SELECT v.npc_id, a.id, v.value, 0 FROM (
    SELECT 12109 AS npc_id, 'creature_health' AS name, '755' AS value
    UNION ALL SELECT 12109, 'creature_strength', '755'
    UNION ALL SELECT 12109, 'creature_constitution', '755'
    UNION ALL SELECT 12109, 'creature_action', '755'
    UNION ALL SELECT 12109, 'creature_quickness', '755'
    UNION ALL SELECT 12109, 'creature_stamina', '755'
    UNION ALL SELECT 12109, 'creature_mind', '755'
    UNION ALL SELECT 12109, 'creature_focus', '755'
    UNION ALL SELECT 12109, 'creature_willpower', '755'
    UNION ALL SELECT 12109, 'creature_ham_min', '680'
    UNION ALL SELECT 12109, 'creature_ham_max', '830'
    UNION ALL SELECT 12109, 'creature_tohit', '27'
    UNION ALL SELECT 12109, 'creature_damage_min', '80'
    UNION ALL SELECT 12109, 'creature_damage_max', '90'
    UNION ALL SELECT 12109, 'creature_xp', '292'
    UNION ALL SELECT 12109, 'creature_social_group', 'Mercenary'
    UNION ALL SELECT 12109, 'killer', '0'
    UNION ALL SELECT 12109, 'Pack', '1'
    UNION ALL SELECT 12109, 'Herd', '0'
    UNION ALL SELECT 12109, 'stalking', '1'
    UNION ALL SELECT 12109, 'creature_is_aggressive', '0'
    UNION ALL SELECT 12109, 'creature_group_assist', '1'
    UNION ALL SELECT 12109, 'tamable', '0'
    UNION ALL SELECT 12109, 'creature_weapon', 'object/weapon/ranged/pistol/shared_pistol_dl44.iff'
    UNION ALL SELECT 12109, 'creature_humanoid', '1'
    UNION ALL SELECT 12109, 'creature_damage_max_range', '35'
    UNION ALL SELECT 12109, 'creature_is_roaming', '1'
    UNION ALL SELECT 12109, 'creature_roaming_delay', '30000'
    UNION ALL SELECT 12109, 'creature_roaming_speed', '1.0'
    UNION ALL SELECT 12109, 'creature_roaming_max_distance', '30.0'
  ) v JOIN swganh.attributes a ON a.name = v.name;

-- Each side's half of its battlefield.
INSERT IGNORE INTO swganh.spawns (id, spawn_x, spawn_z, spawn_width, spawn_length, spawn_planet, spawn_density)
  SELECT 933, x - 200 + 0, z - 200, 200, 400, 6, 1 FROM swganh.planet_regions WHERE planet_id = 6 AND region_name = 'Poacher vs. Creature Battle'
  UNION ALL SELECT 934, x - 200 + 200, z - 200, 200, 400, 6, 1 FROM swganh.planet_regions WHERE planet_id = 6 AND region_name = 'Poacher vs. Creature Battle';

INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)
  VALUES (6413, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6414, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6415, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6416, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', ''),
         (6417, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

INSERT IGNORE INTO swganh.creature_groups (id, creature_group_id, creature_id)
  SELECT 1541, 6413, 12109
  UNION ALL SELECT 1542, 6414, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'bearded_jax')
  UNION ALL SELECT 1543, 6415, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'squall_male')
  UNION ALL SELECT 1544, 6416, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'vir_vur')
  UNION ALL SELECT 1545, 6417, (SELECT MIN(id) FROM swganh.non_persistent_npcs WHERE family = 8 AND id >= 3001 AND id < 12001 AND stf_variable_id = 'female_kai_tok');

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES
  (6413, 933, 9, 1, 6413, 6413, 4, 0, 0, 0, 1, 0),
  (6414, 934, 9, 1, 6414, 6414, 1, 0, 0, 0, 1, 0),
  (6415, 934, 9, 1, 6415, 6415, 1, 0, 0, 0, 1, 0),
  (6416, 934, 9, 1, 6416, 6416, 1, 0, 0, 0, 1, 0),
  (6417, 934, 9, 1, 6417, 6417, 1, 0, 0, 0, 1, 0);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 84157 AS id, 6413 AS lair_id, 'lair_fix_position' AS name, '0' AS value
    UNION ALL SELECT 84158, 6413, 'lair_at_poi', '1'
    UNION ALL SELECT 84159, 6413, 'lair_invisible', '1'
    UNION ALL SELECT 84160, 6413, 'lair_enemies', 'Jax,Squall,Vir Vur,kai tok'
    UNION ALL SELECT 84161, 6413, 'lair_wave_size', '4'
    UNION ALL SELECT 84162, 6413, 'lair_passive_waves', '3'
    UNION ALL SELECT 84163, 6413, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84164, 6413, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84165, 6413, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84166, 6413, 'creature_xp', '0'
    UNION ALL SELECT 84167, 6413, 'creature_health', '1000'
    UNION ALL SELECT 84168, 6413, 'creature_strength', '1000'
    UNION ALL SELECT 84169, 6413, 'creature_constitution', '1000'
    UNION ALL SELECT 84170, 6414, 'lair_fix_position', '0'
    UNION ALL SELECT 84171, 6414, 'lair_at_poi', '1'
    UNION ALL SELECT 84172, 6414, 'lair_invisible', '1'
    UNION ALL SELECT 84173, 6414, 'lair_enemies', 'Mercenary'
    UNION ALL SELECT 84174, 6414, 'lair_wave_size', '4'
    UNION ALL SELECT 84175, 6414, 'lair_passive_waves', '3'
    UNION ALL SELECT 84176, 6414, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84177, 6414, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84178, 6414, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84179, 6414, 'creature_xp', '0'
    UNION ALL SELECT 84180, 6414, 'creature_health', '1000'
    UNION ALL SELECT 84181, 6414, 'creature_strength', '1000'
    UNION ALL SELECT 84182, 6414, 'creature_constitution', '1000'
    UNION ALL SELECT 84183, 6415, 'lair_fix_position', '0'
    UNION ALL SELECT 84184, 6415, 'lair_at_poi', '1'
    UNION ALL SELECT 84185, 6415, 'lair_invisible', '1'
    UNION ALL SELECT 84186, 6415, 'lair_enemies', 'Mercenary'
    UNION ALL SELECT 84187, 6415, 'lair_wave_size', '4'
    UNION ALL SELECT 84188, 6415, 'lair_passive_waves', '3'
    UNION ALL SELECT 84189, 6415, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84190, 6415, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84191, 6415, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84192, 6415, 'creature_xp', '0'
    UNION ALL SELECT 84193, 6415, 'creature_health', '1000'
    UNION ALL SELECT 84194, 6415, 'creature_strength', '1000'
    UNION ALL SELECT 84195, 6415, 'creature_constitution', '1000'
    UNION ALL SELECT 84196, 6416, 'lair_fix_position', '0'
    UNION ALL SELECT 84197, 6416, 'lair_at_poi', '1'
    UNION ALL SELECT 84198, 6416, 'lair_invisible', '1'
    UNION ALL SELECT 84199, 6416, 'lair_enemies', 'Mercenary'
    UNION ALL SELECT 84200, 6416, 'lair_wave_size', '4'
    UNION ALL SELECT 84201, 6416, 'lair_passive_waves', '3'
    UNION ALL SELECT 84202, 6416, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84203, 6416, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84204, 6416, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84205, 6416, 'creature_xp', '0'
    UNION ALL SELECT 84206, 6416, 'creature_health', '1000'
    UNION ALL SELECT 84207, 6416, 'creature_strength', '1000'
    UNION ALL SELECT 84208, 6416, 'creature_constitution', '1000'
    UNION ALL SELECT 84209, 6417, 'lair_fix_position', '0'
    UNION ALL SELECT 84210, 6417, 'lair_at_poi', '1'
    UNION ALL SELECT 84211, 6417, 'lair_invisible', '1'
    UNION ALL SELECT 84212, 6417, 'lair_enemies', 'Mercenary'
    UNION ALL SELECT 84213, 6417, 'lair_wave_size', '4'
    UNION ALL SELECT 84214, 6417, 'lair_passive_waves', '3'
    UNION ALL SELECT 84215, 6417, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 84216, 6417, 'lair_creatures_max_spawn_distance', '20'
    UNION ALL SELECT 84217, 6417, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 84218, 6417, 'creature_xp', '0'
    UNION ALL SELECT 84219, 6417, 'creature_health', '1000'
    UNION ALL SELECT 84220, 6417, 'creature_strength', '1000'
    UNION ALL SELECT 84221, 6417, 'creature_constitution', '1000'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
