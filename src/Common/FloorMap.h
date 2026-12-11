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

#ifndef SRC_COMMON_FLOOR_MAP_H_
#define SRC_COMMON_FLOOR_MAP_H_

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "Common/GridPath.h"
#include "Common/PortalLayout.h"

namespace common {

// A room's floor as a grid to walk over (pathfinding, indoors): a cell is
// open where a floor triangle lies under its middle, and has that floor's
// height; everything else (walls, the bar, the booths: the floor is cut
// round what can't be walked through) is closed. Built once a floor, in the
// building's coordinates.
class FloorMap
{
public:
    explicit FloorMap(const Floor& floor, float cell = 0.5f)
        : mGrid(0, 0, cell, 1, 1)
    {
        if (floor.triangles.empty())
        {
            return;
        }
        float x0 = 1e9f, z0 = 1e9f, x1 = -1e9f, z1 = -1e9f;
        for (const LayoutTriangle& t : floor.triangles)
        {
            for (const LayoutPoint* p : {&t.a, &t.b, &t.c})
            {
                x0 = std::min(x0, p->x);
                z0 = std::min(z0, p->z);
                x1 = std::max(x1, p->x);
                z1 = std::max(z1, p->z);
            }
        }
        int width = std::max(1, int(std::ceil((x1 - x0) / cell)) + 1);
        int height = std::max(1, int(std::ceil((z1 - z0) / cell)) + 1);
        mGrid = GridPath(x0, z0, cell, width, height);
        mHeight.assign(size_t(width) * size_t(height), 0.0f);
        std::vector<uint8_t> open(size_t(width) * size_t(height), 0);
        for (const LayoutTriangle& t : floor.triangles)
        {
            // The cells whose middles the triangle covers (on the ground),
            // with the floor's height there.
            float tx0 = std::min(t.a.x, std::min(t.b.x, t.c.x));
            float tx1 = std::max(t.a.x, std::max(t.b.x, t.c.x));
            float tz0 = std::min(t.a.z, std::min(t.b.z, t.c.z));
            float tz1 = std::max(t.a.z, std::max(t.b.z, t.c.z));
            float d = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z);
            if (std::fabs(d) < 1e-9f)
            {
                continue;
            }
            for (int cz = std::max(0, mGrid.cellZ(tz0)); cz <= std::min(height - 1, mGrid.cellZ(tz1)); ++cz)
            {
                for (int cx = std::max(0, mGrid.cellX(tx0)); cx <= std::min(width - 1, mGrid.cellX(tx1)); ++cx)
                {
                    float px = mGrid.centreX(cx);
                    float pz = mGrid.centreZ(cz);
                    float l1 = ((t.b.z - t.c.z) * (px - t.c.x) + (t.c.x - t.b.x) * (pz - t.c.z)) / d;
                    float l2 = ((t.c.z - t.a.z) * (px - t.c.x) + (t.a.x - t.c.x) * (pz - t.c.z)) / d;
                    float l3 = 1.0f - l1 - l2;
                    const float e = -1e-4f;
                    if (l1 < e || l2 < e || l3 < e)
                    {
                        continue;
                    }
                    size_t i = size_t(cz) * size_t(width) + size_t(cx);
                    open[i] = 1;
                    mHeight[i] = l1 * t.a.y + l2 * t.b.y + l3 * t.c.y;
                }
            }
        }
        for (int cz = 0; cz < height; ++cz)
        {
            for (int cx = 0; cx < width; ++cx)
            {
                if (!open[size_t(cz) * size_t(width) + size_t(cx)])
                {
                    mGrid.block(cx, cz);
                }
            }
        }
        mValid = true;
    }

    bool valid() const { return mValid; }
    const GridPath& grid() const { return mGrid; }

    // The floor's height at a cell (0 off the floor).
    float heightAt(int cx, int cz) const
    {
        if (!mGrid.inside(cx, cz))
        {
            return 0.0f;
        }
        return mHeight[size_t(cz) * size_t(mGrid.width()) + size_t(cx)];
    }

    // The next point to walk to from `from` toward `to` over the floor, in
    // `next` (at the floor's height): `to` itself when in sight over it,
    // else the furthest point in sight along the shortest way. False if
    // there is no way over the floor between them.
    bool nextStep(const LayoutPoint& from, const LayoutPoint& to, LayoutPoint* next) const
    {
        if (!mValid)
        {
            return false;
        }
        int sx = 0, sz = 0, gx = 0, gz = 0;
        if (!mGrid.nearestFree(from.x, from.z, &sx, &sz, 6) || !mGrid.nearestFree(to.x, to.z, &gx, &gz, 8))
        {
            return false;
        }
        if (mGrid.lineFree(sx, sz, gx, gz))
        {
            *next = LayoutPoint{to.x, heightAt(gx, gz), to.z};
            return true;
        }
        std::vector<std::pair<int, int>> way = mGrid.find(sx, sz, gx, gz);
        if (way.size() < 2)
        {
            return false;
        }
        std::pair<int, int> target = mGrid.furthestInSight(way);
        if (target == way[0])
        {
            target = way[1];
        }
        *next = LayoutPoint{mGrid.centreX(target.first), heightAt(target.first, target.second),
                            mGrid.centreZ(target.second)};
        return true;
    }

private:
    GridPath mGrid;
    std::vector<float> mHeight;
    bool mValid = false;
};

}  // namespace common

#endif  // SRC_COMMON_FLOOR_MAP_H_
