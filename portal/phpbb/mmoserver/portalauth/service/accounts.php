<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

namespace mmoserver\portalauth\service;

/**
 * Forum accounts and their links to game accounts (the mmoserver_links
 * table: one forum user per game account).
 */
class accounts
{
	/** @var \phpbb\db\driver\driver_interface */
	protected $db;

	/** @var string */
	protected $links_table;

	/** @var string */
	protected $users_table;

	/** @var string */
	protected $groups_table;

	/** @var array username_clean => game account id, waiting for the forum account to be created */
	protected $pending = [];

	public function __construct(\phpbb\db\driver\driver_interface $db, $table_prefix)
	{
		$this->db = $db;
		$this->links_table = $table_prefix . 'mmoserver_links';
		$this->users_table = $table_prefix . 'users';
		$this->groups_table = $table_prefix . 'groups';
	}

	const USER_COLUMNS = 'u.user_id, u.username, u.username_clean, u.user_password, u.user_passchg, u.user_email, u.user_type, u.user_login_attempts';

	/**
	 * The forum account linked to a game account, or null.
	 */
	public function user_for_account($account_id)
	{
		$sql = 'SELECT ' . self::USER_COLUMNS . ', l.account_id AS mmoserver_account_id
			FROM ' . $this->links_table . ' l
			JOIN ' . $this->users_table . ' u ON u.user_id = l.user_id
			WHERE l.account_id = ' . (int) $account_id;
		$result = $this->db->sql_query($sql);
		$row = $this->db->sql_fetchrow($result);
		$this->db->sql_freeresult($result);
		return $row ?: null;
	}

	/**
	 * The forum account with this username, with the game account it is
	 * linked to (mmoserver_account_id, null if none), or null.
	 */
	public function user_by_name($username)
	{
		$sql = 'SELECT ' . self::USER_COLUMNS . ', l.account_id AS mmoserver_account_id
			FROM ' . $this->users_table . ' u
			LEFT JOIN ' . $this->links_table . ' l ON l.user_id = u.user_id
			WHERE u.username_clean = \'' . $this->db->sql_escape(utf8_clean_string($username)) . '\'';
		$result = $this->db->sql_query($sql);
		$row = $this->db->sql_fetchrow($result);
		$this->db->sql_freeresult($result);
		if (!$row)
		{
			return null;
		}
		$row['mmoserver_account_id'] = $row['mmoserver_account_id'] === null ? null : (int) $row['mmoserver_account_id'];
		return $row;
	}

	/**
	 * True if this forum account is linked to a game account.
	 */
	public function is_linked($user_id)
	{
		$sql = 'SELECT account_id FROM ' . $this->links_table . ' WHERE user_id = ' . (int) $user_id;
		$result = $this->db->sql_query($sql);
		$row = $this->db->sql_fetchrow($result);
		$this->db->sql_freeresult($result);
		return (bool) $row;
	}

	public function link($user_id, $account_id)
	{
		$this->db->sql_query('INSERT INTO ' . $this->links_table . ' ' . $this->db->sql_build_array('INSERT', [
			'user_id' => (int) $user_id,
			'account_id' => (int) $account_id,
			'linked_at' => time(),
		]));
	}

	/**
	 * Keeps the forum's copy of the password (used while the portal is
	 * unreachable) and the email address in step with the game account.
	 */
	public function update_user($user_id, array $changes)
	{
		if (!$changes)
		{
			return;
		}
		$this->db->sql_query('UPDATE ' . $this->users_table . '
			SET ' . $this->db->sql_build_array('UPDATE', $changes) . '
			WHERE user_id = ' . (int) $user_id);
	}

	public function registered_group_id()
	{
		$sql = 'SELECT group_id FROM ' . $this->groups_table . "
			WHERE group_name = 'REGISTERED' AND group_type = " . GROUP_SPECIAL;
		$result = $this->db->sql_query($sql);
		$group_id = (int) $this->db->sql_fetchfield('group_id');
		$this->db->sql_freeresult($result);
		return $group_id;
	}

	/**
	 * The sign-in is about to create a forum account for a game account:
	 * link them once phpBB has made it (core.user_add_after).
	 */
	public function expect_new_user($username, $account_id)
	{
		$this->pending[utf8_clean_string($username)] = (int) $account_id;
	}

	public function user_created($user_id, $username)
	{
		$clean = utf8_clean_string($username);
		if (isset($this->pending[$clean]))
		{
			$this->link($user_id, $this->pending[$clean]);
			unset($this->pending[$clean]);
		}
	}
}
