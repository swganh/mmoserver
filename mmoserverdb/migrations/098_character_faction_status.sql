-- The civil war (docs/FACTIONS.md): a faction member's status and rank,
-- per character. faction_status: 0 on leave, 1 covert (a combatant: the
-- other side's NPCs attack them), 2 overt (special forces: the other
-- side's overt players may attack them too). faction_rank: the rank the
-- client shows. Which faction is character_attributes.faction_id, as
-- before. A new table, read with a LEFT JOIN: no row means on leave,
-- rank 0; the characters and account tables are unchanged.

CREATE TABLE IF NOT EXISTS swganh.character_faction_status (
  character_id bigint(20) unsigned NOT NULL,
  faction_status tinyint(3) unsigned NOT NULL DEFAULT 0,
  faction_rank tinyint(3) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (character_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;
