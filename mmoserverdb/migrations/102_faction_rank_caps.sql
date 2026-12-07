-- The civil war's standing cap by rank (docs/FACTIONS.md). The update notes
-- of Publish 13 (10 February 2005) say "rising in rank raises the cap", but
-- give no amounts, and the client's datatables/faction holds only rank.iff
-- (no cap column): the caps were the server's own.
--
-- RECONSTRUCTED: 5000 (the swganh wiki's NPC Factions scale), raised where a
-- rank's next promotion needs more (its cost plus the join minimum of 200),
-- so every rank can be reached. A server tunes them here, e.g.
--   UPDATE swganh.faction_ranks SET standing_cap = 6000 WHERE name = 'captain';
-- 0 uses the zone's factionStandingMax.

ALTER TABLE swganh.faction_ranks
  ADD COLUMN standing_cap int(10) unsigned NOT NULL DEFAULT 0 AFTER cost;

UPDATE swganh.faction_ranks r
  LEFT JOIN swganh.faction_ranks n ON n.`rank` = r.`rank` + 1
  SET r.standing_cap = GREATEST(5000, COALESCE(n.cost, r.cost) + 200);
