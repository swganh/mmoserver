-- The Elite camp's fire at the spot chosen in game, and its control panel
-- beside it (KNOWN_ISSUES #43, after migration 116).
--
-- Placed on the VM (Dec 2026): migration 116's fire (0.3, 0.4), by the
-- camp's pots, was in the wrong place. The tester stood where it belongs and
-- read the client's debug window: world (6134.6, 4003.7); the camp's centre
-- was (6131.56, 4003.88) (from the fire's position), so in the camp's frame
-- (structure type 2, shared_scout_camp_s1) it is (3.0, -0.2), between the
-- cots (1.76, 1.72) and the tent (3.0, -3.53).
--
-- RECONSTRUCTED: the control panel moves from (-1.4, 2.4), now 5 m from the
-- fire, to (5.4, 0.8), 2.6 m from it and clear of the tents and cots,
-- facing the fire (-113 degrees).
UPDATE swganh.structure_item_template
  SET relX = 3.0, relY = 0, relZ = -0.2, dirX = 0, dirY = 0, dirZ = 0, dirW = 1
  WHERE structure_id = 2 AND item_type = 369;

UPDATE swganh.structure_item_template
  SET relX = 5.4, relY = 0, relZ = 0.8, dirX = 0, dirY = -0.834, dirZ = 0, dirW = 0.552
  WHERE structure_id = 2 AND tan_type = 4
    AND item_type = (SELECT id FROM swganh.terminal_types
                     WHERE object_string = 'object/tangible/camp/shared_camp_control_panel.iff');
