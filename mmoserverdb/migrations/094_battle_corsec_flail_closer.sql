-- Corsec vs Flail (092) fought up to 175 m from the battle's marker, away
-- from its buildings by the marker (seen on the VM, Nov 2026: the fight at
-- 3057, 5888, the marker at 2938, 6004). Each side's half of the field now
-- reaches 75 m from the marker instead: a 150 m field, the sides meeting
-- among the buildings. Spawn areas 931 (CorSec, west) and 932 (flail, east).
-- Reconstructed: the field's size.

UPDATE swganh.spawns s
  JOIN swganh.planet_regions r ON r.planet_id = 7 AND r.region_name = 'Corsec vs. Flail Battle'
   SET s.spawn_x = r.x - 75 + (s.id - 931) * 75, s.spawn_z = r.z - 75, s.spawn_width = 75, s.spawn_length = 150
 WHERE s.id IN (931, 932);
