/*
---------------------------------------------------------------------------------------
This source file is part of SWG:ANH (Star Wars Galaxies - A New Hope - Server Emulator)

For more information, visit http://www.swganh.com

Copyright (c) 2006 - 2010 The SWG:ANH Team
---------------------------------------------------------------------------------------
Use of this source code is governed by the GPL v3 license that can be found
in the COPYING file or at http://www.gnu.org/licenses/gpl-3.0.html

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
---------------------------------------------------------------------------------------
*/

#ifndef ANH_ZONESERVER_LOOTMANAGER_H
#define ANH_ZONESERVER_LOOTMANAGER_H

#include <string>
#include <vector>

#include "Utils/typedefs.h"

class AttackableCreature;
class Database;

#define gLootManager LootManager::Instance()

// Loot on corpses (migration 110; docs/KNOWN_ISSUES.md #62): when a
// creature or NPC dies, its rules (loot_rules: humanoid NPCs, or a pattern
// on its name key) roll items from their pools (loot_pool_items, the
// client's loot templates) into its corpse, as temporary items; looting one
// makes the real item. Pools and chances are reconstructed data.
class LootManager
{
public:
    static LootManager* Instance() { return mSingleton; }
    static void Init(Database* database);

    // Rolls a dead creature's loot into its corpse.
    void dropLoot(AttackableCreature* creature);

private:
    explicit LootManager(Database* database);

    struct PoolItem
    {
        std::string pool;
        uint32      type;
        uint32      weight;
    };
    struct Rule
    {
        std::string pool;
        std::string match;   // "humanoid", or a LIKE pattern on the name key
        float       chanceFirst;
        float       chanceMore;
        uint32      maxItems;
    };

    bool _matches(const Rule& rule, AttackableCreature* creature) const;
    uint32 _pick(const std::string& pool) const;

    static LootManager* mSingleton;
    std::vector<PoolItem> mItems;
    std::vector<Rule>     mRules;
};

#endif
