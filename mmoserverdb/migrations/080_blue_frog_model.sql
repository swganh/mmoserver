-- The portable Blue Frog (the CSR frog's "Personal Blue Frog", 078) used
-- the particle sensor's item type (2789) for want of its own: it looked like
-- a particle sensor, and its default action was the component's, Examine.
-- It gets an item type with the Blue Frog terminal's own template and name
-- (as terminal_types 50), and the frogs already made take it.

INSERT IGNORE INTO swganh.item_types
  (id, object_string, stf_name, stf_file, stf_detail_name, stf_detail_file, bazaar_category, equipSlots, equipRestrictions, complete, b_isSitable, container)
  VALUES (2809, 'object/tangible/terminal/shared_terminal_character_builder.iff', 'terminal_character_builder', 'terminal_name',
          'terminal_character_builder', 'terminal_detail', 0, NULL, 0, 'No', 0, 0);

UPDATE swganh.items SET item_type = 2809 WHERE item_family = 31 AND item_type = 2789;
