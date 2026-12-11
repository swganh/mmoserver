-- Server chairs over the improved camp's own chairs, so they can be selected
-- and sat on (KNOWN_ISSUES #43).
--
-- The improved camp's four chairs come from its POI's
-- clientdata/poi/shared_scout_camp_s2.cdf (Publish 14): the client draws
-- them, but the server has no object for them, so they can't be targeted or
-- sat on (found on the VM, Dec 2026). The basic camp's chair is a server
-- object and can. A server chair (item type 2769,
-- object/tangible/camp/shared_camp_chair_s2.iff) is placed on each, at the
-- .cdf's position and yaw h, as (0, sin(h/2), 0, cos(h/2)); the two draw as
-- one. Structure type 3 is the improved camp.
INSERT INTO swganh.structure_item_template
  (structure_id, cell, item_type, relX, relY, relZ, dirX, dirY, dirZ, dirW, tan_type, rekW)
SELECT * FROM (
  SELECT 3 AS structure_id, 0 AS cell, 2769 AS item_type, -2.20 AS relX, 0 AS relY, -0.42 AS relZ, 0 AS dirX, 0.661 AS dirY, 0 AS dirZ, 0.751 AS dirW, 7 AS tan_type, 0 AS rekW
  UNION ALL SELECT 3, 0, 2769, 0.66, 0, -2.91, 0, -0.130, 0, 0.992, 7, 0
  UNION ALL SELECT 3, 0, 2769, 1.90, 0, -2.43, 0, -0.376, 0, 0.927, 7, 0
  UNION ALL SELECT 3, 0, 2769, 2.58, 0, -1.30, 0, -0.581, 0, 0.814, 7, 0
) chairs
WHERE NOT EXISTS (SELECT 1 FROM swganh.structure_item_template
                  WHERE structure_id = 3 AND item_type = 2769);
