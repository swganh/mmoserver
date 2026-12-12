<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

if (!defined('IN_PHPBB'))
{
	exit;
}

if (empty($lang) || !is_array($lang))
{
	$lang = [];
}

$lang = array_merge($lang, [
	// Sign-in
	'MMOSERVER_BANNED' => 'This game account is banned.',
	'MMOSERVER_LIMITED' => 'Too many failed sign-ins. Wait a few minutes and try again.',
	'MMOSERVER_NAME_TAKEN' => 'There is already a forum account with this name, not joined to your game account. If it’s yours: sign in with its forum password, set that password to your game password in the User Control Panel, and sign in again; that joins them. If it isn’t yours, ask an administrator.',
	'MMOSERVER_CHANGE_PASSWORD_ON_PORTAL' => 'Your forum password is your game account’s password: change it on the account portal, %s',

	// ACP: Client communication > Authentication
	'MMOSERVER_SETTINGS' => 'MMOServer portal',
	'MMOSERVER_PORTAL_URL' => 'Portal address',
	'MMOSERVER_PORTAL_URL_EXPLAIN' => 'The account portal’s address, e.g. https://portal.example.com. It must use https.',
	'MMOSERVER_SHARED_SECRET' => 'Shared secret',
	'MMOSERVER_SHARED_SECRET_EXPLAIN' => 'The same value as <samp>shared_secret</samp> in the <samp>[forum]</samp> section of the portal’s portal.cfg (at least 32 characters).',

	// ACP: why the settings were refused
	'MMOSERVER_NOT_CONFIGURED' => 'Enter the portal address and the shared secret (at least 32 characters) first.',
	'MMOSERVER_WRONG_SECRET' => 'The portal refused the shared secret: it must match shared_secret in the [forum] section of portal.cfg.',
	'MMOSERVER_API_OFF' => 'The portal’s forum sign-in is off: set shared_secret in the [forum] section of portal.cfg and restart the portal.',
	'MMOSERVER_NO_PORTAL' => 'The portal did not answer at that address. Check the address (https) and that the portal is running.',
]);
