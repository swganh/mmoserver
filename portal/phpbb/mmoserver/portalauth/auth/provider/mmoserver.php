<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

namespace mmoserver\portalauth\auth\provider;

use mmoserver\portalauth\service\decider;

/**
 * Sign in with a game account, checked by the MMOServer portal. Forum-only
 * accounts, and everyone while the portal is unreachable, fall back to
 * phpBB's own sign-in (service/decider.php has the rules).
 *
 * ACP > Client communication > Authentication > "Mmoserver".
 */
class mmoserver extends \phpbb\auth\provider\base
{
	protected $config;
	protected $language;
	protected $passwords;
	protected $request;
	protected $user;
	protected $db_provider;
	protected $portal;
	protected $accounts;

	public function __construct(
		\phpbb\config\config $config,
		\phpbb\language\language $language,
		\phpbb\passwords\manager $passwords,
		\phpbb\request\request_interface $request,
		\phpbb\user $user,
		\phpbb\auth\provider\provider_interface $db_provider,
		\mmoserver\portalauth\service\portal_client $portal,
		\mmoserver\portalauth\service\accounts $accounts
	)
	{
		$this->config = $config;
		$this->language = $language;
		$this->passwords = $passwords;
		$this->request = $request;
		$this->user = $user;
		$this->db_provider = $db_provider;
		$this->portal = $portal;
		$this->accounts = $accounts;
	}

	/**
	 * Checked when an admin selects this method or saves its settings: the
	 * portal must answer, or the board stays on its current method.
	 */
	public function init()
	{
		$this->language->add_lang('common', 'mmoserver/portalauth');
		$problem = $this->portal->check_settings();
		return $problem === null ? false : $this->language->lang($problem);
	}

	public function login($username, $password)
	{
		$this->language->add_lang('common', 'mmoserver/portalauth');

		if ($username === '' || $password === '')
		{
			// phpBB's own answers for empty fields.
			return $this->db_provider->login($username, $password);
		}

		$answer = $this->portal->login($username, $password, $this->user->ip);
		$account = isset($answer['account']) ? $answer['account'] : null;
		$linked_user = $account ? $this->accounts->user_for_account($account['id']) : null;
		$named_user = $this->accounts->user_by_name($username);
		$passwords = $this->passwords;

		$action = decider::decide($answer['result'], $linked_user, $named_user,
			function () use ($passwords, $password, $named_user)
			{
				return $named_user && $passwords->check($password, $named_user['user_password']);
			}
		);

		switch ($action)
		{
			case decider::FALLBACK_LOCAL:
				return $this->db_provider->login($username, $password);

			case decider::LOGIN_LINKED:
				return $this->sign_in($linked_user, $account, $password);

			case decider::LINK_AND_LOGIN:
				$this->accounts->link($named_user['user_id'], $account['id']);
				return $this->sign_in($named_user, $account, $password);

			case decider::CREATE:
				return $this->create_profile($account, $password);

			case decider::REFUSE_WRONG:
				return $this->refuse(LOGIN_ERROR_PASSWORD, 'LOGIN_ERROR_PASSWORD', $named_user);

			case decider::REFUSE_BANNED:
				return $this->refuse(LOGIN_ERROR_EXTERNAL_AUTH, 'MMOSERVER_BANNED');

			case decider::REFUSE_LIMITED:
				return $this->refuse(LOGIN_ERROR_ATTEMPTS, 'MMOSERVER_LIMITED');

			case decider::REFUSE_NAME_TAKEN:
			default:
				return $this->refuse(LOGIN_ERROR_EXTERNAL_AUTH, 'MMOSERVER_NAME_TAKEN');
		}
	}

	/**
	 * A linked forum account signs in: keep its saved password (for when
	 * the portal is unreachable) and email in step with the game account.
	 */
	protected function sign_in(array $row, array $account, $password)
	{
		if ($row['user_type'] == USER_INACTIVE || $row['user_type'] == USER_IGNORE)
		{
			return $this->refuse(LOGIN_ERROR_ACTIVE, 'ACTIVE_ERROR', $row);
		}

		$changes = [];
		if (!$this->passwords->check($password, $row['user_password']))
		{
			$changes['user_password'] = $this->passwords->hash($password);
			$changes['user_passchg'] = time();
		}
		if ($account['email'] !== '' && strcasecmp($account['email'], $row['user_email']) !== 0)
		{
			$changes['user_email'] = $account['email'];
		}
		if (!empty($row['user_login_attempts']))
		{
			$changes['user_login_attempts'] = 0;
		}
		$this->accounts->update_user($row['user_id'], $changes);
		$row = array_merge($row, $changes);
		unset($row['mmoserver_account_id']);

		return [
			'status' => LOGIN_SUCCESS,
			'error_msg' => false,
			'user_row' => $row,
		];
	}

	/**
	 * First sign-in with a game account: phpBB creates the forum account
	 * from this (auth::login, user_add), and the listener links it.
	 */
	protected function create_profile(array $account, $password)
	{
		$this->accounts->expect_new_user($account['username'], $account['id']);
		return [
			'status' => LOGIN_SUCCESS_CREATE_PROFILE,
			'error_msg' => false,
			'user_row' => [
				'username' => $account['username'],
				'user_password' => $this->passwords->hash($password),
				'user_email' => $account['email'],
				'group_id' => $this->accounts->registered_group_id(),
				'user_type' => USER_NORMAL,
				'user_ip' => $this->user->ip,
				'user_new' => $this->config['new_member_post_limit'] ? 1 : 0,
			],
		];
	}

	protected function refuse($status, $message, $row = null)
	{
		return [
			'status' => $status,
			'error_msg' => $message,
			'user_row' => $row ? ['user_id' => $row['user_id']] : ['user_id' => ANONYMOUS],
		];
	}

	public function acp()
	{
		return ['mmoserver_portal_url', 'mmoserver_shared_secret'];
	}

	public function get_acp_template($new_config)
	{
		return [
			'TEMPLATE_FILE' => '@mmoserver_portalauth/auth_provider_mmoserver.html',
			'TEMPLATE_VARS' => [
				'AUTH_MMOSERVER_PORTAL_URL' => isset($new_config['mmoserver_portal_url']) ? $new_config['mmoserver_portal_url'] : '',
				'AUTH_MMOSERVER_SHARED_SECRET' => isset($new_config['mmoserver_shared_secret']) ? $new_config['mmoserver_shared_secret'] : '',
			],
		];
	}
}
