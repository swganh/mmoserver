<?php
/**
 * Tests for the sign-in rules and the sign-in method, without phpBB: the
 * few phpBB classes they use are stood in for below.
 *
 *     php tests/run.php
 *
 * With PORTAL_URL and PORTAL_SECRET set (a running portal with that
 * shared_secret, and an account PORTAL_USER / PORTAL_PASSWORD), it also
 * checks the HTTP client against the real portal.
 */

namespace {
	define('IN_PHPBB', true);
	define('ANONYMOUS', 1);
	define('USER_NORMAL', 0);
	define('USER_INACTIVE', 1);
	define('USER_IGNORE', 2);
	define('GROUP_SPECIAL', 3);
	define('LOGIN_SUCCESS', 3);
	define('LOGIN_SUCCESS_CREATE_PROFILE', 20);
	define('LOGIN_ERROR_USERNAME', 10);
	define('LOGIN_ERROR_PASSWORD', 11);
	define('LOGIN_ERROR_ACTIVE', 12);
	define('LOGIN_ERROR_ATTEMPTS', 13);
	define('LOGIN_ERROR_EXTERNAL_AUTH', 14);

	function utf8_clean_string($text)
	{
		return strtolower(trim($text));
	}
}

namespace phpbb\config {
	class config implements \ArrayAccess
	{
		private $values;
		public function __construct(array $values) { $this->values = $values; }
		public function offsetExists($k): bool { return isset($this->values[$k]); }
		#[\ReturnTypeWillChange]
		public function offsetGet($k) { return isset($this->values[$k]) ? $this->values[$k] : null; }
		public function offsetSet($k, $v): void { $this->values[$k] = $v; }
		public function offsetUnset($k): void { unset($this->values[$k]); }
	}
}

namespace phpbb\language {
	class language
	{
		public function add_lang($set, $ext = '') {}
		public function lang($key) { return $key; }
	}
}

namespace phpbb\passwords {
	class manager
	{
		public function hash($password) { return 'h:' . $password; }
		public function check($password, $hash) { return $hash === 'h:' . $password; }
	}
}

namespace phpbb\request {
	interface request_interface {}
	class request implements request_interface {}
}

namespace phpbb {
	class user
	{
		public $ip = '203.0.113.9';
		public $data = ['user_id' => 1];
	}
}

namespace phpbb\db\driver {
	interface driver_interface {}
}

namespace phpbb\auth\provider {
	interface provider_interface
	{
		public function login($username, $password);
	}
	abstract class base implements provider_interface
	{
		public function init() { return false; }
	}
	/** phpBB's own sign-in: records what it was asked. */
	class db implements provider_interface
	{
		public $calls = [];
		public function login($username, $password)
		{
			$this->calls[] = $username;
			return ['status' => 'LOCAL', 'error_msg' => false, 'user_row' => ['user_id' => 0]];
		}
	}
}

namespace {
	$root = dirname(__DIR__);
	require $root . '/service/decider.php';
	require $root . '/service/portal_client.php';
	require $root . '/service/accounts.php';
	require $root . '/auth/provider/mmoserver.php';

	use mmoserver\portalauth\service\decider;

	/** The portal, answering from a table instead of over HTTP. */
	class fake_portal extends \mmoserver\portalauth\service\portal_client
	{
		public $answers = [];
		public $asked = [];
		public function __construct() {}
		public function login($username, $password, $ip)
		{
			$this->asked[] = [$username, $ip];
			$key = $username . ':' . $password;
			if (isset($this->answers[$key])) { return $this->answers[$key]; }
			return isset($this->answers['*']) ? $this->answers['*'] : ['result' => 'wrong'];
		}
	}

	/** Forum accounts in memory. */
	class fake_accounts extends \mmoserver\portalauth\service\accounts
	{
		public $users = [];   // user_id => row
		public $links = [];   // user_id => account_id
		public $updates = [];
		public function __construct() {}
		private function with_link($row)
		{
			$row['mmoserver_account_id'] = isset($this->links[$row['user_id']]) ? $this->links[$row['user_id']] : null;
			return $row;
		}
		public function user_for_account($account_id)
		{
			$user_id = array_search($account_id, $this->links, true);
			return $user_id === false ? null : $this->with_link($this->users[$user_id]);
		}
		public function user_by_name($username)
		{
			foreach ($this->users as $row)
			{
				if (utf8_clean_string($row['username']) === utf8_clean_string($username)) { return $this->with_link($row); }
			}
			return null;
		}
		public function is_linked($user_id) { return isset($this->links[$user_id]); }
		public function link($user_id, $account_id) { $this->links[$user_id] = $account_id; }
		public function update_user($user_id, array $changes)
		{
			$this->updates[] = [$user_id, $changes];
			$this->users[$user_id] = array_merge($this->users[$user_id], $changes);
		}
		public function registered_group_id() { return 2; }
		public function add($user_id, $username, $password, $email = '')
		{
			$this->users[$user_id] = ['user_id' => $user_id, 'username' => $username, 'username_clean' => strtolower($username),
				'user_password' => 'h:' . $password, 'user_passchg' => 0, 'user_email' => $email, 'user_type' => USER_NORMAL,
				'user_login_attempts' => 0];
		}
	}

	$failures = 0;
	$count = 0;
	function check($name, $got, $want)
	{
		global $failures, $count;
		$count++;
		if ($got !== $want)
		{
			$failures++;
			echo "FAIL $name\n  got:  " . var_export($got, true) . "\n  want: " . var_export($want, true) . "\n";
		}
	}

	function setup()
	{
		$portal = new fake_portal();
		$accounts = new fake_accounts();
		$db = new \phpbb\auth\provider\db();
		$provider = new \mmoserver\portalauth\auth\provider\mmoserver(
			new \phpbb\config\config(['new_member_post_limit' => 0]),
			new \phpbb\language\language(),
			new \phpbb\passwords\manager(),
			new \phpbb\request\request(),
			new \phpbb\user(),
			$db, $portal, $accounts
		);
		return [$provider, $portal, $accounts, $db];
	}

	function ok($id, $name, $email = '')
	{
		return ['result' => 'ok', 'account' => ['id' => $id, 'username' => $name, 'email' => $email]];
	}

	// --- The rules ------------------------------------------------------------
	$never = function () { throw new \LogicException('local password checked when it should not be'); };
	$yes = function () { return true; };
	$no = function () { return false; };
	$linked = ['user_id' => 5, 'mmoserver_account_id' => 7];
	$unlinked = ['user_id' => 6, 'mmoserver_account_id' => null];

	check('portal down: local', decider::decide('unreachable', null, $linked, $never), decider::FALLBACK_LOCAL);
	check('limited', decider::decide('limited', null, null, $never), decider::REFUSE_LIMITED);
	check('banned', decider::decide('banned', null, $linked, $never), decider::REFUSE_BANNED);
	check('ok, linked', decider::decide('ok', $linked, $linked, $never), decider::LOGIN_LINKED);
	check('ok, new name', decider::decide('ok', null, null, $never), decider::CREATE);
	check('ok, same name, same password: link', decider::decide('ok', null, $unlinked, $yes), decider::LINK_AND_LOGIN);
	check('ok, same name, other password: taken', decider::decide('ok', null, $unlinked, $no), decider::REFUSE_NAME_TAKEN);
	check('ok, name linked elsewhere: taken', decider::decide('ok', null, $linked, $never), decider::REFUSE_NAME_TAKEN);
	check('wrong, linked user: refused', decider::decide('wrong', null, $linked, $never), decider::REFUSE_WRONG);
	check('wrong, forum-only user: local', decider::decide('wrong', null, $unlinked, $never), decider::FALLBACK_LOCAL);
	check('wrong, no forum user: local', decider::decide('wrong', null, null, $never), decider::FALLBACK_LOCAL);
	check('unknown answer: as wrong', decider::decide('???', null, $linked, $never), decider::REFUSE_WRONG);

	// Passwords go only over https, or plain http to this machine itself.
	$allowed = function ($url) { return \mmoserver\portalauth\service\portal_client::url_allowed($url); };
	check('url: https', $allowed('https://portal.example.com/api/forum/login'), true);
	check('url: HTTPS in capitals', $allowed('HTTPS://portal.example.com'), true);
	check('url: http localhost', $allowed('http://localhost:8080/api/forum/login'), true);
	check('url: http 127.0.0.1', $allowed('http://127.0.0.1:8080/api/forum/login'), true);
	check('url: http ::1', $allowed('http://[::1]:8080/api/forum/login'), true);
	check('url: plain http elsewhere', $allowed('http://portal.example.com'), false);
	check('url: localhost as a prefix', $allowed('http://localhost.attacker.example/api'), false);
	check('url: 127.0.0.1 as a prefix', $allowed('http://127.0.0.1.attacker.example/api'), false);
	check('url: loopback as user info', $allowed('http://127.0.0.1@attacker.example/api'), false);
	check('url: no scheme', $allowed('portal.example.com'), false);
	check('url: other scheme', $allowed('ftp://127.0.0.1/'), false);

	// --- The sign-in method ---------------------------------------------------

	// First sign-in with a game account: a forum account is made, then linked.
	list($provider, $portal, $accounts) = setup();
	$portal->answers['Han:pw1'] = ok(7, 'Han', 'han@example.com');
	$r = $provider->login('Han', 'pw1');
	check('create: status', $r['status'], LOGIN_SUCCESS_CREATE_PROFILE);
	check('create: name', $r['user_row']['username'], 'Han');
	check('create: saved password', $r['user_row']['user_password'], 'h:pw1');
	check('create: email', $r['user_row']['user_email'], 'han@example.com');
	check('create: group', $r['user_row']['group_id'], 2);
	check('create: player address sent to the portal', $portal->asked[0][1], '203.0.113.9');
	$accounts->add(42, 'Han', 'pw1', 'han@example.com');   // phpBB's user_add
	$accounts->user_created(42, 'Han');                     // core.user_add_after
	check('create: linked', $accounts->links, [42 => 7]);

	// Later, with a password changed on the portal: signed in, copy updated.
	$portal->answers = ['Han:pw2' => ok(7, 'Han', 'new@example.com')];
	$r = $provider->login('Han', 'pw2');
	check('linked: status', $r['status'], LOGIN_SUCCESS);
	check('linked: user', $r['user_row']['user_id'], 42);
	check('linked: saved password updated', $accounts->users[42]['user_password'], 'h:pw2');
	check('linked: email updated', $accounts->users[42]['user_email'], 'new@example.com');
	check('linked: no link column in user_row', isset($r['user_row']['mmoserver_account_id']), false);

	// The old password no longer works while the portal is up...
	list(, , , $db) = [null, null, null, null];
	$portal->answers = [];
	$r = $provider->login('Han', 'pw1');
	check('old password: refused', $r['status'], LOGIN_ERROR_PASSWORD);

	// ...and with the portal down, the last good password does.
	list($provider, $portal, $accounts, $db) = setup();
	$accounts->add(42, 'Han', 'pw2');
	$accounts->link(42, 7);
	$portal->answers['*'] = ['result' => 'unreachable'];
	$r = $provider->login('Han', 'pw2');
	check('portal down: phpBB checks it', [$r['status'], $db->calls], ['LOCAL', ['Han']]);

	// A forum-only account (the forum's admin) keeps its own password.
	list($provider, $portal, $accounts, $db) = setup();
	$accounts->add(2, 'admin', 'forumpw');
	$r = $provider->login('admin', 'forumpw');
	check('forum-only: phpBB checks it', [$r['status'], $db->calls], ['LOCAL', ['admin']]);

	// Someone registers "admin" in the game: they don't get the forum's admin.
	$portal->answers['admin:attacker'] = ok(99, 'admin');
	$r = $provider->login('admin', 'attacker');
	check('takeover: refused', [$r['status'], $r['error_msg']], [LOGIN_ERROR_EXTERNAL_AUTH, 'MMOSERVER_NAME_TAKEN']);
	check('takeover: not linked', $accounts->links, []);

	// The real owner of both, same password: joined.
	$portal->answers['admin:forumpw'] = ok(3, 'admin');
	$r = $provider->login('admin', 'forumpw');
	check('join: status', [$r['status'], $r['user_row']['user_id']], [LOGIN_SUCCESS, 2]);
	check('join: linked', $accounts->links, [2 => 3]);

	// Banned and rate-limited game accounts.
	list($provider, $portal, $accounts, $db) = setup();
	$portal->answers['Han:pw'] = ['result' => 'banned'];
	check('banned', $provider->login('Han', 'pw')['error_msg'], 'MMOSERVER_BANNED');
	$portal->answers['Han:pw'] = ['result' => 'limited'];
	check('limited', $provider->login('Han', 'pw')['status'], LOGIN_ERROR_ATTEMPTS);
	check('limited: phpBB not asked', $db->calls, []);

	// An inactive linked forum account stays out.
	list($provider, $portal, $accounts) = setup();
	$accounts->add(42, 'Han', 'pw');
	$accounts->users[42]['user_type'] = USER_INACTIVE;
	$accounts->link(42, 7);
	$portal->answers['Han:pw'] = ok(7, 'Han');
	check('inactive', $provider->login('Han', 'pw')['status'], LOGIN_ERROR_ACTIVE);

	// --- The HTTP client against a real portal (optional) ---------------------
	$url = getenv('PORTAL_URL');
	if ($url)
	{
		$config = new \phpbb\config\config([
			'mmoserver_portal_url' => $url,
			'mmoserver_shared_secret' => getenv('PORTAL_SECRET'),
		]);
		$client = new \mmoserver\portalauth\service\portal_client($config);
		check('portal: settings ok', $client->check_settings(), null);
		$r = $client->login(getenv('PORTAL_USER'), getenv('PORTAL_PASSWORD'), '198.51.100.1');
		check('portal: right password', $r['result'], 'ok');
		check('portal: account name', isset($r['account']['username']) ? $r['account']['username'] : null, getenv('PORTAL_USER'));
		check('portal: wrong password', $client->login(getenv('PORTAL_USER'), 'nope', '198.51.100.1')['result'], 'wrong');

		$bad = new \mmoserver\portalauth\service\portal_client(new \phpbb\config\config([
			'mmoserver_portal_url' => $url, 'mmoserver_shared_secret' => str_repeat('x', 40)]));
		check('portal: wrong secret', $bad->check_settings(), 'MMOSERVER_WRONG_SECRET');
		check('portal: wrong secret means unreachable', $bad->login('a', 'b', '')['result'], 'unreachable');

		$plain = new \mmoserver\portalauth\service\portal_client(new \phpbb\config\config([
			'mmoserver_portal_url' => 'http://portal.example.com', 'mmoserver_shared_secret' => str_repeat('x', 40)]));
		check('portal: no plain http', $plain->login('a', 'b', '')['result'], 'unreachable');

		$gone = new \mmoserver\portalauth\service\portal_client(new \phpbb\config\config([
			'mmoserver_portal_url' => 'http://127.0.0.1:9', 'mmoserver_shared_secret' => str_repeat('x', 40)]));
		check('portal: nothing there', $gone->check_settings(), 'MMOSERVER_NO_PORTAL');
	}

	echo ($failures ? "$failures of $count checks failed\n" : "all $count checks passed\n");
	exit($failures ? 1 : 0);
}
