-- The recruiters' training (docs/FACTIONS.md): "Training. You can convert
-- faction points into experience points in any desired experience type"
-- (the 2004 guide, p. 167), with the client's faction_recruiter.stf
-- strings. The member's menu gets option_skill_training, before "Nothing.
-- Goodbye." (options come in id order, so "Nothing" moves to a new id).

SET FOREIGN_KEY_CHECKS = 0;

INSERT IGNORE INTO swganh.conversation_event_types (id, description) VALUES
  (19, 'recruiter: training');

INSERT IGNORE INTO swganh.conversation_options (id, customText, stf_file, stf_variable, event, pageLink) VALUES
  (2021, NULL, 'faction_recruiter', 'option_skill_training', 19, 22),
  (2030, NULL, 'faction_recruiter', 'response_nothing', 0, 0);

DELETE FROM swganh.conversation_option_batches WHERE id = 2004 AND option_id = 2020;
INSERT IGNORE INTO swganh.conversation_option_batches (id, option_id) VALUES
  (2004, 2021), (2004, 2030);

INSERT IGNORE INTO swganh.conversation_pages (conversation_id, page, customText, stfFile, stfVariable, option_batch, animation) VALUES
  (101, 22, '', 'faction_recruiter', 'skill_training_select', 2007, 0),
  (101, 23, '', 'faction_recruiter', 'not_member', 2007, 0);

SET FOREIGN_KEY_CHECKS = 1;
