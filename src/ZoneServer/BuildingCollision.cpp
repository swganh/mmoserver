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

void BuildingCollision::init(const std::string& folder)
{
    mFolder = folder;
    mLayouts.clear();
    mOutsides.clear();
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
        // A walker's clearance from the walls, and the corners a little
        // further out than that, so a walker at a corner is clear of the
        // walls it goes round.
        const float kClearance = 0.6f;
        const float kCornerMargin = 0.6f;
        std::vector<common::GroundPoint> world;
        for (const common::GroundPoint& p : outside->outline)
        {
            glm::vec3 w = fromBuilding(building, glm::vec3(p.x, 0.0f, p.z));
            world.push_back(common::GroundPoint{w.x, w.z});
        }
        world = common::ConvexHull(world);
        if (world.size() >= 3)
        {
            footprint = std::make_shared<Footprint>();
            footprint->block = common::Inflate(world, kClearance);
            footprint->corners = common::Inflate(world, kClearance + kCornerMargin);
            footprint->centre = building->mPosition;
            float radius = 0.0f;
            for (const common::GroundPoint& p : footprint->corners)
            {
                radius = std::max(radius, std::sqrt((p.x - building->mPosition.x) * (p.x - building->mPosition.x)
                                                    + (p.z - building->mPosition.z) * (p.z - building->mPosition.z)));
            }
            footprint->radius = radius;
        }
    }
    mFootprints[building->getId()] = footprint;
    return footprint.get();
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
    if (mLayouts.empty())
    {
        return false;
    }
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
    return false;
}

bool BuildingCollision::wayRound(const glm::vec3& from, const glm::vec3& to, glm::vec3* next)
{
    if (mLayouts.empty())
    {
        return false;
    }
    common::GroundPoint a {from.x, from.z};
    common::GroundPoint b {to.x, to.z};
    const Footprint* nearest = nullptr;
    float nearestEnter = 2.0f;
    for (uint64 id : *gWorldManager->getStructureList())
    {
        Object* building = gWorldManager->getObjectById(id);
        if (!building || !dynamic_cast<BuildingObject*>(building))
        {
            continue;
        }
        const Footprint* footprint = _footprint(building);
        if (!footprint || DistanceToSegment(from, to, footprint->centre) > footprint->radius)
        {
            continue;
        }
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

uint64_t BuildingCollision::footprintBetween(const glm::vec3& from, const glm::vec3& to)
{
    if (mLayouts.empty())
    {
        return 0;
    }
    common::GroundPoint a {from.x, from.z};
    common::GroundPoint b {to.x, to.z};
    for (uint64 id : *gWorldManager->getStructureList())
    {
        Object* building = gWorldManager->getObjectById(id);
        if (!building || !dynamic_cast<BuildingObject*>(building))
        {
            continue;
        }
        const Footprint* footprint = _footprint(building);
        if (footprint && DistanceToSegment(from, to, footprint->centre) <= footprint->radius
                && common::SegmentEnters(a, b, footprint->block) >= 0.0f)
        {
            return id;
        }
    }
    return 0;
}
