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

#ifndef ANH_ZONESERVER_BUILDING_COLLISION_H
#define ANH_ZONESERVER_BUILDING_COLLISION_H

#include <map>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "Common/Footprint.h"
#include "Common/PortalLayout.h"

class Object;

// The buildings' outer walls, for line of sight outdoors (KNOWN_ISSUES #66,
// stage 2). Each building's object template names a portal layout (.pob);
// the list of which is navigation/building_layouts.txt
// (tools/client/building_layouts.py), and the layouts are the client's own
// files under navigation/ (data/navigation, linked next to the servers by
// build_server.sh; never in the repository). A layout's first cell (r0) is
// the outside: its collision mesh is the walls and roof. Without the list
// or a layout, buildings don't block sight, as before.
class BuildingCollision
{
public:
    static BuildingCollision* Instance();

    // Reads the list of layouts from `folder` (navigation/).
    void init(const std::string& folder);

    // Whether a building's outer walls stand between two outdoor points;
    // `blocker`, when given, gets the building that does.
    bool blocksSight(const glm::vec3& from, const glm::vec3& to, uint64_t* blocker = nullptr);

    // The building whose footprint the way on the ground from `from` to
    // `to` goes through first, or 0 (for the sight log).
    uint64_t footprintBetween(const glm::vec3& from, const glm::vec3& to);

    // A world position in a building's own coordinates (its layout's), as
    // the server places things in the building's cells
    // (Object::toBuildingCoordinates).
    static glm::vec3 toBuilding(const Object* building, const glm::vec3& world);
    // The reverse: a position in the building's coordinates in the world,
    // as Object::getWorldPosition.
    static glm::vec3 fromBuilding(const Object* building, const glm::vec3& local);

    // Walking round buildings (pathfinding, stage 1): when the straight way
    // on the ground from `from` to `to` goes through a building's
    // footprint, the first corner of the way round the nearest such
    // building, in `next` (its height is left to the caller), and true.
    // False when the way is clear, or when either end is in a footprint
    // already (it can't be gone round).
    bool wayRound(const glm::vec3& from, const glm::vec3& to, glm::vec3* next);

private:
    struct Outside
    {
        std::vector<common::LayoutTriangle> walls;
        glm::vec3 lo;
        glm::vec3 hi;
        float radius;  // around the building's origin, on the ground
        std::vector<common::GroundPoint> outline;  // the walls' footprint, in its coordinates
    };

    // A building's footprint in the world: `block`, the outline widened by a
    // walker's clearance; `corners`, a little wider again, the corners a
    // walker goes round by.
    struct Footprint
    {
        std::vector<common::GroundPoint> block;
        std::vector<common::GroundPoint> corners;
        glm::vec3 centre;
        float radius;
    };

    const Footprint* _footprint(const Object* building);

    const Outside* _outside(const std::string& model);

    std::string mFolder;
    std::map<std::string, std::string> mLayouts;                 // template -> .pob
    std::map<std::string, std::shared_ptr<Outside>> mOutsides;   // .pob -> walls (null: none)
    std::map<uint64_t, std::shared_ptr<Footprint>> mFootprints; // building -> footprint (null: none)
};

#define gBuildingCollision BuildingCollision::Instance()

#endif
