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

#include "Common/FloorMap.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

#include <gtest/gtest.h>

using common::Floor;
using common::FloorMap;
using common::LayoutPoint;
using common::LayoutTriangle;

namespace {
void Square(Floor* floor, float x0, float z0, float x1, float z1, float y = 0.0f)
{
    floor->triangles.push_back(LayoutTriangle{{x0, y, z0}, {x1, y, z0}, {x1, y, z1}});
    floor->triangles.push_back(LayoutTriangle{{x0, y, z0}, {x1, y, z1}, {x0, y, z1}});
}
// An L of floor: a 10 x 3 arm along x and a 3 x 10 arm along z, meeting at
// the origin's corner.
Floor L()
{
    Floor floor;
    Square(&floor, 0, 0, 10, 3);
    Square(&floor, 0, 3, 3, 10);
    return floor;
}
}  // namespace

TEST(FloorMapTest, InSightItGoesStraightThere) {
    FloorMap map(L());
    LayoutPoint next {0, 0, 0};
    ASSERT_TRUE(map.nextStep({1, 0, 1.5f}, {9, 0, 1.5f}, &next));
    EXPECT_FLOAT_EQ(9.0f, next.x);
    EXPECT_FLOAT_EQ(1.5f, next.z);
}

TEST(FloorMapTest, RoundTheCornerOfAnL) {
    FloorMap map(L());
    LayoutPoint next {0, 0, 0};
    // From the end of one arm to the end of the other: first to the corner,
    // not across the missing square.
    ASSERT_TRUE(map.nextStep({9, 0, 1.5f}, {1.5f, 0, 9}, &next));
    EXPECT_LT(next.x, 3.5f);
    EXPECT_LT(next.z, 3.5f);
    EXPECT_GT(next.x, 0.0f);
}

TEST(FloorMapTest, TheFloorsHeight) {
    Floor floor;
    Square(&floor, 0, 0, 4, 4, 2.5f);
    FloorMap map(floor);
    LayoutPoint next {0, 0, 0};
    ASSERT_TRUE(map.nextStep({1, 0, 1}, {3, 0, 3}, &next));
    EXPECT_NEAR(2.5f, next.y, 1e-4f);
}

TEST(FloorMapTest, NoWayBetweenTwoFloors) {
    Floor floor;
    Square(&floor, 0, 0, 3, 3);
    Square(&floor, 8, 0, 11, 3);
    FloorMap map(floor);
    LayoutPoint next {0, 0, 0};
    EXPECT_FALSE(map.nextStep({1, 0, 1}, {9, 0, 1}, &next));
}

// A real floor, when one is given (MMOSERVER_TEST_FLR=<path to a .flr>).
TEST(FloorMapTest, AClientFloor) {
    const char* path = std::getenv("MMOSERVER_TEST_FLR");
    if (!path)
    {
        GTEST_SKIP() << "MMOSERVER_TEST_FLR not set";
    }
    std::ifstream in(path, std::ios::binary);
    std::stringstream bytes;
    bytes << in.rdbuf();
    Floor floor;
    ASSERT_TRUE(common::ReadFloor(bytes.str(), &floor));
    FloorMap map(floor);
    ASSERT_TRUE(map.valid());
    int open = 0;
    for (int z = 0; z < map.grid().height(); ++z)
    {
        for (int x = 0; x < map.grid().width(); ++x)
        {
            open += !map.grid().blocked(x, z);
        }
    }
    std::cout << path << ": " << floor.triangles.size() << " triangles, " << map.grid().width() << " x "
              << map.grid().height() << " cells, " << open << " open" << std::endl;
}
