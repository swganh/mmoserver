-- Lairs inside caves and bunkers, and outdoors at a height of their own
-- (docs/SPAWNS.md, caves and dungeons): the two lair attributes.
-- lair_cell: the cell a lair stands in (its position in the cell's own
-- coordinates, its height as stored). lair_keep_height: an outdoor lair
-- at its stored height, not the terrain's (a catwalk). Either way its
-- creatures stand where they spawn: no roaming or chasing.

INSERT IGNORE INTO swganh.attributes (name, internal, attribute_internal_description)
  VALUES ('lair_cell', 1, 'A lair in a cave or bunker: the cell it stands in (position in the cell''s coordinates)'),
         ('lair_keep_height', 1, 'An outdoor lair at its stored height, not the terrain''s (a catwalk)');
