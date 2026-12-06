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

#ifndef ANH_ZONESERVER_FACTION_H
#define ANH_ZONESERVER_FACTION_H

#include <string>

#include "Common/FactionRules.h"
#include "CreatureEnums.h"
#include "CreatureObject.h"
#include "NPCObject.h"
#include "NPC_Enums.h"
#include "PlayerObject.h"

// The civil war's rules (Common/FactionRules.h) applied to creatures and
// players in the world (docs/FACTIONS.md).

inline common::FactionSide factionSideOf(CreatureObject* creature)
{
    PlayerObject* player = dynamic_cast<PlayerObject*>(creature);
    return common::FactionSide{std::string(creature->getFaction().getAnsi()),
                               player ? player->getFactionStatus() : uint8(0), player != NULL};
}

inline bool areFactionEnemies(CreatureObject* a, CreatureObject* b)
{
    return a && b && common::AreFactionEnemies(factionSideOf(a), factionSideOf(b));
}

// Whether two players may fight: a duel both agreed to, or the civil war
// (both Special Forces, on opposing sides; docs/FACTIONS.md).
inline bool playersMayFight(PlayerObject* a, PlayerObject* b)
{
    return a && b && a != b
        && ((a->checkDuelList(b) && b->checkDuelList(a)) || areFactionEnemies(a, b));
}

// What a viewer sees of a creature's PvP status: its own flags, and an
// enemy of the viewer's side shows as one (attackable, aggressive, a red
// name).
inline uint32 pvpStatusSeenBy(CreatureObject* creature, CreatureObject* viewer)
{
    uint32 status = creature->getPvPStatus();
    // Only one that can fight shows as an enemy: a side's recruiters and
    // other townsfolk can't, so they stay as they are.
    NPCObject* npc = dynamic_cast<NPCObject*>(creature);
    if (npc && npc->getNpcFamily() != NpcFamily_AttackableCreatures)
    {
        return status;
    }
    if (areFactionEnemies(creature, viewer))
    {
        status |= CreaturePvPStatus_Attackable | CreaturePvPStatus_Aggressive | CreaturePvPStatus_Enemy;
    }
    return status;
}

#endif
