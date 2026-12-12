<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

namespace mmoserver\portalauth\service;

/**
 * Talks to the portal's forum API (portal/mmoportal/views/forum_api.py).
 */
class portal_client
{
	/** Seconds to wait for the portal before falling back to the forum's own check. */
	const TIMEOUT = 6;

	/** @var \ArrayAccess phpBB's config */
	protected $config;

	public function __construct(\ArrayAccess $config)
	{
		$this->config = $config;
	}

	public function is_configured()
	{
		return $this->portal_url() !== '' && strlen((string) $this->config['mmoserver_shared_secret']) >= 32;
	}

	public function portal_url()
	{
		return rtrim(trim((string) $this->config['mmoserver_portal_url']), '/');
	}

	/**
	 * Checks a username and password.
	 *
	 * @return array ['result' => ok|wrong|banned|limited|unreachable, 'account' => [...] when ok]
	 */
	public function login($username, $password, $ip)
	{
		$answer = $this->request('POST', '/api/forum/login', [
			'username' => (string) $username,
			'password' => (string) $password,
			'ip' => (string) $ip,
		]);
		if ($answer === null || !isset($answer['result']))
		{
			return ['result' => 'unreachable'];
		}
		$result = (string) $answer['result'];
		if ($result === 'ok')
		{
			$account = isset($answer['account']) && is_array($answer['account']) ? $answer['account'] : [];
			if (empty($account['id']) || !isset($account['username']))
			{
				return ['result' => 'unreachable'];
			}
			return ['result' => 'ok', 'account' => [
				'id' => (int) $account['id'],
				'username' => (string) $account['username'],
				'email' => isset($account['email']) ? (string) $account['email'] : '',
			]];
		}
		if (in_array($result, ['wrong', 'banned', 'limited'], true))
		{
			return ['result' => $result];
		}
		return ['result' => 'unreachable'];
	}

	/**
	 * For the ACP: null if the portal answers with these settings, otherwise
	 * what went wrong.
	 */
	public function check_settings()
	{
		if (!$this->is_configured())
		{
			return 'MMOSERVER_NOT_CONFIGURED';
		}
		$status = 0;
		$answer = $this->request('GET', '/api/forum/ping', null, $status);
		if ($answer !== null && !empty($answer['ok']))
		{
			return null;
		}
		if ($status === 403)
		{
			return 'MMOSERVER_WRONG_SECRET';
		}
		if ($status === 404)
		{
			return 'MMOSERVER_API_OFF';
		}
		return 'MMOSERVER_NO_PORTAL';
	}

	/**
	 * Whether passwords may be sent to this URL: https anywhere, plain http
	 * only to this machine (exactly localhost, 127.0.0.1 or ::1, so that
	 * names such as localhost.example.com don't pass).
	 */
	public static function url_allowed($url)
	{
		$parts = parse_url((string) $url);
		if ($parts === false || empty($parts['scheme']) || empty($parts['host']))
		{
			return false;
		}
		if (isset($parts['user']) || isset($parts['pass']))
		{
			return false;
		}
		$scheme = strtolower($parts['scheme']);
		if ($scheme === 'https')
		{
			return true;
		}
		$host = strtolower(trim($parts['host'], '[]'));
		return $scheme === 'http' && in_array($host, ['localhost', '127.0.0.1', '::1'], true);
	}

	/**
	 * @return array|null the decoded JSON answer, or null if there was none
	 */
	protected function request($method, $path, $body = null, &$status = 0)
	{
		$status = 0;
		if (!$this->is_configured())
		{
			return null;
		}
		$url = $this->portal_url() . $path;
		if (!self::url_allowed($url))
		{
			// Passwords only travel encrypted.
			return null;
		}
		$headers = [
			'Authorization: Bearer ' . $this->config['mmoserver_shared_secret'],
			'Accept: application/json',
		];
		$payload = null;
		if ($body !== null)
		{
			$payload = json_encode($body);
			$headers[] = 'Content-Type: application/json';
		}

		if (function_exists('curl_init'))
		{
			$ch = curl_init($url);
			curl_setopt_array($ch, [
				CURLOPT_CUSTOMREQUEST => $method,
				CURLOPT_HTTPHEADER => $headers,
				CURLOPT_RETURNTRANSFER => true,
				CURLOPT_CONNECTTIMEOUT => self::TIMEOUT,
				CURLOPT_TIMEOUT => self::TIMEOUT,
				CURLOPT_FOLLOWLOCATION => false,
				CURLOPT_SSL_VERIFYPEER => true,
				CURLOPT_SSL_VERIFYHOST => 2,
			]);
			if ($payload !== null)
			{
				curl_setopt($ch, CURLOPT_POSTFIELDS, $payload);
			}
			$text = curl_exec($ch);
			$status = (int) curl_getinfo($ch, CURLINFO_HTTP_CODE);
			curl_close($ch);
		}
		else
		{
			$context = stream_context_create(['http' => [
				'method' => $method,
				'header' => implode("\r\n", $headers),
				'content' => $payload === null ? '' : $payload,
				'timeout' => self::TIMEOUT,
				'ignore_errors' => true,
				'follow_location' => 0,
			]]);
			$text = @file_get_contents($url, false, $context);
			if (isset($http_response_header[0]) && preg_match('#^HTTP/\S+\s+(\d{3})#', $http_response_header[0], $m))
			{
				$status = (int) $m[1];
			}
		}

		if ($text === false || $status !== 200)
		{
			return null;
		}
		$answer = json_decode($text, true);
		return is_array($answer) ? $answer : null;
	}
}
