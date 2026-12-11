-- Campfires for the five larger camps, and their control panels moved clear
-- of the camps' furniture (KNOWN_ISSUES #43, after the basic camp's 111-115).
--
-- Placed on the VM (Dec 2026): the improved camp's own pieces were right but
-- it had no fire; only the basic camp had a campfire row. Each camp's pieces
-- come from its POI's clientdata/poi/shared_scout_camp_s<n>.cdf (Publish 14);
-- structure types 2-6 are s1-s5. In each camp's frame (x, z in metres):
--   s1 Elite: kitchen pots at (-1.1, 0.1)-(-1.0, 0.4), a stove (-0.6, -0.8),
--     cots (1.8, 1.7) and (0.9, 2.6), tents (-5.2, 0.7) and (3.0, -3.5).
--   s2 Improved: four chairs, at (-2.2, -0.4), (0.7, -2.9), (1.9, -2.4) and
--     (2.6, -1.3), all facing the camp's origin; three tents, four cots.
--   s3 Luxury: a cook set (-0.2, 0.4) and a stove (0.5, 0.6) at the centre.
--   s4 multi: a pavilion at (0.7, -0.2), over the centre.
--   s5 Quality: a pavilion (0.4, 3.2) and its own cooking fire, a roasting
--     spit (camp_spit_s3) at (3.1, -4.6): it gets no campfire.
--
-- RECONSTRUCTED: each fire is the clear ground nearest the camp's centre,
-- as clear of the client's pieces as the basic camp's fire is (beside its
-- kitchen, as there); the improved camp's is where its chairs face. Each
-- control panel stands 2.2-3.5 m from the fire, clear of the furniture,
-- facing the fire (the Quality camp's faces its centre). A yaw h is
-- (0, sin(h/2), 0, cos(h/2)), facing (sin h, cos h), as the chairs show.

-- Elite (s1): campfire at (0.3, 0.4).
INSERT INTO swganh.structure_item_template
  (structure_id, cell, item_type, relX, relY, relZ, dirX, dirY, dirZ, dirW, tan_type, rekW)
SELECT 2, 0, 369, 0.3, 0, 0.4, 0, 0, 0, 1, 7, 0
  FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM swganh.structure_item_template
                              WHERE structure_id = 2 AND item_type = 369);

-- Elite (s1): control panel at (-1.4, 2.4), facing 140 degrees.
UPDATE swganh.structure_item_template
  SET relX = -1.4, relY = 0, relZ = 2.4, dirX = 0, dirY = 0.939, dirZ = 0, dirW = 0.345
  WHERE structure_id = 2 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');

-- Improved (s2): campfire at (0.0, 0.0).
INSERT INTO swganh.structure_item_template
  (structure_id, cell, item_type, relX, relY, relZ, dirX, dirY, dirZ, dirW, tan_type, rekW)
SELECT 3, 0, 369, 0.0, 0, 0.0, 0, 0, 0, 1, 7, 0
  FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM swganh.structure_item_template
                              WHERE structure_id = 3 AND item_type = 369);

-- Improved (s2): control panel at (-1.2, -2.3), facing 28 degrees.
UPDATE swganh.structure_item_template
  SET relX = -1.2, relY = 0, relZ = -2.3, dirX = 0, dirY = 0.238, dirZ = 0, dirW = 0.971
  WHERE structure_id = 3 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');

-- Luxury (s3): campfire at (-0.3, -0.6).
INSERT INTO swganh.structure_item_template
  (structure_id, cell, item_type, relX, relY, relZ, dirX, dirY, dirZ, dirW, tan_type, rekW)
SELECT 4, 0, 369, -0.3, 0, -0.6, 0, 0, 0, 1, 7, 0
  FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM swganh.structure_item_template
                              WHERE structure_id = 4 AND item_type = 369);

-- Luxury (s3): control panel at (0.7, -3.0), facing -23 degrees.
UPDATE swganh.structure_item_template
  SET relX = 0.7, relY = 0, relZ = -3.0, dirX = 0, dirY = -0.196, dirZ = 0, dirW = 0.981
  WHERE structure_id = 4 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');

-- multi (s4): campfire at (-3.2, 0.6).
INSERT INTO swganh.structure_item_template
  (structure_id, cell, item_type, relX, relY, relZ, dirX, dirY, dirZ, dirW, tan_type, rekW)
SELECT 5, 0, 369, -3.2, 0, 0.6, 0, 0, 0, 1, 7, 0
  FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM swganh.structure_item_template
                              WHERE structure_id = 5 AND item_type = 369);

-- multi (s4): control panel at (-3.2, 3.2), facing 180 degrees.
UPDATE swganh.structure_item_template
  SET relX = -3.2, relY = 0, relZ = 3.2, dirX = 0, dirY = 1.0, dirZ = 0, dirW = 0.0
  WHERE structure_id = 5 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');

-- Quality (s5): control panel at (2.4, -1.8), facing -53 degrees.
UPDATE swganh.structure_item_template
  SET relX = 2.4, relY = 0, relZ = -1.8, dirX = 0, dirY = -0.447, dirZ = 0, dirW = 0.894
  WHERE structure_id = 6 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');
