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

#include "LootManager.h"

#include <memory>

#include "AttackableCreature.h"
#include "Inventory.h"
#include "NonPersistentItemFactory.h"
#include "WorldManager.h"

#include "DatabaseManager/Database.h"
#include "DatabaseManager/DatabaseResult.h"
#include "Utils/logger.h"
#include "Utils/rand.h"

#include <cppconn/resultset.h>

LootManager* LootManager::mSingleton = NULL;

namespace {
// A LIKE pattern ('%' any run, '_' one character) against a name.
bool like(const char* pattern, const char* text)
{
    if (!*pattern)
    {
        return !*text;
    }
    if (*pattern == '%')
    {
        for (const char* t = text;; ++t)
        {
            if (like(pattern + 1, t))
            {
                return true;
            }
            if (!*t)
            {
                return false;
            }
        }
    }
    return *text && (*pattern == '_' || *pattern == *text) && like(pattern + 1, text + 1);
}

float roll()
{
    return static_cast<float>(gRandom->getRand() % 10000) / 10000.0f;
}
}

void LootManager::Init(Database* database)
{
    if (!mSingleton)
    {
        mSingleton = new LootManager(database);
    }
}

LootManager::LootManager(Database* database)
{
    // Loaded once at start; a server without migration 110 drops credits only.
    if (DatabaseResult* result = database->executeSynchSql(
            "SELECT pool, item_type_id, weight FROM %s.loot_pool_items", database->galaxy()))
    {
        if (result->getResultSet())
        {
            std::unique_ptr<sql::ResultSet>& rows = result->getResultSet();
            while (rows->next())
            {
                mItems.push_back(PoolItem{rows->getString(1), rows->getUInt(2), rows->getUInt(3)});
            }
        }
        database->destroyResult(result);
    }
    if (DatabaseResult* result = database->executeSynchSql(
            "SELECT pool, npc_match, chance_first, chance_more, max_items FROM %s.loot_rules ORDER BY id", database->galaxy()))
    {
        if (result->getResultSet())
        {
            std::unique_ptr<sql::ResultSet>& rows = result->getResultSet();
            while (rows->next())
            {
                mRules.push_back(Rule{rows->getString(1), rows->getString(2), static_cast<float>(rows->getDouble(3)),
                                      static_cast<float>(rows->getDouble(4)), rows->getUInt(5)});
            }
        }
        database->destroyResult(result);
    }
    LOG(INFO) << "LootManager: " << mItems.size() << " loot items, " << mRules.size() << " rules";
}

bool LootManager::_matches(const Rule& rule, AttackableCreature* creature) const
{
    if (rule.match == "humanoid")
    {
        return creature->hasInternalAttribute("creature_humanoid")
            && creature->getInternalAttribute<std::string>("creature_humanoid") != "0";
    }
    return like(rule.match.c_str(), creature->getSpeciesString().getAnsi());
}

uint32 LootManager::_pick(const std::string& pool) const
{
    uint32 total = 0;
    for (const PoolItem& item : mItems)
    {
        if (item.pool == pool)
        {
            total += item.weight;
        }
    }
    if (!total)
    {
        return 0;
    }
    uint32 at = gRandom->getRand() % total;
    for (const PoolItem& item : mItems)
    {
        if (item.pool != pool)
        {
            continue;
        }
        if (at < item.weight)
        {
            return item.type;
        }
        at -= item.weight;
    }
    return 0;
}

void LootManager::dropLoot(AttackableCreature* creature)
{
    Inventory* inventory = creature ? dynamic_cast<Inventory*>(creature->getEquipManager()->getEquippedObject(CreatureEquipSlot_Inventory)) : NULL;
    if (!inventory)
    {
        return;
    }
    // "Capped the max number of components that can be found off a single
    // creature in loot at 10" (patch notes, 2003).
    uint32 dropped = 0;
    uint32 matched = 0;
    for (const Rule& rule : mRules)
    {
        if (!_matches(rule, creature))
        {
            continue;
        }
        ++matched;
        float chance = rule.chanceFirst;
        for (uint32 n = 0; n < rule.maxItems && dropped < 10 && roll() < chance; ++n)
        {
            if (uint32 type = _pick(rule.pool))
            {
                NonPersistentItemFactory::Instance()->requestObject(inventory, type, gWorldManager->getRandomNpId());
                ++dropped;
                LOG(INFO) << "Loot: " << creature->getSpeciesString().getAnsi() << " " << creature->getId()
                          << " drops item type " << type << " (" << rule.pool << ")";
            }
            chance = rule.chanceMore;
        }
    }
    LOG(INFO) << "Loot: " << creature->getSpeciesString().getAnsi() << " " << creature->getId() << " died: humanoid "
              << (creature->hasInternalAttribute("creature_humanoid") ? creature->getInternalAttribute<std::string>("creature_humanoid") : std::string("none"))
              << ", " << matched << " rule(s) matched, " << dropped << " item(s)";
}
