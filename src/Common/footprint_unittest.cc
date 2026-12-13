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

#include "Common/Footprint.h"

#include <gtest/gtest.h>

using common::ConvexHull;
using common::GroundPoint;
using common::Inflate;
using common::Inside;
using common::SegmentEnters;
using common::WayAround;

namespace {
// A 10 x 10 building centred on the origin, counter-clockwise.
std::vector<GroundPoint> Square() { return {{-5, -5}, {5, -5}, {5, 5}, {-5, 5}}; }

float Length(GroundPoint from, const std::vector<GroundPoint>& way)
{
    float total = 0;
    for (const GroundPoint& p : way)
    {
        total += common::Distance(from, p);
        from = p;
    }
    return total;
}
}  // namespace

TEST(FootprintTest, TheHullOfAWallsPointsIsItsOutline) {
    // The square's corners, points inside it and on its edges.
    std::vector<GroundPoint> hull = ConvexHull({{0, 0}, {5, 5}, {-5, -5}, {5, -5}, {-5, 5}, {2, 3}, {0, 5}, {5, 0}});
    ASSERT_EQ(4u, hull.size());
    for (size_t i = 0; i < hull.size(); ++i)
    {
        // Counter-clockwise: every turn is to the left.
        EXPECT_GT(common::Cross(hull[i], hull[(i + 1) % 4], hull[(i + 2) % 4]), 0);
    }
}

TEST(FootprintTest, InflatingMovesEachEdgeOut) {
    std::vector<GroundPoint> big = Inflate(Square(), 1.0f);
    ASSERT_EQ(4u, big.size());
    EXPECT_NEAR(-6.0f, big[0].x, 1e-4f);
    EXPECT_NEAR(-6.0f, big[0].z, 1e-4f);
    EXPECT_NEAR(6.0f, big[2].x, 1e-4f);
    EXPECT_NEAR(6.0f, big[2].z, 1e-4f);
}

TEST(FootprintTest, ASegmentThroughTheSquareEntersIt) {
    EXPECT_NEAR(0.25f, SegmentEnters({-10, 0}, {10, 0}, Square()), 1e-3f);
    EXPECT_LT(SegmentEnters({-10, 6}, {10, 6}, Square()), 0);    // past it
    EXPECT_LT(SegmentEnters({-10, 5}, {10, 5}, Square()), 0);    // along its edge
    EXPECT_LT(SegmentEnters({-10, 0}, {-6, 0}, Square()), 0);    // short of it
    EXPECT_LT(SegmentEnters({-6, 4}, {-4, 6}, Square()), 0);     // touching a corner
    EXPECT_TRUE(Inside({0, 0}, Square()));
    EXPECT_FALSE(Inside({5, 0}, Square()));                      // on its edge
}

TEST(FootprintTest, AClearWayIsStraight) {
    std::vector<GroundPoint> way = WayAround({-10, 8}, {10, 8}, Square(), Inflate(Square(), 1.0f));
    ASSERT_EQ(1u, way.size());
    EXPECT_EQ(10.0f, way[0].x);
}

TEST(FootprintTest, ABlockedWayGoesRoundByTheNearerCorners) {
    std::vector<GroundPoint> corners = Inflate(Square(), 1.0f);
    // From the left to the right, a little above the middle: round the top.
    std::vector<GroundPoint> way = WayAround({-10, 1}, {10, 1}, Square(), corners);
    ASSERT_EQ(3u, way.size());
    EXPECT_NEAR(-6.0f, way[0].x, 1e-3f);
    EXPECT_NEAR(6.0f, way[0].z, 1e-3f);
    EXPECT_NEAR(6.0f, way[1].x, 1e-3f);
    EXPECT_NEAR(6.0f, way[1].z, 1e-3f);
    EXPECT_EQ(10.0f, way[2].x);
    // No leg of it goes through the building.
    GroundPoint from {-10, 1};
    for (const GroundPoint& p : way)
    {
        EXPECT_LT(SegmentEnters(from, p, Square()), 0);
        from = p;
    }
}

TEST(FootprintTest, RoundACornerTakesOneCorner) {
    // From the left side to the bottom side: round the bottom-left corner.
    std::vector<GroundPoint> way = WayAround({-8, 2}, {2, -8}, Square(), Inflate(Square(), 1.0f));
    ASSERT_EQ(2u, way.size());
    EXPECT_NEAR(-6.0f, way[0].x, 1e-3f);
    EXPECT_NEAR(-6.0f, way[0].z, 1e-3f);
    EXPECT_NEAR(2.0f * std::sqrt(68.0f), Length({-8, 2}, way), 1e-3f);  // two legs of sqrt(2^2 + 8^2)
}

TEST(FootprintTest, FromOrToInsideItGoesStraight) {
    // A walker already in the footprint, or a target in it: no way round.
    EXPECT_EQ(1u, WayAround({0, 0}, {10, 0}, Square(), Inflate(Square(), 1.0f)).size());
    EXPECT_EQ(1u, WayAround({-10, 0}, {1, 1}, Square(), Inflate(Square(), 1.0f)).size());
}

TEST(FootprintTest, ARotatedTriangleIsGoneRound) {
    std::vector<GroundPoint> tri = ConvexHull({{0, -4}, {4, 3}, {-4, 3}});
    std::vector<GroundPoint> way = WayAround({0, -10}, {0, 10}, tri, Inflate(tri, 1.0f));
    ASSERT_GE(way.size(), 2u);
    GroundPoint from {0, -10};
    for (const GroundPoint& p : way)
    {
        EXPECT_LT(SegmentEnters(from, p, tri), 0);
        from = p;
    }
}
