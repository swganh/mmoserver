-- Tatooine no longer runs the original team's NPC test scripts.
--
-- Seven world scripts (script/dev/tatooine_npc_test1-7.lua) spawned
-- formations of troopers and officers walking set routes round Bestine,
-- which can't be attacked, and two test lairs (test6). With the civil war in
-- (docs/FACTIONS.md), unattackable Imperials marching about look wrong, and
-- the lairs are the database's (the lair spawns). The scripts stay in
-- data/script/dev as examples of the scripting interface; the zone just
-- doesn't load them. The Corellia instance test does nothing unless edited
-- (runAsInstance is false) and the event logger is a development aid: both
-- stay.
DELETE FROM swganh.config_zone_scripts
  WHERE file LIKE 'script/dev/tatooine_npc_test%';
