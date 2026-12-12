-- The larger camps' names, and the fires and chairs their pictures show
-- (KNOWN_ISSUES #43, after migration 118).
--
-- Names. Ordered by the skill each kit needs (structure_deed_data), the
-- kits place the camps' layouts in order: Basic (Novice Scout) s0, Multi
-- (Camping II) s1, Improved (Camping IV) s2, Quality (Novice Ranger) s3,
-- Elite (Ranger tracking II) s4, Luxury (Ranger tracking IV) s5, and the
-- swganh wiki's period screenshots (Camping (Skill Modifier): High Quality,
-- Field Base, High Tech Field Base) match s3, s4 and s5 by their pieces.
-- So the deeds are right, but four camps' names, which the control panel
-- shows, were on the wrong layouts. They follow the kits now.
UPDATE swganh.structure_type_data SET name = 'multi camp',   stf_name = 'camp_multi',   stf_file = 'item_n' WHERE type = 2;
UPDATE swganh.structure_type_data SET name = 'Quality Camp', stf_name = 'quality_name', stf_file = 'camp'   WHERE type = 4;
UPDATE swganh.structure_type_data SET name = 'Elite Camp',   stf_name = 'elite_name',   stf_file = 'camp'   WHERE type = 5;
UPDATE swganh.structure_type_data SET name = 'Luxury Camp',  stf_name = 'luxury_name',  stf_file = 'camp'   WHERE type = 6;

-- Chairs and a fire. The .cdf files have none of these for s3 and s5 (only
-- s2, the improved camp, has chairs: migration 117), but the screenshots
-- show them, so they were the server's:
--   High Quality (s3, type 4): its fire in the middle ringed by folding
--     chairs. Six camp_chair_s1 (2768) stand 1.8 m round migration 116's fire
--     (-0.3, -0.6), clear of the cook set (-0.24, 0.39) and stove
--     (0.48, 0.63), each facing the fire.
--   High Tech Field Base (s5, type 6): white chairs round its two round
--     tables, (-4.05, -0.22) and (-2.99, 3.45), and a campfire with smoke
--     near them (its roasting spit, (3.09, -4.64), is well away). Four
--     camp_chair_s3 (2770) stand 1 m round each table, facing it, and a
--     campfire at (-1.5, -1.0), 2.7 m from the nearer table.
-- RECONSTRUCTED: the counts and spots are read from the screenshots.
-- A yaw h is (0, sin(h/2), 0, cos(h/2)), facing (sin h, cos h).
INSERT INTO swganh.structure_item_template
  (structure_id, cell, item_type, relX, relY, relZ, dirX, dirY, dirZ, dirW, tan_type, rekW)
SELECT * FROM (
  SELECT 4 AS structure_id, 0 AS cell, 2768 AS item_type, 1.39 AS relX, 0 AS relY, 0.02 AS relZ, 0 AS dirX, -0.819 AS dirY, 0 AS dirZ, 0.574 AS dirW, 7 AS tan_type, 0 AS rekW
  UNION ALL SELECT 4, 0, 2768, 1.26, 0, -1.50, 0, -0.500, 0, 0.866, 7, 0
  UNION ALL SELECT 4, 0, 2768, 0.01, 0, -2.37, 0, -0.087, 0, 0.996, 7, 0
  UNION ALL SELECT 4, 0, 2768, -1.46, 0, -1.98, 0, 0.342, 0, 0.940, 7, 0
  UNION ALL SELECT 4, 0, 2768, -2.10, 0, -0.60, 0, 0.707, 0, 0.707, 7, 0
  UNION ALL SELECT 4, 0, 2768, -1.46, 0, 0.78, 0, 0.940, 0, 0.342, 7, 0
  UNION ALL SELECT 6, 0, 2770, -3.34, 0, 0.49, 0, -0.924, 0, 0.383, 7, 0
  UNION ALL SELECT 6, 0, 2770, -3.34, 0, -0.93, 0, -0.383, 0, 0.924, 7, 0
  UNION ALL SELECT 6, 0, 2770, -4.76, 0, -0.93, 0, 0.383, 0, 0.924, 7, 0
  UNION ALL SELECT 6, 0, 2770, -4.76, 0, 0.49, 0, 0.924, 0, 0.383, 7, 0
  UNION ALL SELECT 6, 0, 2770, -2.28, 0, 4.16, 0, -0.924, 0, 0.383, 7, 0
  UNION ALL SELECT 6, 0, 2770, -2.28, 0, 2.74, 0, -0.383, 0, 0.924, 7, 0
  UNION ALL SELECT 6, 0, 2770, -3.70, 0, 2.74, 0, 0.383, 0, 0.924, 7, 0
  UNION ALL SELECT 6, 0, 2770, -3.70, 0, 4.16, 0, 0.924, 0, 0.383, 7, 0
) chairs
WHERE NOT EXISTS (SELECT 1 FROM swganh.structure_item_template
                  WHERE structure_id IN (4, 6) AND item_type IN (2768, 2770));

INSERT INTO swganh.structure_item_template
  (structure_id, cell, item_type, relX, relY, relZ, dirX, dirY, dirZ, dirW, tan_type, rekW)
SELECT 6, 0, 369, -1.5, 0, -1.0, 0, 0, 0, 1, 7, 0
  FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM swganh.structure_item_template
                              WHERE structure_id = 6 AND item_type = 369);
