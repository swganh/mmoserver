-- The Galactic Civil War's state (docs/FACTIONS.md, The war's status): each
-- planet's score for the Empire and the Rebellion, kept by its zone. Kills
-- of a side's NPCs and faction missions add to the other side; the scores
-- fade over time (factionWarFadePerHour; reconstructed) so the war can turn.
-- The newsnet terminals show the client's headline for the state (gcw.stf),
-- and requisition costs more on a planet a side is losing (Publish 14).

CREATE TABLE IF NOT EXISTS swganh.gcw_score (
  planet_id int(10) unsigned NOT NULL,
  imperial double NOT NULL DEFAULT 0,
  rebel double NOT NULL DEFAULT 0,
  PRIMARY KEY (planet_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
