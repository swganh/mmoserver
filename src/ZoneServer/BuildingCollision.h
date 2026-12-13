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
#include <unordered_map>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "Common/FloorMap.h"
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

    // Reads the list of layouts from `folder` (navigation/), and the
    // planet's scenery (scenery_<planet>.txt, tools/client/scenery.py): the
    // walls, pillars, archways and the like the client places itself, from
    // its world snapshot, which the server has no objects for.
    void init(const std::string& folder, const std::string& planet);

    // Whether a building's outer walls stand between two outdoor points;
    // `blocker`, when given, gets the building that does.
    bool blocksSight(const glm::vec3& from, const glm::vec3& to, uint64_t* blocker = nullptr);

    // The building or piece of scenery whose footprint the way on the
    // ground from `from` to `to` goes through, or 0 (for the sight log).
    uint64_t footprintBetween(const glm::vec3& from, const glm::vec3& to);

    // What an id from blocksSight or footprintBetween is: a building's
    // template, or a piece of scenery's.
    std::string describe(uint64_t id);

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

    // Finding the way round walls (pathfinding, stage 2): when a walker's
    // straight way from `from` to `to` would go through the walls of a
    // building or a piece of scenery (at knee and chest height), the next
    // point to walk to, in `next` (its height left to the caller), and
    // true: over a half-metre grid of the ground round them, the walls
    // drawn in from their own triangles (common::GridPath). False when the
    // straight way is clear, or there is no way round within the grid.
    bool nextStep(const glm::vec3& from, const glm::vec3& to, glm::vec3* next);

    // Indoors (pathfinding, indoors). A building's portal layout (its cells,
    // their doorways), or null; its cells are its CellObjects in the order
    // of their ids, as the client's snapshot numbers them (cell k is the
    // building's k-th, 1 up; 0 is outdoors).
    const common::PortalLayout* layoutOf(const Object* building);
    static int cellIndex(Object* building, uint64_t cellId);
    static uint64_t cellId(Object* building, int index);

    // Whether a line between two points in a building (its coordinates),
    // in cells a and b, can be seen along: in the same cell, or through a
    // doorway between the two (cell 0 being outdoors).
    bool seesBetween(const Object* building, int a, const glm::vec3& pa, int b, const glm::vec3& pb);

    // Walking inside a cell (pathfinding, indoors): the next point from
    // `from` toward `to` (both in the building's coordinates) over the
    // cell's floor, round its walls and fixtures, at the floor's height;
    // false without a floor for the cell or a way over it.
    bool nextStepInCell(const Object* building, int cell, const glm::vec3& from, const glm::vec3& to, glm::vec3* next);

private:
    struct Outside
    {
        std::vector<common::LayoutTriangle> walls;
        glm::vec3 lo;
        glm::vec3 hi;
        float radius;  // around the building's origin, on the ground
        std::vector<common::GroundPoint> outline;  // the walls' footprint, in its coordinates
    };

    // A building's or a piece of scenery's footprint in the world: `block`,
    // the outline widened by a walker's clearance; `corners`, a little
    // wider again, the corners a walker goes round by.
    struct Footprint
    {
        std::vector<common::GroundPoint> block;
        std::vector<common::GroundPoint> corners;
        glm::vec3 centre;
        float radius;
    };

    // A piece of scenery: its walls in the world, their box, its
    // footprint (none for one too low to walk round).
    struct Piece
    {
        uint64_t id;          // the snapshot's object id
        std::string model;
        std::vector<common::LayoutTriangle> walls;
        glm::vec3 lo;
        glm::vec3 hi;
        std::shared_ptr<Footprint> footprint;
        // Whether it is one of the server's own buildings (whose walls come
        // from their layouts): -1 not yet known.
        int server = -1;
    };

    const Footprint* _footprint(const Object* building);
    // A building's outer walls in the world, and their box.
    struct Placed
    {
        std::vector<common::LayoutTriangle> walls;
        glm::vec3 lo;
        glm::vec3 hi;
    };
    const Placed* _placed(const Object* building);
    // The walls near the box from lo to hi (buildings' and scenery's), each
    // building's or piece's together, with its box.
    struct WallGroup
    {
        const std::vector<common::LayoutTriangle>* walls;
        glm::vec3 lo;
        glm::vec3 hi;
    };
    void _wallsNear(const glm::vec3& lo, const glm::vec3& hi, std::vector<WallGroup>* out);
    static std::shared_ptr<Footprint> _makeFootprint(const std::vector<common::GroundPoint>& outline,
                                                     const glm::vec3& centre);
    void _loadScenery(const std::string& path);
    // The pieces of scenery near the segment from a to b on the ground.
    void _piecesNear(const glm::vec3& a, const glm::vec3& b, std::vector<const Piece*>* out);
    // The footprints (and their ids) the way from a to b may go through.
    void _footprintsNear(const glm::vec3& a, const glm::vec3& b,
                         std::vector<std::pair<uint64_t, const Footprint*>>* out);

    const Outside* _outside(const std::string& model);

    std::string mFolder;
    std::map<std::string, std::string> mLayouts;                 // template -> .pob
    std::map<std::string, std::shared_ptr<Outside>> mOutsides;   // .pob -> walls (null: none)
    std::map<std::string, std::shared_ptr<common::PortalLayout>> mLayoutFiles;  // .pob -> layout (null: none)
    std::map<std::string, std::shared_ptr<common::FloorMap>> mFloors;          // .flr -> floor map (null: none)
    std::map<uint64_t, std::shared_ptr<Footprint>> mFootprints; // building -> footprint (null: none)
    std::map<uint64_t, std::shared_ptr<Placed>> mPlaced;         // building -> walls in the world (null: none)
    std::vector<Piece> mPieces;
    std::unordered_map<int64_t, std::vector<uint32_t>> mGrid;    // 16 m cell -> pieces in it
    std::vector<uint32_t> mSeen;                                 // per piece, the query that saw it last
    uint32_t mQuery = 0;
};

#define gBuildingCollision BuildingCollision::Instance()

#endif
