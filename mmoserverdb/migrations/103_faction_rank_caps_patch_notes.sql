-- The civil war's standing cap by rank, from the patch notes (replacing
-- migration 102's guess). The update notes of 12 August 2003 (Publish 1, as
-- copied in the retail patch history): "Faction point caps are now variable
-- for your aligned faction. The amount of faction you can have is equal to
-- the cost to reach your current rank times 10.1. This means at the rank of
-- Colonel, which costs 6000 faction to achieve, you can have up to 66,000
-- faction points stored up." (6000 x 10.1 is 60,600; the note's 66,000 is
-- 11 times. 10.1, the stated rule, is used.)
--
-- RECONSTRUCTED: never below 5000 (the swganh wiki's NPC Factions scale),
-- since the low ranks' costs (10 for recruit and private) times 10.1 are
-- under the 200 a member must keep. A server tunes them here; 0 uses the
-- zone's factionStandingMax.

UPDATE swganh.faction_ranks SET standing_cap = GREATEST(5000, ROUND(cost * 10.1));
