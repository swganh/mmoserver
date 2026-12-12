<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

namespace mmoserver\portalauth\event;

use Symfony\Component\EventDispatcher\EventSubscriberInterface;

/**
 * While the board signs in through the portal: registering and password
 * resets happen on the portal, new forum accounts are linked to their game
 * account, and linked accounts change their password on the portal.
 */
class listener implements EventSubscriberInterface
{
	protected $config;
	protected $language;
	protected $template;
	protected $user;
	protected $accounts;

	public function __construct(
		\phpbb\config\config $config,
		\phpbb\language\language $language,
		\phpbb\template\template $template,
		\phpbb\user $user,
		\mmoserver\portalauth\service\accounts $accounts
	)
	{
		$this->config = $config;
		$this->language = $language;
		$this->template = $template;
		$this->user = $user;
		$this->accounts = $accounts;
	}

	public static function getSubscribedEvents()
	{
		return [
			'core.user_setup' => 'load_language',
			'core.user_add_after' => 'link_new_user',
			'core.page_header_after' => 'point_links_to_portal',
			'core.ucp_register_requests_after' => 'register_on_portal',
			'core.ucp_profile_reg_details_validate' => 'password_on_portal',
		];
	}

	protected function active()
	{
		return $this->config['auth_method'] === 'mmoserver' && $this->portal_url() !== '';
	}

	protected function portal_url()
	{
		return rtrim(trim((string) $this->config['mmoserver_portal_url']), '/');
	}

	public function load_language($event)
	{
		$lang_set_ext = $event['lang_set_ext'];
		$lang_set_ext[] = ['ext_name' => 'mmoserver/portalauth', 'lang_set' => 'common'];
		$event['lang_set_ext'] = $lang_set_ext;
	}

	public function link_new_user($event)
	{
		$this->accounts->user_created($event['user_id'], $event['user_row']['username']);
	}

	/**
	 * The Register and "I forgot my password" links go to the portal.
	 */
	public function point_links_to_portal($event)
	{
		if (!$this->active())
		{
			return;
		}
		$this->template->assign_vars([
			'U_REGISTER' => $this->portal_url() . '/register',
			'U_SEND_PASSWORD' => $this->portal_url() . '/forgot',
			'S_MMOSERVER_PORTAL' => true,
			'U_MMOSERVER_PORTAL' => $this->portal_url(),
		]);
	}

	/**
	 * ucp.php?mode=register: accounts are made on the portal.
	 */
	public function register_on_portal($event)
	{
		if ($this->active())
		{
			redirect($this->portal_url() . '/register', false, true);
		}
	}

	/**
	 * A linked account's password is the game account's: changing it here
	 * would only change the forum's saved copy, so send them to the portal.
	 */
	public function password_on_portal($event)
	{
		if (!$this->active() || !$event['submit'])
		{
			return;
		}
		$data = $event['data'];
		if (empty($data['new_password']) || !$this->accounts->is_linked($this->user->data['user_id']))
		{
			return;
		}
		$error = $event['error'];
		$error[] = $this->language->lang('MMOSERVER_CHANGE_PASSWORD_ON_PORTAL', $this->portal_url() . '/account/password');
		$event['error'] = $error;
	}
}
