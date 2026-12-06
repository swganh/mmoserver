<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

namespace mmoserver\portalauth\service;

/**
 * Decides what a forum sign-in does, from what the portal said and which
 * forum accounts exist. Plain PHP with no phpBB in it, so the rules can be
 * tested on their own (tests/decider_test.php).
 *
 * The game account is the one account. The rules, in order:
 *
 * - Portal unreachable (the game VM is off): phpBB's own check, against
 *   the password saved at the player's last good sign-in.
 * - Too many failed attempts, or a banned game account: refused.
 * - Wrong password: if the forum account of that name is linked to a game
 *   account, refused (the portal has the say for linked accounts, so an
 *   old password stops working). Otherwise phpBB's own check: forum-only
 *   accounts, such as the forum's admin, keep working.
 * - Right password:
 *   - the forum account linked to that game account signs in;
 *   - else a forum account with the same name is linked to it only if its
 *     own forum password is the same one, which proves both are the same
 *     person (no one can take over a forum account by registering its
 *     name in the game);
 *   - else, with no forum account of that name, one is created.
 */
class decider
{
	const FALLBACK_LOCAL = 'fallback_local';
	const LOGIN_LINKED = 'login_linked';
	const LINK_AND_LOGIN = 'link_and_login';
	const CREATE = 'create';
	const REFUSE_WRONG = 'refuse_wrong';
	const REFUSE_BANNED = 'refuse_banned';
	const REFUSE_LIMITED = 'refuse_limited';
	const REFUSE_NAME_TAKEN = 'refuse_name_taken';

	/**
	 * @param string     $portal_result ok, wrong, banned, limited or unreachable
	 * @param array|null $linked_user   the forum account linked to the game account (only when ok)
	 * @param array|null $named_user    the forum account with the typed username, with
	 *                                  'mmoserver_account_id' (null if not linked)
	 * @param callable   $local_password_ok  () => bool: is the typed password the named
	 *                                       user's forum password? Called only if needed.
	 * @return string one of the constants above
	 */
	public static function decide($portal_result, $linked_user, $named_user, callable $local_password_ok)
	{
		switch ($portal_result)
		{
			case 'unreachable':
				return self::FALLBACK_LOCAL;

			case 'limited':
				return self::REFUSE_LIMITED;

			case 'banned':
				return self::REFUSE_BANNED;

			case 'ok':
				if ($linked_user)
				{
					return self::LOGIN_LINKED;
				}
				if ($named_user)
				{
					if ($named_user['mmoserver_account_id'] !== null)
					{
						// Linked to a different game account.
						return self::REFUSE_NAME_TAKEN;
					}
					return $local_password_ok() ? self::LINK_AND_LOGIN : self::REFUSE_NAME_TAKEN;
				}
				return self::CREATE;

			case 'wrong':
			default:
				if ($named_user && $named_user['mmoserver_account_id'] !== null)
				{
					return self::REFUSE_WRONG;
				}
				return self::FALLBACK_LOCAL;
		}
	}
}
