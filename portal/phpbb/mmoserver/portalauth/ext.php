<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

namespace mmoserver\portalauth;

class ext extends \phpbb\extension\base
{
	/**
	 * Needs phpBB 3.3 and a way to make HTTPS requests.
	 */
	public function is_enableable()
	{
		return phpbb_version_compare(PHPBB_VERSION, '3.3.0', '>=')
			&& (function_exists('curl_init') || ini_get('allow_url_fopen'));
	}

	/**
	 * Disabling the extension while the board signs in through it would
	 * lock everyone out, so put the board back on phpBB's own sign-in first.
	 */
	public function disable_step($old_state)
	{
		if ($old_state === false)
		{
			$config = $this->container->get('config');
			if ($config['auth_method'] === 'mmoserver')
			{
				$config->set('auth_method', 'db');
			}
		}
		return parent::disable_step($old_state);
	}
}
