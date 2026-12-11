-- The basic camp's control panel, at the spot chosen in game
-- (KNOWN_ISSUES #43, after migration 114).
--
-- Placed on the VM (Dec 2026): at (2.3, 0.3) it stood against the tent's
-- wall. The tester stood where it belongs and read the spot from the
-- client's debug window: world (6138.2, 4004.7), facing -112 degrees, with
-- the camp's centre at (6136.12, 4003.38) (from the panel's position). In
-- the camp's frame that is (2.1, 1.3), before the tent toward its door.
-- It turns toward the fire (-0.3, -0.5), about -127 degrees; -120 is used.
UPDATE swganh.structure_item_template
  SET relX = 2.1, relY = 0, relZ = 1.3, dirX = 0, dirY = -0.866, dirZ = 0, dirW = 0.5
  WHERE structure_id = 1 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');
