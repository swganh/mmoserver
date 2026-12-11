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

#include "ZoneServer/BuildingCollision.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

#include <glm/gtx/transform2.hpp>

#include "Utils/logger.h"

#include "ZoneServer/BuildingObject.h"
#include "ZoneServer/Object.h"
#include "ZoneServer/WorldManager.h"

BuildingCollision* BuildingCollision::Instance()
{
    static BuildingCollision instance;
    return &instance;
}

void BuildingCollision::init(const std::string& folder, const std::string& planet)
{
    mFolder = folder;
    mLayouts.clear();
    mOutsides.clear();
    mFootprints.clear();
    _loadScenery(folder + "scenery_" + planet + ".txt");
    std::ifstream in(folder + "building_layouts.txt");
    if (!in.good())
    {
        LOG(WARNING) << "Buildings: no " << folder << "building_layouts.txt (tools/client/building_layouts.py): "
                     << "buildings don't block line of sight";
        return;
    }
    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty() || line[0] == '#')
        {
            continue;
        }
        size_t tab = line.find('\t');
        if (tab == std::string::npos)
        {
            continue;
        }
        std::string layout = line.substr(tab + 1);
        if (!layout.empty() && layout.back() == '\r')
        {
            layout.pop_back();
        }
        mLayouts[line.substr(0, tab)] = layout;
    }
    LOG(WARNING) << "Buildings: " << mLayouts.size() << " building templates with a layout, from "
                 << folder << "building_layouts.txt";
}

const BuildingCollision::Outside* BuildingCollision::_outside(const std::string& model)
{
    auto layout = mLayouts.find(model);
    if (layout == mLayouts.end())
    {
        return nullptr;
    }
    auto cached = mOutsides.find(layout->second);
    if (cached != mOutsides.end())
    {
        return cached->second.get();
    }
    std::shared_ptr<Outside> outside;
    std::ifstream in(mFolder + layout->second, std::ios::binary);
    std::stringstream bytes;
    bytes << in.rdbuf();
    common::PortalLayout pob;
    if (!in.good() && bytes.str().empty())
    {
        LOG(WARNING) << "Buildings: " << mFolder << layout->second << " (for " << model << ") is missing";
    }
    else if (!common::ReadPortalLayout(bytes.str(), &pob))
    {
        LOG(WARNING) << "Buildings: " << mFolder << layout->second << " is not a portal layout";
    }
    else if (!pob.cells.empty() && !pob.cells[0].collision.empty())
    {
        outside = std::make_shared<Outside>();
        outside->walls = pob.cells[0].collision;
        outside->lo = glm::vec3(1e9f);
        outside->hi = glm::vec3(-1e9f);
        float radius = 0.0f;
        for (const common::LayoutTriangle& t : outside->walls)
        {
            for (const common::LayoutPoint* p : {&t.a, &t.b, &t.c})
            {
                outside->lo = glm::min(outside->lo, glm::vec3(p->x, p->y, p->z));
                outside->hi = glm::max(outside->hi, glm::vec3(p->x, p->y, p->z));
                radius = std::max(radius, std::sqrt(p->x * p->x + p->z * p->z));
            }
        }
        outside->radius = radius;
        // The footprint: the walls near the ground (a roof or an overhang
        // reaches out further than the walls stand), or all of them for a
        // building with nothing low.
        std::vector<common::GroundPoint> low;
        std::vector<common::GroundPoint> all;
        for (const common::LayoutTriangle& t : outside->walls)
        {
            for (const common::LayoutPoint* p : {&t.a, &t.b, &t.c})
            {
                all.push_back(common::GroundPoint{p->x, p->z});
                if (p->y < outside->lo.y + 3.0f)
                {
                    low.push_back(common::GroundPoint{p->x, p->z});
                }
            }
        }
        outside->outline = common::ConvexHull(low.size() >= 3 ? low : all);
        LOG(WARNING) << "Buildings: the outer walls of " << model << " (" << layout->second << "), "
                     << outside->walls.size() << " triangles";
    }
    else
    {
        LOG(WARNING) << "Buildings: " << layout->second << " (for " << model << ") has no outer walls";
    }
    mOutsides[layout->second] = outside;
    return outside.get();
}

glm::vec3 BuildingCollision::toBuilding(const Object* building, const glm::vec3& world)
{
    return Object::toBuildingCoordinates(building, world);
}

glm::vec3 BuildingCollision::fromBuilding(const Object* building, const glm::vec3& local)
{
    return building->mPosition + glm::normalize(building->mDirection) * local;
}

const BuildingCollision::Footprint* BuildingCollision::_footprint(const Object* building)
{
    auto cached = mFootprints.find(building->getId());
    if (cached != mFootprints.end())
    {
        return cached->second.get();
    }
    std::shared_ptr<Footprint> footprint;
    const BuildingObject* asBuilding = dynamic_cast<const BuildingObject*>(building);
    const Outside* outside = asBuilding ? _outside(const_cast<BuildingObject*>(asBuilding)->getModelString().getAnsi()) : nullptr;
    if (outside && outside->outline.size() >= 3)
    {
        std::vector<common::GroundPoint> world;
        for (const common::GroundPoint& p : outside->outline)
        {
            glm::vec3 w = fromBuilding(building, glm::vec3(p.x, 0.0f, p.z));
            world.push_back(common::GroundPoint{w.x, w.z});
        }
        footprint = _makeFootprint(world, building->mPosition);
    }
    mFootprints[building->getId()] = footprint;
    return footprint.get();
}

std::shared_ptr<BuildingCollision::Footprint> BuildingCollision::_makeFootprint(
    const std::vector<common::GroundPoint>& outline, const glm::vec3& centre)
{
    // A walker's clearance from the walls, and the corners a little further
    // out than that, so a walker at a corner is clear of the walls it goes
    // round.
    const float kClearance = 0.6f;
    const float kCornerMargin = 0.6f;
    std::vector<common::GroundPoint> hull = common::ConvexHull(outline);
    if (hull.size() < 3)
    {
        return nullptr;
    }
    auto footprint = std::make_shared<Footprint>();
    footprint->block = common::Inflate(hull, kClearance);
    footprint->corners = common::Inflate(hull, kClearance + kCornerMargin);
    footprint->centre = centre;
    float radius = 0.0f;
    for (const common::GroundPoint& p : footprint->corners)
    {
        radius = std::max(radius, std::sqrt((p.x - centre.x) * (p.x - centre.x) + (p.z - centre.z) * (p.z - centre.z)));
    }
    footprint->radius = radius;
    return footprint;
}

namespace {

const float kGridCell = 16.0f;

int64_t GridKey(int32_t gx, int32_t gz)
{
    return (int64_t(gx) << 32) ^ int64_t(uint32_t(gz));
}

// Whether the segment from a to b passes through the box (the slab test).
bool SegmentHitsBox(const glm::vec3& a, const glm::vec3& b, const glm::vec3& lo, const glm::vec3& hi)
{
    float enter = 0.0f;
    float leave = 1.0f;
    for (int k = 0; k < 3; ++k)
    {
        float d = b[k] - a[k];
        if (std::fabs(d) < 1e-9f)
        {
            if (a[k] < lo[k] || a[k] > hi[k])
            {
                return false;
            }
            continue;
        }
        float t1 = (lo[k] - a[k]) / d;
        float t2 = (hi[k] - a[k]) / d;
        enter = std::max(enter, std::min(t1, t2));
        leave = std::min(leave, std::max(t1, t2));
        if (enter > leave)
        {
            return false;
        }
    }
    return true;
}

}  // namespace

void BuildingCollision::_loadScenery(const std::string& path)
{
    mPieces.clear();
    mGrid.clear();
    std::ifstream in(path);
    if (!in.good())
    {
        LOG(WARNING) << "Scenery: no " << path << " (tools/client/scenery.py): the client's walls and the like "
                     << "don't block sight or the way";
        return;
    }
    std::vector<std::vector<common::LayoutTriangle>> shapes;
    std::string line;
    while (std::getline(in, line))
    {
        std::istringstream row(line);
        std::string kind;
        row >> kind;
        if (kind == "shape")
        {
            size_t index = 0, count = 0;
            row >> index >> count;
            std::vector<common::LayoutTriangle> tris;
            for (size_t k = 0; k < count && std::getline(in, line); ++k)
            {
                std::istringstream t(line);
                common::LayoutTriangle tri;
                t >> tri.a.x >> tri.a.y >> tri.a.z >> tri.b.x >> tri.b.y >> tri.b.z >> tri.c.x >> tri.c.y >> tri.c.z;
                tris.push_back(tri);
            }
            if (shapes.size() <= index)
            {
                shapes.resize(index + 1);
            }
            shapes[index] = tris;
        }
        else if (kind == "object")
        {
            Piece piece;
            size_t shape = 0;
            glm::vec3 position;
            glm::quat rotation;
            row >> piece.id >> shape >> position.x >> position.y >> position.z
                >> rotation.x >> rotation.y >> rotation.z >> rotation.w >> piece.model;
            if (!row || shape >= shapes.size() || shapes[shape].empty())
            {
                continue;
            }
            rotation = glm::normalize(rotation);
            piece.lo = glm::vec3(1e9f);
            piece.hi = glm::vec3(-1e9f);
            for (const common::LayoutTriangle& t : shapes[shape])
            {
                common::LayoutTriangle w;
                common::LayoutPoint* out[3] = {&w.a, &w.b, &w.c};
                const common::LayoutPoint* in3[3] = {&t.a, &t.b, &t.c};
                for (int k = 0; k < 3; ++k)
                {
                    glm::vec3 p = position + rotation * glm::vec3(in3[k]->x, in3[k]->y, in3[k]->z);
                    *out[k] = common::LayoutPoint{p.x, p.y, p.z};
                    piece.lo = glm::min(piece.lo, p);
                    piece.hi = glm::max(piece.hi, p);
                }
                piece.walls.push_back(w);
            }
            // Its footprint, from its walls near the ground; none for a
            // piece too low to be worth walking round (a crate a creature
            // would step past).
            if (piece.hi.y - piece.lo.y >= 1.0f)
            {
                std::vector<common::GroundPoint> low;
                for (const common::LayoutTriangle& t : piece.walls)
                {
                    for (const common::LayoutPoint* p : {&t.a, &t.b, &t.c})
                    {
                        if (p->y < piece.lo.y + 3.0f)
                        {
                            low.push_back(common::GroundPoint{p->x, p->z});
                        }
                    }
                }
                piece.footprint = _makeFootprint(low, position);
            }
            uint32_t index = uint32_t(mPieces.size());
            mPieces.push_back(piece);
            for (int32_t gx = int32_t(std::floor(piece.lo.x / kGridCell)); gx <= int32_t(std::floor(piece.hi.x / kGridCell)); ++gx)
            {
                for (int32_t gz = int32_t(std::floor(piece.lo.z / kGridCell)); gz <= int32_t(std::floor(piece.hi.z / kGridCell)); ++gz)
                {
                    mGrid[GridKey(gx, gz)].push_back(index);
                }
            }
        }
    }
    mSeen.assign(mPieces.size(), 0);
    LOG(WARNING) << "Scenery: " << mPieces.size() << " pieces with collision, from " << path;
}

void BuildingCollision::_piecesNear(const glm::vec3& a, const glm::vec3& b, std::vector<const Piece*>* out)
{
    out->clear();
    if (mPieces.empty())
    {
        return;
    }
    if (++mQuery == 0)
    {
        std::fill(mSeen.begin(), mSeen.end(), 0);
        mQuery = 1;
    }
    // The cells round the segment's box, one cell wider for a footprint's
    // clearance.
    int32_t x0 = int32_t(std::floor(std::min(a.x, b.x) / kGridCell)) - 1;
    int32_t x1 = int32_t(std::floor(std::max(a.x, b.x) / kGridCell)) + 1;
    int32_t z0 = int32_t(std::floor(std::min(a.z, b.z) / kGridCell)) - 1;
    int32_t z1 = int32_t(std::floor(std::max(a.z, b.z) / kGridCell)) + 1;
    if ((int64_t(x1) - x0) * (int64_t(z1) - z0) > 4096)
    {
        return;  // a very long segment: not a sight line or a step
    }
    for (int32_t gx = x0; gx <= x1; ++gx)
    {
        for (int32_t gz = z0; gz <= z1; ++gz)
        {
            auto cell = mGrid.find(GridKey(gx, gz));
            if (cell == mGrid.end())
            {
                continue;
            }
            for (uint32_t index : cell->second)
            {
                if (mSeen[index] != mQuery)
                {
                    mSeen[index] = mQuery;
                    out->push_back(&mPieces[index]);
                }
            }
        }
    }
}

std::string BuildingCollision::describe(uint64_t id)
{
    for (const Piece& piece : mPieces)
    {
        if (piece.id == id)
        {
            return "scenery " + piece.model;
        }
    }
    Object* building = gWorldManager->getObjectById(id);
    return building ? std::string(building->getModelString().getAnsi()) : std::string("?");
}

namespace {

// The shortest distance on the ground from c to the segment from a to b.
float DistanceToSegment(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
{
    glm::vec2 ab(b.x - a.x, b.z - a.z);
    glm::vec2 ac(c.x - a.x, c.z - a.z);
    float lengthSquared = glm::dot(ab, ab);
    float t = lengthSquared > 0.0f ? glm::clamp(glm::dot(ac, ab) / lengthSquared, 0.0f, 1.0f) : 0.0f;
    return glm::length(ac - ab * t);
}

}  // namespace

bool BuildingCollision::blocksSight(const glm::vec3& from, const glm::vec3& to, uint64_t* blocker)
{
    ObjectIDList* structures = gWorldManager->getStructureList();
    for (uint64 id : *structures)
    {
        BuildingObject* building = dynamic_cast<BuildingObject*>(gWorldManager->getObjectById(id));
        if (!building)
        {
            continue;
        }
        const Outside* outside = _outside(building->getModelString().getAnsi());
        if (!outside || DistanceToSegment(from, to, building->mPosition) > outside->radius)
        {
            continue;
        }
        glm::vec3 a = toBuilding(building, from);
        glm::vec3 b = toBuilding(building, to);
        // Both ends past the same side of its walls' box: it can't be between.
        if ((a.x < outside->lo.x && b.x < outside->lo.x) || (a.x > outside->hi.x && b.x > outside->hi.x)
                || (a.y < outside->lo.y && b.y < outside->lo.y) || (a.y > outside->hi.y && b.y > outside->hi.y)
                || (a.z < outside->lo.z && b.z < outside->lo.z) || (a.z > outside->hi.z && b.z > outside->hi.z))
        {
            continue;
        }
        common::LayoutPoint p {a.x, a.y, a.z};
        common::LayoutPoint q {b.x, b.y, b.z};
        for (const common::LayoutTriangle& t : outside->walls)
        {
            if (common::SegmentHitsTriangle(p, q, t))
            {
                if (blocker)
                {
                    *blocker = id;
                }
                return true;
            }
        }
    }
    // The scenery's walls.
    std::vector<const Piece*> pieces;
    _piecesNear(from, to, &pieces);
    common::LayoutPoint p {from.x, from.y, from.z};
    common::LayoutPoint q {to.x, to.y, to.z};
    for (const Piece* piece : pieces)
    {
        if (!SegmentHitsBox(from, to, piece->lo, piece->hi))
        {
            continue;
        }
        for (const common::LayoutTriangle& t : piece->walls)
        {
            if (common::SegmentHitsTriangle(p, q, t))
            {
                if (blocker)
                {
                    *blocker = piece->id;
                }
                return true;
            }
        }
    }
    return false;
}

void BuildingCollision::_footprintsNear(const glm::vec3& a, const glm::vec3& b,
                                        std::vector<std::pair<uint64_t, const Footprint*>>* out)
{
    out->clear();
    if (!mLayouts.empty())
    {
        for (uint64 id : *gWorldManager->getStructureList())
        {
            Object* building = gWorldManager->getObjectById(id);
            if (!building || !dynamic_cast<BuildingObject*>(building))
            {
                continue;
            }
            const Footprint* footprint = _footprint(building);
            if (footprint && DistanceToSegment(a, b, footprint->centre) <= footprint->radius)
            {
                out->push_back(std::make_pair(uint64_t(id), footprint));
            }
        }
    }
    std::vector<const Piece*> pieces;
    _piecesNear(a, b, &pieces);
    for (const Piece* piece : pieces)
    {
        if (piece->footprint && DistanceToSegment(a, b, piece->footprint->centre) <= piece->footprint->radius)
        {
            out->push_back(std::make_pair(piece->id, piece->footprint.get()));
        }
    }
}

uint64_t BuildingCollision::footprintBetween(const glm::vec3& from, const glm::vec3& to)
{
    std::vector<std::pair<uint64_t, const Footprint*>> near;
    _footprintsNear(from, to, &near);
    common::GroundPoint a {from.x, from.z};
    common::GroundPoint b {to.x, to.z};
    for (const auto& f : near)
    {
        if (common::SegmentEnters(a, b, f.second->block) >= 0.0f)
        {
            return f.first;
        }
    }
    return 0;
}

bool BuildingCollision::wayRound(const glm::vec3& from, const glm::vec3& to, glm::vec3* next)
{
    std::vector<std::pair<uint64_t, const Footprint*>> near;
    _footprintsNear(from, to, &near);
    common::GroundPoint a {from.x, from.z};
    common::GroundPoint b {to.x, to.z};
    const Footprint* nearest = nullptr;
    float nearestEnter = 2.0f;
    for (const auto& f : near)
    {
        const Footprint* footprint = f.second;
        if (common::Inside(a, footprint->block) || common::Inside(b, footprint->block))
        {
            continue;  // in it already: no way round
        }
        float enter = common::SegmentEnters(a, b, footprint->block);
        if (enter >= 0.0f && enter < nearestEnter)
        {
            nearest = footprint;
            nearestEnter = enter;
        }
    }
    if (!nearest)
    {
        return false;
    }
    std::vector<common::GroundPoint> way = common::WayAround(a, b, nearest->block, nearest->corners);
    if (way.size() < 2)
    {
        return false;
    }
    *next = glm::vec3(way[0].x, from.y, way[0].z);
    return true;
}
