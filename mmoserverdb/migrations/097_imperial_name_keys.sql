-- Migration 096's civil patrol and probots showed as
-- "mob/creature_names:[civil_patrol_corporal]": their name keys in the
-- client's mob/creature_names carry an imperial_ prefix (the base data's
-- stf_variable lists them, file 923). The cadets' keys were right.

UPDATE swganh.non_persistent_npcs SET stf_variable_id = CONCAT('imperial_', stf_variable_id)
  WHERE id IN (12110, 12111, 12112, 12113, 12114, 12118, 12119)
    AND stf_variable_id IN ('civilian_patrolman', 'civil_patrol_corporal', 'civil_patrol_sergeant',
                            'civil_patrol_captain', 'civil_patrol_commander', 'probot_drone', 'probot_seeker');

UPDATE swganh.non_persistent_npcs SET stf_variable_id = 'imperial_civil_patrolman'
  WHERE id = 12110 AND stf_variable_id = 'imperial_civilian_patrolman';
