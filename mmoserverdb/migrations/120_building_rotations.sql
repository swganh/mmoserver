-- The static buildings' rotations, as the client's world snapshot has them
-- (KNOWN_ISSUES #5c, #66).
--
-- The client's snapshot (snapshot/<planet>.ws, Publish 14) places each
-- static building with a rotation of four numbers; the buildings table has
-- the same numbers under the same object ids (Tatooine's starport 1026824,
-- cantina 1028644 ...), but with its oY and oW the snapshot's first and
-- third: two parts swapped. Object::getWorldPosition undid the swap for
-- buildings whose oY is positive (measured right in Bestine, building
-- 926472, #5c) and turned the others (115 of them) the wrong way.
--
-- Checked against the snapshot's own scenery on Tatooine: with the
-- buildings turned as swapped here, the fewest of the client's walls,
-- lamps and terminals stand inside a building's footprint (185, against
-- 203 as before, 230 turned round, 217-227 mirrored, 285 turned the other
-- way). The servers now turn a building's cells by its rotation as for any
-- object. Only the static buildings (ids below 2^32, never sent to the
-- client, which draws them from its snapshot); the server's own (player
-- houses, camps) already use the plain rotation.
CREATE TEMPORARY TABLE swganh.building_rotations AS
  SELECT id, oY, oW FROM swganh.buildings WHERE id < 4294967296;

UPDATE swganh.buildings b
  JOIN swganh.building_rotations r ON r.id = b.id
  SET b.oY = r.oW, b.oW = r.oY;

DROP TEMPORARY TABLE swganh.building_rotations;
