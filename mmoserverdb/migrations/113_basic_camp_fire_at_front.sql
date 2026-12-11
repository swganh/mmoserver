-- The basic camp's fire, chair and control panel, moved to the front of
-- the camp (KNOWN_ISSUES #43, after migrations 111 and 112).
--
-- Placed on the VM (Dec 2026), the client's pieces stood at the .cdf's
-- offsets (migration 111 lists them) but the cot is longer than allowed for:
-- it runs from the camp's front left almost to the back camp light, so the
-- fire at (0.8, 1.5) still touched its end. The open ground is at the front,
-- between the stove (1.09, -0.07), the pots and the cot's near end.
--
-- RECONSTRUCTED, as in 111, after the 2003 screenshot (the swganh wiki): the
-- fire at the front of the camp with a pot behind it and the cot to its
-- left, the chair to its right facing it; the control panel further out, at
-- the front, facing out of the camp. The tent is at +x, the camp's back.

-- Campfire: (-0.3, -0.5).
UPDATE swganh.structure_item_template
  SET relX = -0.3, relY = 0, relZ = -0.5, dirX = 0, dirY = 0, dirZ = 0, dirW = 1
  WHERE structure_id = 1 AND item_type = 369;

-- Chair: (0.6, -1.4), facing the fire (-45 degrees).
UPDATE swganh.structure_item_template
  SET relX = 0.6, relY = 0, relZ = -1.4, dirX = 0, dirY = -0.383, dirZ = 0, dirW = 0.924
  WHERE structure_id = 1 AND item_type = 2768;

-- Control panel: (-2.5, -1.0), facing out (-90 degrees).
UPDATE swganh.structure_item_template
  SET relX = -2.5, relY = 0, relZ = -1.0, dirX = 0, dirY = -0.707, dirZ = 0, dirW = 0.707
  WHERE structure_id = 1 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');
