-- The basic camp's control panel, moved in to just in front of the tent
-- (KNOWN_ISSUES #43, after migration 113).
--
-- Placed on the VM (Dec 2026): at (-2.5, -1.0) the panel stood well out in
-- front of the camp; in a 2005 screenshot of a camp it stands close in, just
-- in front of the tent. The tent is at (4.69, 1.02) in the camp's frame, its
-- front toward -x between the two camp lights (2.50, -1.94) and
-- (1.44, 2.47); the stove is at (1.09, -0.07).
--
-- RECONSTRUCTED: (2.3, 0.3), before the tent's door and clear of the stove,
-- facing out of the camp toward the fire (-90 degrees, as before).
UPDATE swganh.structure_item_template
  SET relX = 2.3, relY = 0, relZ = 0.3, dirX = 0, dirY = -0.707, dirZ = 0, dirW = 0.707
  WHERE structure_id = 1 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');
