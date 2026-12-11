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

#ifndef SRC_COMMON_GRID_PATH_H_
#define SRC_COMMON_GRID_PATH_H_

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <queue>
#include <vector>

namespace common {

// Finding the way round walls on the open ground (pathfinding): a small grid
// over the ground between a walker and where it is going, its cells blocked
// where a wall stands (drawn in from the walls' own triangles, not an
// outline, so recesses, courtyards and rows of walls are as they are), and a
// shortest way over it (A*, eight neighbours).
class GridPath
{
public:
    // A grid of `width` x `height` cells of `cell` metres, its first cell's
    // corner at (x0, z0).
    GridPath(float x0, float z0, float cell, int width, int height)
        : mX0(x0), mZ0(z0), mCell(cell), mWidth(width), mHeight(height),
          mBlocked(size_t(width) * size_t(height), 0)
    {
    }

    int width() const { return mWidth; }
    int height() const { return mHeight; }
    float cell() const { return mCell; }

    bool inside(int cx, int cz) const { return cx >= 0 && cz >= 0 && cx < mWidth && cz < mHeight; }
    bool blocked(int cx, int cz) const { return !inside(cx, cz) || mBlocked[index(cx, cz)] != 0; }
    void block(int cx, int cz)
    {
        if (inside(cx, cz))
        {
            mBlocked[index(cx, cz)] = 1;
        }
    }

    // The cell a point is in, and a cell's centre.
    int cellX(float x) const { return int(std::floor((x - mX0) / mCell)); }
    int cellZ(float z) const { return int(std::floor((z - mZ0) / mCell)); }
    float centreX(int cx) const { return mX0 + (float(cx) + 0.5f) * mCell; }
    float centreZ(int cz) const { return mZ0 + (float(cz) + 0.5f) * mCell; }

    // A wall's line on the ground blocks the cells it crosses.
    void blockLine(float ax, float az, float bx, float bz)
    {
        float length = std::sqrt((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        int steps = std::max(1, int(std::ceil(length / (mCell * 0.25f))));
        for (int i = 0; i <= steps; ++i)
        {
            float t = float(i) / float(steps);
            block(cellX(ax + (bx - ax) * t), cellZ(az + (bz - az) * t));
        }
    }

    // Widens what is blocked by `cells` cells all round (a walker's
    // clearance from the walls).
    void grow(int cells)
    {
        for (int round = 0; round < cells; ++round)
        {
            std::vector<uint8_t> next = mBlocked;
            for (int cz = 0; cz < mHeight; ++cz)
            {
                for (int cx = 0; cx < mWidth; ++cx)
                {
                    if (!mBlocked[index(cx, cz)])
                    {
                        continue;
                    }
                    for (int dz = -1; dz <= 1; ++dz)
                    {
                        for (int dx = -1; dx <= 1; ++dx)
                        {
                            if (inside(cx + dx, cz + dz))
                            {
                                next[index(cx + dx, cz + dz)] = 1;
                            }
                        }
                    }
                }
            }
            mBlocked.swap(next);
        }
    }

    // The free cell nearest the point (x, z), within `reach` cells of the
    // cell it is in, by distance to the point itself (so one against a wall
    // is reached on its own side); false if none.
    bool nearestFree(float x, float z, int* cx, int* cz, int reach) const
    {
        int ox = cellX(x);
        int oz = cellZ(z);
        if (!blocked(ox, oz))
        {
            *cx = ox;
            *cz = oz;
            return true;
        }
        float best = -1.0f;
        for (int dz = -reach; dz <= reach; ++dz)
        {
            for (int dx = -reach; dx <= reach; ++dx)
            {
                if (blocked(ox + dx, oz + dz))
                {
                    continue;
                }
                float ex = centreX(ox + dx) - x;
                float ez = centreZ(oz + dz) - z;
                float d = ex * ex + ez * ez;
                if (best < 0.0f || d < best)
                {
                    best = d;
                    *cx = ox + dx;
                    *cz = oz + dz;
                }
            }
        }
        return best >= 0.0f;
    }

    // Whether the straight way between two cells crosses only free cells.
    bool lineFree(int ax, int az, int bx, int bz) const
    {
        int steps = std::max(std::abs(bx - ax), std::abs(bz - az)) * 2;
        for (int i = 0; i <= steps; ++i)
        {
            float t = steps ? float(i) / float(steps) : 0.0f;
            int cx = int(std::lround(float(ax) + float(bx - ax) * t));
            int cz = int(std::lround(float(az) + float(bz - az) * t));
            if (blocked(cx, cz))
            {
                return false;
            }
        }
        return true;
    }

    // The shortest way between two free cells, as cells from the first to
    // the last; empty if there is none.
    std::vector<std::pair<int, int>> find(int ax, int az, int bx, int bz) const
    {
        std::vector<std::pair<int, int>> way;
        if (blocked(ax, az) || blocked(bx, bz))
        {
            return way;
        }
        size_t n = mBlocked.size();
        std::vector<float> cost(n, -1.0f);
        std::vector<int32_t> from(n, -1);
        typedef std::pair<float, int32_t> Entry;  // estimated total, cell
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
        auto estimate = [&](int cx, int cz) {
            float dx = float(std::abs(cx - bx));
            float dz = float(std::abs(cz - bz));
            return std::max(dx, dz) + 0.41421356f * std::min(dx, dz);
        };
        int32_t start = int32_t(index(ax, az));
        int32_t goal = int32_t(index(bx, bz));
        cost[start] = 0.0f;
        open.push(Entry(estimate(ax, az), start));
        while (!open.empty())
        {
            Entry top = open.top();
            open.pop();
            int32_t at = top.second;
            if (at == goal)
            {
                break;
            }
            int cx = at % mWidth;
            int cz = at / mWidth;
            if (top.first > cost[at] + estimate(cx, cz) + 1e-3f)
            {
                continue;  // a stale entry
            }
            for (int dz = -1; dz <= 1; ++dz)
            {
                for (int dx = -1; dx <= 1; ++dx)
                {
                    if ((dx == 0 && dz == 0) || blocked(cx + dx, cz + dz))
                    {
                        continue;
                    }
                    // No cutting a blocked corner diagonally.
                    if (dx != 0 && dz != 0 && (blocked(cx + dx, cz) || blocked(cx, cz + dz)))
                    {
                        continue;
                    }
                    int32_t next = int32_t(index(cx + dx, cz + dz));
                    float through = cost[at] + ((dx != 0 && dz != 0) ? 1.41421356f : 1.0f);
                    if (cost[next] < 0.0f || through < cost[next])
                    {
                        cost[next] = through;
                        from[next] = at;
                        open.push(Entry(through + estimate(cx + dx, cz + dz), next));
                    }
                }
            }
        }
        if (cost[goal] < 0.0f)
        {
            return way;
        }
        for (int32_t at = goal; at != -1; at = from[at])
        {
            way.push_back(std::make_pair(at % mWidth, at / mWidth));
        }
        std::reverse(way.begin(), way.end());
        return way;
    }

    // Along a way found, the furthest cell reachable in a straight line from
    // its first: where to walk to next.
    std::pair<int, int> furthestInSight(const std::vector<std::pair<int, int>>& way) const
    {
        if (way.empty())
        {
            return std::make_pair(0, 0);
        }
        size_t best = 0;
        for (size_t i = 1; i < way.size(); ++i)
        {
            if (lineFree(way[0].first, way[0].second, way[i].first, way[i].second))
            {
                best = i;
            }
        }
        return way[best];
    }

private:
    size_t index(int cx, int cz) const { return size_t(cz) * size_t(mWidth) + size_t(cx); }

    float mX0;
    float mZ0;
    float mCell;
    int mWidth;
    int mHeight;
    std::vector<uint8_t> mBlocked;
};

}  // namespace common

#endif  // SRC_COMMON_GRID_PATH_H_
