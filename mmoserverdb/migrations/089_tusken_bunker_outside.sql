-- Tuskens around the Tusken bunker (docs/SPAWNS.md): its courtyard's pair
-- (087) looked sparse from outside. 3 wandering groups of three, the
-- bunker's low rooms' mix (commoners, raiders and snipers, group 6201), placed
-- at random in a 200 m square centred on the bunker (spawn area 926) as the
-- points of interest's lairs are (073: lair_at_poi). Reconstructed, and data
-- to tune: how many, and who. Written by tools/reference/tusken_bunker_sql.py
-- --outside; edit that, not this.

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.spawns (id, spawn_x, spawn_z, spawn_width, spawn_length, spawn_planet, spawn_density)
  SELECT 926, x - 100, z - 100, 200, 200, 8, 1 FROM swganh.buildings WHERE id = 4235596;

INSERT IGNORE INTO swganh.lair_templates (id, lair_object_string, stf_name, stf_file, stf_detail_name, stf_detail_file)
  VALUES (6311, 'object/tangible/lair/base/shared_objective_banner_generic_1.iff', 'global_outlaw_neutral_none', 'lair_n', '', '');

INSERT IGNORE INTO swganh.lairs
  (id, creature_spawn_region, family, faction, lair_template, creature_group, count, spawn_x, spawn_y, spawn_z, spawn_dir_Y, spawn_dir_W)
  VALUES (6311, 926, 9, 1, 6311, 6201, 3, 0, 0, 0, 1, 0);

INSERT IGNORE INTO swganh.lair_attributes (id, lair_id, attribute_id, value, `order`)
  SELECT v.id, v.lair_id, a.id, v.value, 0 FROM (
    SELECT 83201 AS id, 6311 AS lair_id, 'lair_fix_position' AS name, '0' AS value
    UNION ALL SELECT 83202, 6311, 'lair_at_poi', '1'
    UNION ALL SELECT 83203, 6311, 'lair_invisible', '1'
    UNION ALL SELECT 83204, 6311, 'lair_wave_size', '3'
    UNION ALL SELECT 83205, 6311, 'lair_passive_waves', '3'
    UNION ALL SELECT 83206, 6311, 'lair_respawn_delay', '300000'
    UNION ALL SELECT 83207, 6311, 'lair_creatures_max_spawn_distance', '15'
    UNION ALL SELECT 83208, 6311, 'lair_creatures_respawn_delay', '60000'
    UNION ALL SELECT 83209, 6311, 'creature_xp', '0'
    UNION ALL SELECT 83210, 6311, 'creature_health', '1000'
    UNION ALL SELECT 83211, 6311, 'creature_strength', '1000'
    UNION ALL SELECT 83212, 6311, 'creature_constitution', '1000'
  ) v JOIN swganh.attributes a ON a.name = v.name;

SET FOREIGN_KEY_CHECKS = 1;
