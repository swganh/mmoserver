-- Spots marked in game with the CSR frog's "Mark Spawn Spot" (docs/SPAWNS.md,
-- caves and dungeons): where a CSR stood, in its cell's own coordinates when
-- inside a building or cave (cell_id and building_id set), in the world's
-- otherwise, with the height and facing. Spawns inside caves and bunkers are
-- written from these marks. A table of its own: the characters tables are
-- unchanged.

CREATE TABLE IF NOT EXISTS swganh.csr_spawn_marks (
  id int(10) unsigned NOT NULL AUTO_INCREMENT,
  character_id bigint(20) unsigned NOT NULL,
  planet_id int(10) unsigned NOT NULL,
  building_id bigint(20) unsigned NOT NULL DEFAULT 0,
  cell_id bigint(20) unsigned NOT NULL DEFAULT 0,
  x float NOT NULL,
  y float NOT NULL,
  z float NOT NULL,
  oY float NOT NULL DEFAULT 0,
  oW float NOT NULL DEFAULT 1,
  marked_at timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
