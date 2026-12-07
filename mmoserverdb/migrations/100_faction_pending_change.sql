-- The civil war (docs/FACTIONS.md): the recruiters' timed changes. A
-- player who asks to resign, or to go back to covert from overt, waits
-- some hours (general.cfg); pending_change says which (1 back to covert,
-- 2 resign, 0 none) and pending_at when it is due (Unix seconds).

ALTER TABLE swganh.character_faction_status
  ADD COLUMN IF NOT EXISTS pending_change tinyint(3) unsigned NOT NULL DEFAULT 0,
  ADD COLUMN IF NOT EXISTS pending_at bigint(20) unsigned NOT NULL DEFAULT 0;
