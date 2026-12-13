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

#include "ZoneServer/WanderManager.h"

#include <cmath>
#include <string>

#include "Utils/logger.h"
#include "Utils/rand.h"

#include "ZoneServer/BuildingCollision.h"
#include "ZoneServer/Heightmap.h"
#include "ZoneServer/NPCObject.h"
#include "ZoneServer/WorldManager.h"

namespace {
const float kRadius = 8.0f;        // how far from its post it goes
const float kRadiusIndoors = 4.0f; // in a room
const float kSpeed = 1.0f;         // metres a second
const uint64 kPauseMin = 4000;     // ms
const uint64 kPauseSpread = 8000;  // ms, added at random
}  // namespace

WanderManager* WanderManager::Instance()
{
    static WanderManager instance;
    return &instance;
}

bool WanderManager::wanders(const std::string& model)
{
    static const char* kModels[] = {
        "object/mobile/shared_r2.iff", "object/mobile/shared_r3.iff", "object/mobile/shared_r4.iff",
        "object/mobile/shared_r5.iff", "object/mobile/shared_eg6_power_droid.iff",
        "object/mobile/shared_le_repair_droid.iff", "object/mobile/shared_ra7_bug_droid.iff",
        "object/mobile/shared_mouse_droid.iff"};
    for (const char* m : kModels)
    {
        if (model == m)
        {
            return true;
        }
    }
    return false;
}

void WanderManager::add(NPCObject* npc)
{
    if (!npc || !wanders(npc->getModelString().getAnsi()))
    {
        return;
    }
    Wanderer w;
    w.home = npc->mPosition;
    w.target = npc->mPosition;
    w.nextMove = gWorldManager->GetCurrentGlobalTick() + kPauseMin + gRandom->getRand() % kPauseSpread;
    mWanderers[npc->getId()] = w;
}

void WanderManager::remove(uint64 id)
{
    mWanderers.erase(id);
}

void WanderManager::process(uint64 now)
{
    for (auto it = mWanderers.begin(); it != mWanderers.end();)
    {
        NPCObject* npc = dynamic_cast<NPCObject*>(gWorldManager->getObjectById(it->first));
        if (!npc)
        {
            it = mWanderers.erase(it);
            continue;
        }
        Wanderer& w = it->second;
        ++it;
        // Only with someone to see it.
        if (npc->getRegisteredWatchers()->empty())
        {
            continue;
        }
        bool indoors = npc->getParentId() != 0;
        if (!w.moving)
        {
            if (now < w.nextMove)
            {
                continue;
            }
            // Somewhere near its post.
            float angle = float(gRandom->getRand() % 3600) * 3.14159265f / 1800.0f;
            float distance = (indoors ? kRadiusIndoors : kRadius) * float(gRandom->getRand() % 1000) / 1000.0f;
            w.target = w.home + glm::vec3(std::sin(angle) * distance, 0.0f, std::cos(angle) * distance);
            w.moving = true;
        }
        // A step toward it (round the walls in the way; indoors, over its
        // room's floor), at a droid's pace.
        glm::vec3 toward = w.target;
        glm::vec3 corner;
        if (indoors)
        {
            Object* building = const_cast<Object*>(npc->getRootParent());
            int cell = BuildingCollision::cellIndex(building, npc->getParentId());
            if (!gBuildingCollision->nextStepInCell(building, cell, npc->mPosition, w.target, &corner))
            {
                // No floor, or no way there: it stays put a while.
                w.moving = false;
                w.nextMove = now + kPauseMin + gRandom->getRand() % kPauseSpread;
                continue;
            }
            toward = corner;
        }
        else if (gBuildingCollision->nextStep(npc->mPosition, w.target, &corner))
        {
            toward = corner;
        }
        glm::vec3 d = toward - npc->mPosition;
        d.y = 0;
        float length = glm::length(d);
        float left = glm::length(glm::vec2(w.target.x - npc->mPosition.x, w.target.z - npc->mPosition.z));
        if (length < 0.05f || left < 0.3f)
        {
            w.moving = false;
            w.nextMove = now + kPauseMin + gRandom->getRand() % kPauseSpread;
            continue;
        }
        float t = std::min(kSpeed, length) / length;
        glm::vec3 position = npc->mPosition + d * t;
        if (indoors)
        {
            position.y = npc->mPosition.y + (toward.y - npc->mPosition.y) * t;  // the floor's height
        }
        else if (Heightmap::isHeightmapCacheAvaliable())
        {
            position.y = gHeightmap->getCachedHeight(position.x, position.z);
        }
        npc->updatePosition(npc->getParentId(), position);
    }
}
