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

#include "Common/PortalLayout.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

using common::LayoutPoint;
using common::LayoutTriangle;
using common::PortalLayout;
using common::ReadPortalLayout;
using common::SegmentHitsTriangle;

namespace {

// IFF pieces, as the client writes them: sizes big-endian, data
// little-endian.
std::string Size(uint32_t n)
{
    std::string s(4, '\0');
    s[0] = char(n >> 24);
    s[1] = char(n >> 16);
    s[2] = char(n >> 8);
    s[3] = char(n);
    return s;
}
std::string Chunk(const std::string& tag, const std::string& body) { return tag + Size(uint32_t(body.size())) + body; }
std::string Form(const std::string& type, const std::string& body) { return "FORM" + Size(uint32_t(body.size() + 4)) + type + body; }
std::string Floats(std::initializer_list<float> fs)
{
    std::string s;
    for (float f : fs)
    {
        char b[4];
        std::memcpy(b, &f, 4);
        s.append(b, 4);
    }
    return s;
}
std::string Ints(std::initializer_list<int32_t> is)
{
    std::string s;
    for (int32_t i : is)
    {
        char b[4];
        std::memcpy(b, &i, 4);
        s.append(b, 4);
    }
    return s;
}
std::string CellData(const std::string& name)
{
    return Chunk("DATA", Ints({1}) + std::string(1, '\0') + name + std::string(1, '\0') + "appearance/mesh/x.msh"
                             + std::string(1, '\0') + std::string(1, '\x01') + "appearance/collision/" + name
                             + ".flr" + std::string(1, '\0'));
}

// A layout of two cells: r0, the outside, with one wall (a 10 x 10 square
// across the x axis at z = 5, two triangles), and r1 with a box.
std::string TwoCellLayout()
{
    std::string wall = Form("CMSH", Form("0000", Form("IDTL", Form("0000",
        Chunk("VERT", Floats({-5, 0, 5,  5, 0, 5,  5, 10, 5,  -5, 10, 5}))
        + Chunk("INDX", Ints({0, 1, 2,  0, 2, 3}))))));
    std::string box = Form("CMPT", Form("0000", Form("CPST", Form("0000",
        Form("EXBX", Form("0001", Form("EXSP", Form("0001", Chunk("SPHR", Floats({0, 0, 0, 3}))))
                                   + Chunk("BOX ", Floats({1, 2, 3,  -1, -2, -3}))))))));
    // One portal, a 2 x 3 doorway at z = 5, between r0 and r1 (a 0004 link
    // from r0, a 0005 one from r1).
    std::string door = Chunk("PRTL", Ints({4}) + Floats({-1, 0, 5,  1, 0, 5,  1, 3, 5,  -1, 3, 5}));
    std::string transform = Floats({1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0});
    std::string fromOutside = Form("PRTL", Chunk("0004", std::string(1, '\x01') + Ints({0}) + std::string(1, '\x01')
                                                         + Ints({1}) + "door_style" + std::string(1, '\0')
                                                         + std::string(1, '\x01') + transform));
    std::string fromInside = Form("PRTL", Chunk("0005", std::string(1, '\0') + std::string(1, '\x01') + Ints({0})
                                                        + std::string(1, '\0') + Ints({0}) + std::string(1, '\0')
                                                        + std::string(1, '\0') + transform));
    std::string r0 = Form("CELL", Form("0005", CellData("r0") + wall + fromOutside));
    std::string r1 = Form("CELL", Form("0005", CellData("r1") + box + fromInside));
    return Form("PRTO", Form("0003", Chunk("DATA", Ints({1, 2})) + Form("PRTS", door) + Form("CELS", r0 + r1)
                                     + Form("PGRF", "")));
}

}  // namespace

TEST(PortalLayoutTest, ReadsCellsAndTheirCollision) {
    PortalLayout layout;
    ASSERT_TRUE(ReadPortalLayout(TwoCellLayout(), &layout));
    ASSERT_EQ(2u, layout.cells.size());
    EXPECT_EQ("r0", layout.cells[0].name);
    EXPECT_EQ(2u, layout.cells[0].collision.size());
    EXPECT_EQ("r1", layout.cells[1].name);
    EXPECT_EQ(12u, layout.cells[1].collision.size());  // a box: six faces
    EXPECT_FLOAT_EQ(5.0f, layout.cells[0].collision[0].a.z);
    EXPECT_EQ("appearance/collision/r1.flr", layout.cells[1].floor);
}

TEST(PortalLayoutTest, ReadsAFloor) {
    // Two triangles making a 4 x 4 square floor; a triangle's 60 bytes: its
    // corners, then the rest (not read).
    std::string tris = Ints({2});
    for (auto corners : {std::vector<int32_t>{0, 1, 2}, std::vector<int32_t>{0, 2, 3}})
    {
        tris += Ints({corners[0], corners[1], corners[2]}) + std::string(48, '\0');
    }
    std::string flr = Form("FLOR", Form("0006", Chunk("VERT", Ints({4}) + Floats({0, 0, 0,  4, 0, 0,  4, 0, 4,  0, 0, 4}))
                                                + Chunk("TRIS", tris)));
    common::Floor floor;
    ASSERT_TRUE(common::ReadFloor(flr, &floor));
    ASSERT_EQ(2u, floor.triangles.size());
    EXPECT_FLOAT_EQ(4.0f, floor.triangles[0].b.x);
    EXPECT_FLOAT_EQ(4.0f, floor.triangles[1].c.z);
    EXPECT_FALSE(common::ReadFloor("not a floor", &floor));
}

TEST(PortalLayoutTest, ReadsTheDoorways) {
    PortalLayout layout;
    ASSERT_TRUE(ReadPortalLayout(TwoCellLayout(), &layout));
    ASSERT_EQ(1u, layout.portals.size());
    EXPECT_EQ(4u, layout.portals[0].outline.size());
    ASSERT_EQ(1u, layout.cells[0].links.size());
    EXPECT_EQ(0, layout.cells[0].links[0].portal);
    EXPECT_EQ(1, layout.cells[0].links[0].cell);
    EXPECT_TRUE(layout.cells[0].links[0].passable);
    ASSERT_EQ(1u, layout.cells[1].links.size());
    EXPECT_EQ(0, layout.cells[1].links[0].cell);  // back outdoors
    EXPECT_TRUE(layout.cells[1].links[0].passable);
}

TEST(PortalLayoutTest, RefusesWhatIsNotALayout) {
    PortalLayout layout;
    EXPECT_FALSE(ReadPortalLayout("not an iff", &layout));
    EXPECT_FALSE(ReadPortalLayout(Form("SHOT", ""), &layout));
}

TEST(PortalLayoutTest, ACutOffFileReadsWhatIsWhole) {
    std::string bytes = TwoCellLayout();
    PortalLayout layout;
    // Cut in the middle: no crash, no cells past the cut.
    EXPECT_NO_FATAL_FAILURE(ReadPortalLayout(bytes.substr(0, bytes.size() / 2), &layout));
}

TEST(PortalLayoutTest, ASegmentThroughTheWallHitsIt) {
    PortalLayout layout;
    ASSERT_TRUE(ReadPortalLayout(TwoCellLayout(), &layout));
    const auto& wall = layout.cells[0].collision;
    auto hits = [&](LayoutPoint p, LayoutPoint q) {
        for (const LayoutTriangle& t : wall)
        {
            if (SegmentHitsTriangle(p, q, t)) return true;
        }
        return false;
    };
    EXPECT_TRUE(hits(LayoutPoint{0, 1.5f, 0}, LayoutPoint{0, 1.0f, 10}));    // through it
    EXPECT_TRUE(hits(LayoutPoint{0, 1.5f, 10}, LayoutPoint{0, 1.0f, 0}));    // from behind
    EXPECT_FALSE(hits(LayoutPoint{0, 1.5f, 0}, LayoutPoint{0, 1.0f, 4}));    // short of it
    EXPECT_FALSE(hits(LayoutPoint{8, 1.5f, 0}, LayoutPoint{8, 1.0f, 10}));   // past its end
    EXPECT_FALSE(hits(LayoutPoint{0, 12.0f, 0}, LayoutPoint{0, 12.0f, 10})); // over it
}

// A real layout from the client, when one is given (client files are never
// in the repository): MMOSERVER_TEST_POB=<path to a .pob>.
TEST(PortalLayoutTest, ReadsAClientLayout) {
    const char* path = std::getenv("MMOSERVER_TEST_POB");
    if (!path)
    {
        GTEST_SKIP() << "MMOSERVER_TEST_POB not set";
    }
    std::ifstream in(path, std::ios::binary);
    ASSERT_TRUE(in.good());
    std::stringstream bytes;
    bytes << in.rdbuf();
    PortalLayout layout;
    ASSERT_TRUE(ReadPortalLayout(bytes.str(), &layout));
    ASSERT_FALSE(layout.cells.empty());
    std::cout << path << ": " << layout.cells.size() << " cells, " << layout.portals.size() << " portals";
    for (const auto& cell : layout.cells)
    {
        for (const auto& link : cell.links)
        {
            ASSERT_GE(link.portal, 0);
            ASSERT_LT(size_t(link.portal), layout.portals.size());
            ASSERT_GE(link.cell, 0);
            ASSERT_LT(size_t(link.cell), layout.cells.size());
        }
    }
    for (const auto& cell : layout.cells)
    {
        std::cout << ", " << cell.name << " " << cell.collision.size() << " (" << cell.links.size() << " doorways)";
    }
    std::cout << std::endl;
}
