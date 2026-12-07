-- The recruiters' requisition (docs/FACTIONS.md): faction items bought
-- with standing. The items are the swganh wiki's Imperial and Rebel Faction
-- Perk Listings ("Obtained From: ... Faction Recruiter"); the Imperial
-- uniform's cost, 200 a piece, is the 2004 guide's (p. 166); every other
-- cost is RECONSTRUCTED (no source gives them) and is the server's to tune:
--   UPDATE swganh.faction_perk_items SET cost = 500 WHERE name = 'Rocket Launcher';
-- category: the client's faction_recruiter.stf option_purchase_<category>.
-- Installations (player bases), hirelings (pets) and droid schematics are
-- still to come. The conversation gets option_purchase_items and the
-- categories.

CREATE TABLE IF NOT EXISTS swganh.faction_perk_items (
  id int(10) unsigned NOT NULL AUTO_INCREMENT,
  faction varchar(16) NOT NULL,
  category varchar(32) NOT NULL,
  item_type int(10) unsigned NOT NULL,
  item_family int(10) unsigned NOT NULL,
  cost int(10) unsigned NOT NULL,
  name varchar(64) NOT NULL,
  source varchar(128) NOT NULL,
  PRIMARY KEY (id),
  UNIQUE KEY faction_item (faction, category, item_type)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

INSERT IGNORE INTO swganh.faction_perk_items (faction, category, item_type, item_family, cost, name, source) VALUES
  ('imperial', 'furniture', 390, 5, 100, 'Armoire', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 276, 5, 100, 'Bookcase', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 487, 5, 100, 'Cabinet', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 231, 5, 100, 'Chair', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 446, 5, 100, 'Chest', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 345, 5, 100, 'Cafe Table', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 220, 5, 100, 'Couch', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 459, 5, 100, 'End Table', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 390, 5, 100, 'Armoire', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 276, 5, 100, 'Bookcase', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 487, 5, 100, 'Cabinet', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 231, 5, 100, 'Chair', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 446, 5, 100, 'Chest', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 345, 5, 100, 'Cafe Table', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 220, 5, 100, 'Couch', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'furniture', 459, 5, 100, 'End Table', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 393, 5, 100, 'Data Terminal 1', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 350, 5, 100, 'Data Terminal 2', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 256, 5, 100, 'Data Terminal 3', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'furniture', 439, 5, 100, 'Data Terminal 4', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'uniforms', 1250, 7, 200, 'Imperial Boots', '2004 guide p. 166 (Uniforms, Imperial only); items: swganh wiki'),
  ('imperial', 'uniforms', 763, 7, 200, 'Imperial Jacket', '2004 guide p. 166 (Uniforms, Imperial only); items: swganh wiki'),
  ('imperial', 'uniforms', 508, 7, 200, 'Imperial Pants', '2004 guide p. 166 (Uniforms, Imperial only); items: swganh wiki'),
  ('imperial', 'uniforms', 786, 7, 200, 'Imperial Hat', '2004 guide p. 166 (Uniforms, Imperial only); items: swganh wiki'),
  ('imperial', 'weapons_armor', 658, 7, 300, 'Stormtrooper Left Bicep', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 717, 7, 300, 'Stormtrooper Right Bicep', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 853, 7, 300, 'Stormtrooper Boots', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 963, 7, 300, 'Stormtrooper Left Bracer', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 1228, 7, 300, 'Stormtrooper Right Bracer', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 1266, 7, 300, 'Stormtrooper Chest Plate', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 829, 7, 300, 'Stormtrooper Gloves', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 1117, 7, 300, 'Stormtrooper Helmet', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 531, 7, 300, 'Stormtrooper Leggings', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 714, 7, 300, 'Stormtrooper Utility Belt', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 525, 7, 300, 'Marine Left Bicep', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 795, 7, 300, 'Marine Right Bicep', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 995, 7, 300, 'Marine Boots', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 969, 7, 300, 'Marine Chest Plate', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 532, 7, 300, 'Marine Helmet', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 1273, 7, 300, 'Marine Leggings', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 774, 7, 300, 'Marine Backpack', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 2311, 10, 300, 'E11 Carbine', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 2334, 10, 300, 'Power5 Pistol', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 2301, 10, 300, 'Sword', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 2325, 10, 1000, 'Rocket Launcher', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 2306, 10, 50, 'XG Mine', 'swganh wiki perk listing; cost reconstructed'),
  ('imperial', 'weapons_armor', 2305, 10, 50, 'DRX Mine', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 2314, 10, 300, 'Laser Carbine', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 2289, 10, 300, 'Metal Staff', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 2337, 10, 300, 'Scout Blaster', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 2325, 10, 1000, 'Rocket Launcher', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 2306, 10, 50, 'XG Mine', 'swganh wiki perk listing; cost reconstructed'),
  ('rebel', 'weapons_armor', 2305, 10, 50, 'DRX Mine', 'swganh wiki perk listing; cost reconstructed');

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.conversation_event_types (id, description) VALUES
  (20, 'recruiter: requisition categories'),
  (21, 'recruiter: requisition list');

-- 2022 on the member's menu (before "Nothing", 2030); the categories, each
-- opening the list (event 21, by its key).
INSERT IGNORE INTO swganh.conversation_options (id, customText, stf_file, stf_variable, event, pageLink) VALUES
  (2022, NULL, 'faction_recruiter', 'option_purchase_items', 20, 24),
  (2023, NULL, 'faction_recruiter', 'option_purchase_furniture', 21, 25),
  (2024, NULL, 'faction_recruiter', 'option_purchase_uniforms', 21, 25),
  (2025, NULL, 'faction_recruiter', 'option_purchase_weapons_armor', 21, 25),
  (2026, NULL, 'faction_recruiter', 'option_purchase_schematics', 21, 25),
  (2027, NULL, 'faction_recruiter', 'option_purchase_installation', 21, 25);

INSERT IGNORE INTO swganh.conversation_option_batches (id, option_id) VALUES
  (2004, 2022),
  (2011, 2023), (2011, 2024), (2011, 2025), (2011, 2026), (2011, 2027), (2011, 2030);

INSERT IGNORE INTO swganh.conversation_pages (conversation_id, page, customText, stfFile, stfVariable, option_batch, animation) VALUES
  (101, 24, '', 'faction_recruiter', 'show_item_categories', 2011, 0),
  (101, 25, '', 'faction_recruiter', 'show_items', 2007, 0),
  (101, 26, '', 'faction_recruiter', 'no_items_available', 2007, 0);

SET FOREIGN_KEY_CHECKS = 1;
