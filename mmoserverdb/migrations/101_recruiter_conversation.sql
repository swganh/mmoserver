-- The civil war's recruiters (docs/FACTIONS.md): conversation 101, from the
-- client's string/en/faction_recruiter.stf (Publish 14; its keys only).
-- The Recruiter class picks the first page by the player's side (a neutral
-- the greeting, a member the member's greeting, the other side the
-- brush-off), hides the options that don't apply and acts on the events
-- (join, overt, covert, promotion, resign, rescind). The order of the pages
-- is reconstructed from the strings.
--
-- The recruiters (29 in the base data) become family 6, recruiters, with
-- this conversation; the one Imperial recruiter marked neutral (Rori,
-- 5180, 5642) becomes Imperial.

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.conversations (id, description) VALUES (101, 'faction recruiter dialog');

INSERT IGNORE INTO swganh.conversation_event_types (id, description) VALUES
  (10, 'recruiter: ask to join'),
  (11, 'recruiter: join'),
  (12, 'recruiter: go overt'),
  (13, 'recruiter: go covert'),
  (14, 'recruiter: ask for promotion'),
  (15, 'recruiter: promote'),
  (16, 'recruiter: ask to resign'),
  (17, 'recruiter: resign'),
  (18, 'recruiter: rescind resignation');

-- Options: (id, text key, event, page it leads to).
INSERT IGNORE INTO swganh.conversation_options (id, customText, stf_file, stf_variable, event, pageLink) VALUES
  (2001, NULL, 'faction_recruiter', 'response_join_faction', 10, 2),
  (2002, NULL, 'faction_recruiter', 'response_nothing', 0, 0),
  (2003, NULL, 'faction_recruiter', 'response_yes_to_join', 11, 4),
  (2004, NULL, 'faction_recruiter', 'response_no_to_join', 0, 3),
  (2005, NULL, 'faction_recruiter', 'response_yes_to_see_options', 0, 6),
  (2006, NULL, 'faction_recruiter', 'response_no_to_see_options', 0, 0),
  (2007, NULL, 'faction_recruiter', 'option_go_declared', 0, 7),
  (2008, NULL, 'faction_recruiter', 'option_go_covert', 0, 8),
  (2009, NULL, 'faction_recruiter', 'option_promotion', 14, 11),
  (2010, NULL, 'faction_recruiter', 'option_resign_from_faction', 16, 14),
  (2011, NULL, 'faction_recruiter', 'option_recind_resignation', 18, 17),
  (2012, NULL, 'faction_recruiter', 'response_yes_to_go_declared', 12, 9),
  (2013, NULL, 'faction_recruiter', 'response_no_to_go_declared', 0, 6),
  (2014, NULL, 'faction_recruiter', 'response_yes_to_go_covert', 13, 10),
  (2015, NULL, 'faction_recruiter', 'response_no_to_go_covert', 0, 6),
  (2016, NULL, 'faction_recruiter', 'response_yes_to_promotion', 15, 13),
  (2017, NULL, 'faction_recruiter', 'response_no_to_promotion', 0, 6),
  (2018, NULL, 'faction_recruiter', 'response_yes_to_resign', 17, 16),
  (2019, NULL, 'faction_recruiter', 'response_no_to_resign', 0, 15),
  -- "Nothing. Goodbye." again, last in the menus (options come in id order).
  (2020, NULL, 'faction_recruiter', 'response_nothing', 0, 0);

-- Option sets, shared between pages.
INSERT IGNORE INTO swganh.conversation_option_batches (id, option_id) VALUES
  (2001, 2001), (2001, 2002),                    -- a neutral's greeting: join, nothing
  (2002, 2003), (2002, 2004),                    -- join? yes, no
  (2003, 2005), (2003, 2006),                    -- welcome: see the options? yes, no
  (2004, 2007), (2004, 2008), (2004, 2009),      -- the member's menu: overt, covert,
  (2004, 2010), (2004, 2011), (2004, 2020),      --   promotion, resign, rescind, nothing
  (2005, 2012), (2005, 2013),                    -- declare? yes, no
  (2006, 2014), (2006, 2015),                    -- covert? yes, no
  (2007, 2005), (2007, 2020),                    -- anything else? the options, nothing
  (2008, 2016), (2008, 2017),                    -- promotion? yes, no
  (2009, 2018), (2009, 2019),                    -- resign? yes, no
  (2010, 2002);                                  -- the end: nothing

INSERT IGNORE INTO swganh.conversation_pages (conversation_id, page, customText, stfFile, stfVariable, option_batch, animation) VALUES
  (101, 1, '', 'faction_recruiter', 'greeting', 2001, 0),
  (101, 2, '', 'faction_recruiter', 'join_faction_confirm', 2002, 0),
  (101, 3, '', 'faction_recruiter', 'join_faction_player_no', 2010, 0),
  (101, 4, '', 'faction_recruiter', 'welcome_to_faction', 2003, 0),
  (101, 5, '', 'faction_recruiter', 'join_faction_denied', 2010, 0),
  (101, 6, '', 'faction_recruiter', 'show_options', 2004, 0),
  (101, 7, '', 'faction_recruiter', 'go_declared_confirm', 2005, 0),
  (101, 8, '', 'faction_recruiter', 'go_covert_confirm', 2006, 0),
  (101, 9, '', 'faction_recruiter', 'go_declared_yes', 2007, 0),
  (101, 10, '', 'faction_recruiter', 'go_covert_yes', 2007, 0),
  (101, 11, '', 'faction_recruiter', 'promotion_confirm', 2008, 0),
  (101, 12, '', 'faction_recruiter', 'not_enough_for_promotion', 2007, 0),
  (101, 13, '', 'faction_recruiter', 'response_promotion_complete', 2007, 0),
  (101, 14, '', 'faction_recruiter', 'resign_faction_confirm', 2009, 0),
  (101, 15, '', 'faction_recruiter', 'resign_faction_no', 2004, 0),
  (101, 16, '', 'faction_recruiter', 'resign_faction_yes', 2010, 0),
  (101, 17, '', 'faction_recruiter', 'resignation_recinded', 2007, 0),
  (101, 18, '', 'faction_recruiter', 'promotion_max_rank', 2007, 0),
  (101, 19, '', 'faction_recruiter', 'greeting_hate', 2010, 0),
  (101, 20, '', 'faction_recruiter', 'greeting_member', 2004, 0),
  (101, 21, '', 'faction_recruiter', 'resign_on_leave', 2007, 0);

-- The recruiters.
UPDATE swganh.persistent_npcs SET faction = 3
  WHERE id = 47513085583 AND stf_variable_id = 'imperial_recruiter' AND faction = 1;
UPDATE swganh.persistent_npcs SET family = 6
  WHERE stf_variable_id IN ('imperial_recruiter', 'rebel_recruiter');
INSERT INTO swganh.persistent_npc_attributes (npc_id, attribute_id, value, `order`)
  SELECT n.id, a.id, '101', 0 FROM swganh.persistent_npcs n JOIN swganh.attributes a ON a.name = 'base_conversation'
  WHERE n.stf_variable_id IN ('imperial_recruiter', 'rebel_recruiter')
  ON DUPLICATE KEY UPDATE value = '101';

SET FOREIGN_KEY_CHECKS = 1;
