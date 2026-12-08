-- Fort Tusken's room Tuskens (083, 084) stood on top of each other: each
-- creature took a whole-metre offset of -1 or 0 from its spot. A lair in a
-- cell now stands its creatures side by side, 1.2 m apart across the way
-- it faces (LairObject::slotPosition), facing that way; their own random
-- spread goes to 0.

UPDATE swganh.lair_attributes la
  JOIN swganh.attributes a ON a.id = la.attribute_id
   SET la.value = '0'
 WHERE a.name = 'lair_creatures_max_spawn_distance' AND la.lair_id BETWEEN 6201 AND 6216;
