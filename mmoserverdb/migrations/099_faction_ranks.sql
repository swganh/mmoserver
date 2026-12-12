-- The civil war's ranks (docs/FACTIONS.md), from the client's
-- datatables/faction/rank.iff (Publish 14): 22 ranks. rank is the rank
-- byte the client shows; name the key in string/en/faction_recruiter.stf;
-- cost the faction standing a promotion to it needs over the faction's
-- minimum; the delegate ratios are for giving faction points to another
-- player. The server's to tune: change a cost with an UPDATE.
-- Written by tools/client/faction_ranks_sql.py; edit that, not this.

CREATE TABLE IF NOT EXISTS swganh.faction_ranks (
  `rank` tinyint(3) unsigned NOT NULL,
  name varchar(64) NOT NULL,
  cost int(10) unsigned NOT NULL,
  delegate_ratio_from int(10) unsigned NOT NULL,
  delegate_ratio_to int(10) unsigned NOT NULL,
  PRIMARY KEY (`rank`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

INSERT IGNORE INTO swganh.faction_ranks (`rank`, name, cost, delegate_ratio_from, delegate_ratio_to) VALUES
  (0, 'recruit', 10, 20, 2),
  (1, 'private', 10, 20, 3),
  (2, 'lance_corporal', 400, 20, 4),
  (3, 'corporal', 800, 20, 5),
  (4, 'staff_corporal', 1200, 20, 6),
  (5, 'sergeant', 1600, 20, 7),
  (6, 'staff_sergeant', 2000, 20, 8),
  (7, 'master_sergeant', 2500, 20, 9),
  (8, 'warrant_officer_2', 3000, 20, 10),
  (9, 'warrant_officer_1', 3500, 20, 11),
  (10, 'second_lieutenant', 4000, 20, 12),
  (11, 'lieutenant', 5000, 20, 13),
  (12, 'captain', 5000, 20, 14),
  (13, 'major', 5500, 20, 15),
  (14, 'lieutenant_colonel', 5500, 20, 16),
  (15, 'colonel', 6000, 20, 17),
  (16, 'brigadier_general', 6500, 20, 18),
  (17, 'major_general', 6500, 20, 18),
  (18, 'lieutenant_general', 7000, 20, 18),
  (19, 'general', 7000, 20, 18),
  (20, 'high_general', 7500, 20, 18),
  (21, 'surface_marshal', 7500, 20, 18);
