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

#ifndef ANH_ZONESERVER_WANDER_MANAGER_H
#define ANH_ZONESERVER_WANDER_MANAGER_H

#include <map>
#include <string>

#include <glm/glm.hpp>

#include "Utils/typedefs.h"

class NPCObject;

// City droids wander (ambient life): R2 to R5 astromechs, power, repair, bug
// and mouse droids that are filler NPCs (persistent_npcs, family 2) stroll
// about near where they stand, a short walk at a time with a pause between,
// round the walls in the way (BuildingCollision::nextStep); one indoors
// over its room's floor, round the room's walls and fixtures, nearer its
// post. Only while a player is near enough to see it.
//
// RECONSTRUCTED: which droids, how far (8 m from their post, 4 m in a
// room), how fast
// (1 m/s) and how long they pause (4-12 s) are chosen to look like live's
// city droids as players remember them, not from a source.
class WanderManager
{
public:
    static WanderManager* Instance();

    // A filler NPC added to the world: it wanders if it is a city droid.
    void add(NPCObject* npc);
    void remove(uint64 id);

    // Every second (WorldManager's various updates).
    void process(uint64 now);

    // Whether a model wanders (its object template).
    static bool wanders(const std::string& model);

private:
    struct Wanderer
    {
        glm::vec3 home;
        glm::vec3 target;
        bool moving = false;
        uint64 nextMove = 0;
    };

    std::map<uint64, Wanderer> mWanderers;
};

#define gWanderManager WanderManager::Instance()

#endif
