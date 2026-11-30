-- Poacher vs creature (093) had a 400 m field: the hunters gathered by the
-- marker while Rori's creatures spread up to 200 m east, past the lakes,
-- out of their reach (seen on the VM, Nov 2026: hunters at the marker, no
-- fight). As Corsec vs Flail (094): each side's half reaches 75 m from the
-- marker. Spawn areas 933 (hunters, west) and 934 (creatures, east).
-- Reconstructed: the field's size.

UPDATE swganh.spawns s
  JOIN swganh.planet_regions r ON r.planet_id = 6 AND r.region_name = 'Poacher vs. Creature Battle'
   SET s.spawn_x = r.x - 75 + (s.id - 933) * 75, s.spawn_z = r.z - 75, s.spawn_width = 75, s.spawn_length = 150
 WHERE s.id IN (933, 934);
