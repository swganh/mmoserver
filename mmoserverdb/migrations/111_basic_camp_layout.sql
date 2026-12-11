-- The basic camp's own pieces, in the camp's frame (KNOWN_ISSUES #43).
--
-- The client builds the camp from object/building/poi/shared_scout_camp_s0.iff,
-- whose clientdata/poi/shared_scout_camp_s0.cdf (Publish 14) places, from the
-- camp's origin (x, z in metres, yaw in degrees):
--   cot            (-0.86,  1.11)  -46.4
--   kitchen pot 1  ( 0.40,  0.55)   18.9
--   kitchen pot 2  ( 0.69,  0.33) -140.4
--   portable stove ( 1.09, -0.07)  -92.8
--   tent           ( 4.69,  1.02) -106.0
--   camp light     ( 2.50, -1.94)  -13.2
--   camp light     ( 1.44,  2.47)  165.0
-- The campfire, the chair and the control panel are the server's. The
-- server now places the camp unturned, so these rows are offsets in that
-- frame (ScoutManager::createCamp).
--
-- RECONSTRUCTED: the spots below are chosen to match a 2003 screenshot of a
-- basic camp (the swganh wiki's Camping (Skill Modifier) page): the fire in
-- front of the tent beside the pots and the cot, a chair beside the fire
-- facing it, clear of the client's pieces. The control panel stands at the
-- front, facing out of the camp. A yaw h is the quaternion (0, sin(h/2), 0,
-- cos(h/2)), facing (sin h, cos h).

-- Campfire: (0.2, 1.8), unturned.
UPDATE swganh.structure_item_template
  SET relX = 0.2, relY = 0, relZ = 1.8, dirX = 0, dirY = 0, dirZ = 0, dirW = 1
  WHERE structure_id = 1 AND item_type = 369;

-- Chair: (-0.6, 2.6), facing the fire (135 degrees).
UPDATE swganh.structure_item_template
  SET relX = -0.6, relY = 0, relZ = 2.6, dirX = 0, dirY = 0.924, dirZ = 0, dirW = 0.383
  WHERE structure_id = 1 AND item_type = 2768;

-- Control panel: (-1.0, -1.5), facing out (-90 degrees).
UPDATE swganh.structure_item_template
  SET relX = -1.0, relY = 0, relZ = -1.5, dirX = 0, dirY = -0.707, dirZ = 0, dirW = 0.707
  WHERE structure_id = 1 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');
