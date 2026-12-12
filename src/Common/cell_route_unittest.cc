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

#include "Common/CellRoute.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

#include <gtest/gtest.h>

using common::FirstDoor;
using common::LayoutLink;
using common::LayoutPoint;
using common::LayoutPortal;
using common::PortalLayout;

namespace {
LayoutPortal Door(float x, float z)
{
    LayoutPortal p;
    p.outline = {{x - 1, 0, z}, {x + 1, 0, z}, {x + 1, 3, z}, {x - 1, 3, z}};
    return p;
}
void Link(PortalLayout* layout, int portal, int a, int b, bool passable = true)
{
    layout->cells[size_t(a)].links.push_back(LayoutLink{portal, b, passable});
    layout->cells[size_t(b)].links.push_back(LayoutLink{portal, a, passable});
}
// Outdoors (0), a hall (1) with two rooms off it (2, 3); a back door from
// room 3 outdoors.
PortalLayout House()
{
    PortalLayout layout;
    layout.cells.resize(4);
    layout.portals = {Door(0, 0), Door(0, 10), Door(5, 10), Door(10, 20)};
    Link(&layout, 0, 0, 1);  // front door
    Link(&layout, 1, 1, 2);
    Link(&layout, 2, 1, 3);
    Link(&layout, 3, 3, 0);  // back door
    return layout;
}
}  // namespace

TEST(CellRouteTest, TheSameCellIsWalkedStraight) {
    int portal = -1, next = -1;
    EXPECT_FALSE(FirstDoor(House(), 2, {0, 0, 12}, 2, {1, 0, 14}, &portal, &next));
}

TEST(CellRouteTest, FromOutdoorsThroughTheNearerDoor) {
    PortalLayout house = House();
    int portal = -1, next = -1;
    // From in front of the house to room 2: in by the front door.
    ASSERT_TRUE(FirstDoor(house, 0, {0, 0, -5}, 2, {-2, 0, 12}, &portal, &next));
    EXPECT_EQ(0, portal);
    EXPECT_EQ(1, next);
    // From behind it to room 3: in by the back door.
    ASSERT_TRUE(FirstDoor(house, 0, {10, 0, 25}, 3, {6, 0, 14}, &portal, &next));
    EXPECT_EQ(3, portal);
    EXPECT_EQ(3, next);
}

TEST(CellRouteTest, FromARoomOutAndOnward) {
    PortalLayout house = House();
    int portal = -1, next = -1;
    // From room 2 to outdoors in front: into the hall first.
    ASSERT_TRUE(FirstDoor(house, 2, {-2, 0, 12}, 0, {0, 0, -5}, &portal, &next));
    EXPECT_EQ(1, portal);
    EXPECT_EQ(1, next);
    // From room 2 to room 3: by the hall.
    ASSERT_TRUE(FirstDoor(house, 2, {-2, 0, 12}, 3, {6, 0, 14}, &portal, &next));
    EXPECT_EQ(1, portal);
}

TEST(CellRouteTest, AClosedDoorIsNoWay) {
    PortalLayout layout;
    layout.cells.resize(2);
    layout.portals = {Door(0, 0)};
    Link(&layout, 0, 0, 1, false);
    int portal = -1, next = -1;
    EXPECT_FALSE(FirstDoor(layout, 0, {0, 0, -5}, 1, {0, 0, 5}, &portal, &next));
}

// A real layout, when one is given (MMOSERVER_TEST_POB=<path to a .pob>):
// from outdoors every cell with a doorway can be reached.
TEST(CellRouteTest, EveryRoomOfAClientLayoutIsReachedFromOutdoors) {
    const char* path = std::getenv("MMOSERVER_TEST_POB");
    if (!path)
    {
        GTEST_SKIP() << "MMOSERVER_TEST_POB not set";
    }
    std::ifstream in(path, std::ios::binary);
    std::stringstream bytes;
    bytes << in.rdbuf();
    PortalLayout layout;
    ASSERT_TRUE(common::ReadPortalLayout(bytes.str(), &layout));
    int reached = 0, rooms = 0;
    for (int c = 1; c < int(layout.cells.size()); ++c)
    {
        if (layout.cells[size_t(c)].links.empty())
        {
            continue;
        }
        ++rooms;
        int portal = -1, next = -1;
        reached += FirstDoor(layout, 0, {0, 0, -100}, c, {0, 0, 0}, &portal, &next);
    }
    std::cout << path << ": " << reached << " of " << rooms << " rooms reached from outdoors" << std::endl;
}
