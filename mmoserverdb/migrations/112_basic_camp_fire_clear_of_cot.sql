-- The basic camp's fire and chair, moved clear of the client's cot
-- (KNOWN_ISSUES #43, after migration 111).
--
-- Placed on the VM (Dec 2026): the camp's frame was right (the fire, chair
-- and control panel stood at their rows' offsets, the client's pieces at
-- the .cdf's), but the cot's far end ran into the fire. The .cdf's yaw
-- turns the other way from the one migration 111 assumed: the cot
-- (-0.86, 1.11), 2 m long, runs from about (-1.58, 0.42) to (-0.14, 1.80),
-- where the fire stood (0.2, 1.8).
--
-- RECONSTRUCTED, as in 111: the fire moves into the open ground between
-- the pots (0.40, 0.55), the cot's end and the back camp light
-- (1.44, 2.47); the chair stands behind it, facing it.

-- Campfire: (0.8, 1.5).
UPDATE swganh.structure_item_template
  SET relX = 0.8, relY = 0, relZ = 1.5, dirX = 0, dirY = 0, dirZ = 0, dirW = 1
  WHERE structure_id = 1 AND item_type = 369;

-- Chair: (-0.2, 2.9), facing the fire (144.5 degrees).
UPDATE swganh.structure_item_template
  SET relX = -0.2, relY = 0, relZ = 2.9, dirX = 0, dirY = 0.952, dirZ = 0, dirW = 0.305
  WHERE structure_id = 1 AND item_type = 2768;
