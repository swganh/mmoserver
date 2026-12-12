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

#include "Common/GridPath.h"

#include <gtest/gtest.h>

using common::GridPath;

namespace {
// A 40 x 40 m grid of half-metre cells, its corner at (-20, -20).
GridPath Open() { return GridPath(-20.0f, -20.0f, 0.5f, 80, 80); }

// Whether a way only steps between neighbouring free cells.
bool Connected(const GridPath& grid, const std::vector<std::pair<int, int>>& way)
{
    for (size_t i = 0; i < way.size(); ++i)
    {
        if (grid.blocked(way[i].first, way[i].second))
        {
            return false;
        }
        if (i && (std::abs(way[i].first - way[i - 1].first) > 1 || std::abs(way[i].second - way[i - 1].second) > 1))
        {
            return false;
        }
    }
    return true;
}
}  // namespace

TEST(GridPathTest, OpenGroundIsAStraightWay) {
    GridPath grid = Open();
    auto way = grid.find(grid.cellX(-10), grid.cellZ(0), grid.cellX(10), grid.cellZ(0));
    ASSERT_FALSE(way.empty());
    EXPECT_TRUE(Connected(grid, way));
    auto next = grid.furthestInSight(way);
    EXPECT_EQ(grid.cellX(10), next.first);  // in sight all the way
}

TEST(GridPathTest, AWallIsGoneRoundByItsEnd) {
    GridPath grid = Open();
    grid.blockLine(0, -8, 0, 8);  // a 16 m wall across the way
    grid.grow(1);
    auto way = grid.find(grid.cellX(-10), grid.cellZ(0), grid.cellX(10), grid.cellZ(0));
    ASSERT_FALSE(way.empty());
    EXPECT_TRUE(Connected(grid, way));
    // It passes the wall's line beyond one of its ends.
    bool rounded = false;
    for (auto c : way)
    {
        if (c.first == grid.cellX(0) && std::abs(grid.centreZ(c.second)) > 8.0f)
        {
            rounded = true;
        }
    }
    EXPECT_TRUE(rounded);
    // And it walks first to a point in sight, short of the wall's end.
    auto next = grid.furthestInSight(way);
    EXPECT_TRUE(grid.lineFree(way[0].first, way[0].second, next.first, next.second));
    EXPECT_NE(grid.cellX(10), next.first);
}

TEST(GridPathTest, ARecessIsLeftTheWayItCame) {
    // A U of walls open to the west, the walker inside it, the target to the
    // east: it goes out by the open side, not through the back wall.
    GridPath grid = Open();
    grid.blockLine(-4, -4, 4, -4);
    grid.blockLine(4, -4, 4, 4);
    grid.blockLine(4, 4, -4, 4);
    grid.grow(1);
    auto way = grid.find(grid.cellX(0), grid.cellZ(0), grid.cellX(12), grid.cellZ(0));
    ASSERT_FALSE(way.empty());
    EXPECT_TRUE(Connected(grid, way));
    float westmost = 0;
    for (auto c : way)
    {
        westmost = std::min(westmost, grid.centreX(c.first));
    }
    EXPECT_LT(westmost, -4.0f);
}

TEST(GridPathTest, NoWayThroughAClosedRing) {
    GridPath grid = Open();
    grid.blockLine(-4, -4, 4, -4);
    grid.blockLine(4, -4, 4, 4);
    grid.blockLine(4, 4, -4, 4);
    grid.blockLine(-4, 4, -4, -4);
    grid.grow(1);
    EXPECT_TRUE(grid.find(grid.cellX(0), grid.cellZ(0), grid.cellX(12), grid.cellZ(0)).empty());
}

TEST(GridPathTest, ATargetAgainstAWallIsReachedBesideIt) {
    GridPath grid = Open();
    grid.blockLine(0, -8, 0, 8);
    grid.grow(1);
    ASSERT_TRUE(grid.blocked(grid.cellX(0.3f), grid.cellZ(0)));  // in the wall's clearance
    int cx = 0, cz = 0;
    ASSERT_TRUE(grid.nearestFree(0.3f, 0.0f, &cx, &cz, 4));
    EXPECT_FALSE(grid.blocked(cx, cz));
    EXPECT_GT(grid.centreX(cx), 0.5f);  // on the same side
}

TEST(GridPathTest, NoCornerIsCutDiagonally) {
    GridPath grid(0, 0, 1.0f, 3, 3);
    grid.block(1, 0);
    grid.block(0, 1);
    EXPECT_TRUE(grid.find(0, 0, 1, 1).empty());  // only through the blocked corner
}
