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

#include "Common/LineOfSight.h"

#include <gtest/gtest.h>

using common::SightPoint;
using common::TerrainHides;

namespace {
float Flat(float, float) { return 0.0f; }
// A ridge 6 m high across the x axis, 2 m wide, at x = 10.
float Ridge(float x, float) { return (x > 9.0f && x < 11.0f) ? 6.0f : 0.0f; }
// A bump 0.4 m high at x = 10: within the tolerance.
float Bump(float x, float) { return (x > 9.0f && x < 11.0f) ? 0.4f : 0.0f; }
// Ground rising steadily (a hillside): 1 m every 2 m.
float Slope(float x, float) { return x * 0.5f; }
}  // namespace

TEST(LineOfSightTest, FlatGroundHidesNothing) {
    EXPECT_FALSE(TerrainHides(SightPoint{0, 1.5f, 0}, SightPoint{20, 1.0f, 0}, Flat));
}

TEST(LineOfSightTest, ARidgeBetweenHidesTheTarget) {
    EXPECT_TRUE(TerrainHides(SightPoint{0, 1.5f, 0}, SightPoint{20, 1.0f, 0}, Ridge));
}

TEST(LineOfSightTest, ARidgeIsSeenOverFromAbove) {
    // Both ends well above the ridge's top.
    EXPECT_FALSE(TerrainHides(SightPoint{0, 10.0f, 0}, SightPoint{20, 10.0f, 0}, Ridge));
}

TEST(LineOfSightTest, ASmallBumpIsWithinTheTolerance) {
    EXPECT_FALSE(TerrainHides(SightPoint{0, 0.0f, 0}, SightPoint{20, 0.0f, 0}, Bump));
}

TEST(LineOfSightTest, AnEvenHillsideHidesNothing) {
    // Standing on the slope, each end at its own ground plus a height.
    EXPECT_FALSE(TerrainHides(SightPoint{0, 1.5f, 0}, SightPoint{20, 11.0f, 0}, Slope));
}

TEST(LineOfSightTest, CloseByIsNeverHidden) {
    // Within two steps: the two ends' own ground.
    EXPECT_FALSE(TerrainHides(SightPoint{9.5f, 0.0f, 0}, SightPoint{10.5f, 0.0f, 0}, Ridge));
}

TEST(LineOfSightTest, TheRidgeHidesAlongEitherAxis) {
    auto ridgeOnZ = [](float, float z) { return (z > 9.0f && z < 11.0f) ? 6.0f : 0.0f; };
    EXPECT_TRUE(TerrainHides(SightPoint{0, 1.5f, 0}, SightPoint{0, 1.0f, 20}, ridgeOnZ));
    EXPECT_FALSE(TerrainHides(SightPoint{0, 1.5f, 0}, SightPoint{20, 1.0f, 0}, ridgeOnZ));
}
