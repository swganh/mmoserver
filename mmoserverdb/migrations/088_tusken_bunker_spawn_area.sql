-- The Tusken bunker's lairs (087) were put in spawn area 809, which is
-- Talus's whole map, not Tatooine's (801): the Tatooine zone never loaded
-- them. They belong to Tatooine's.

-- (Lair groups point at creature_groups.creature_group_id, which its foreign
-- key does not know: as the other lair migrations, checks off.)
SET FOREIGN_KEY_CHECKS = 0;

UPDATE swganh.lairs SET creature_spawn_region = 801 WHERE id BETWEEN 6301 AND 6307 AND creature_spawn_region = 809;

SET FOREIGN_KEY_CHECKS = 1;
