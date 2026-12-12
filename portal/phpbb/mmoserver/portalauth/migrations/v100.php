<?php
/**
 * MMOServer portal sign-in for phpBB.
 *
 * @license GNU General Public License, version 2 (GPL-2.0)
 */

namespace mmoserver\portalauth\migrations;

class v100 extends \phpbb\db\migration\migration
{
	public function effectively_installed()
	{
		return isset($this->config['mmoserver_portal_url']);
	}

	public static function depends_on()
	{
		return ['\phpbb\db\migration\data\v330\v330'];
	}

	public function update_schema()
	{
		return [
			'add_tables' => [
				// One forum account per game account.
				$this->table_prefix . 'mmoserver_links' => [
					'COLUMNS' => [
						'user_id' => ['UINT', 0],
						'account_id' => ['UINT:11', 0],
						'linked_at' => ['TIMESTAMP', 0],
					],
					'PRIMARY_KEY' => 'user_id',
					'KEYS' => [
						'account_id' => ['UNIQUE', 'account_id'],
					],
				],
			],
		];
	}

	public function revert_schema()
	{
		return [
			'drop_tables' => [$this->table_prefix . 'mmoserver_links'],
		];
	}

	public function update_data()
	{
		return [
			['config.add', ['mmoserver_portal_url', '']],
			['config.add', ['mmoserver_shared_secret', '']],
		];
	}
}
