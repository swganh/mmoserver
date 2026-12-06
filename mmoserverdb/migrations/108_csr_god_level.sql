-- /setGodMode (the client's command table, setGodMode): a CSR character's
-- god level. Above 0 the client shows GOD MODE and the character takes no
-- damage, is never incapacitated or killed, and NPCs don't attack it first;
-- 0 turns it all off. Only for CSR accounts (account.account_csr); a
-- character without a row is at 1, as before.

ALTER TABLE swganh.character_csr_flags
  ADD COLUMN god_level tinyint(3) unsigned NOT NULL DEFAULT 1;
