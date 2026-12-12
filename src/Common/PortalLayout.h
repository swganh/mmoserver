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

#ifndef SRC_COMMON_PORTAL_LAYOUT_H_
#define SRC_COMMON_PORTAL_LAYOUT_H_

#include <string>
#include <vector>

namespace common {

// A building's portal layout, the client's .pob (KNOWN_ISSUES #66), as far
// as the server uses it: its cells and each cell's collision, the walls a
// sight line can't pass. Read from the client's own files in
// data/navigation (never in the repository).
//
// The format, as read from the Publish 14 client's files: an IFF (FORM
// sizes big-endian, data little-endian): FORM PRTO / FORM 0003 or 0004 /
// DATA (portal count, cell count), FORM PRTS (the doorways), FORM CELS of
// FORM CELL / FORM 0005: DATA (portal count, whether the world is seen
// from it, the cell's name, its appearance, then its floor), the cell's
// collision, its portals and lights; then FORM PGRF (the path graph).
// The collision is FORM CMSH / FORM 0000 / FORM IDTL / FORM 0000 with
// VERT (x, y, z floats) and INDX (int32, three a triangle); a box,
// FORM EXBX / FORM 0001 with BOX (max x, y, z, min x, y, z); FORM CMPT and
// FORM DTAL group shapes; FORM EXSP (a bounding sphere) and FORM NULL add
// nothing. Cell 0 (r0) is the building's outside: its collision is the
// outer walls and roof.
//
// The doorways: PRTS holds the portals, each a PRTL (a count, then that many
// x, y, z points; layout version 0003) or a FORM IDTL (version 0004, its
// VERT the outline). A cell's FORM PRTL holds one chunk, its version: 0004
// is (passable u8, portal int32, clockwise u8, cell int32, the door style,
// NUL-terminated, a door hardpoint u8, a 3 x 4 transform), 0005 the same
// after a 'disabled' u8.
struct LayoutPoint
{
    float x;
    float y;
    float z;
};

struct LayoutTriangle
{
    LayoutPoint a;
    LayoutPoint b;
    LayoutPoint c;
};

// A doorway out of a cell: which of the layout's portals it is, the cell it
// leads to (0, r0, is outdoors), and whether it can be walked through.
struct LayoutLink
{
    int portal;
    int cell;
    bool passable;
};

struct LayoutCell
{
    std::string name;
    std::string floor;  // its floor (a .flr under appearance/collision/), or empty
    std::vector<LayoutTriangle> collision;
    std::vector<LayoutLink> links;
};

// A portal: the doorway's outline, in the building's coordinates.
struct LayoutPortal
{
    std::vector<LayoutPoint> outline;
};

struct PortalLayout
{
    std::vector<LayoutCell> cells;
    std::vector<LayoutPortal> portals;
};

// Reads a .pob's bytes. False if they aren't a portal layout.
bool ReadPortalLayout(const std::string& bytes, PortalLayout* layout);

// A cell's floor (a .flr): the ground it can be walked on, as triangles in
// the building's coordinates. FORM FLOR / FORM 0006 / VERT (a count, then
// x, y, z floats) and TRIS (a count, then 60 bytes a triangle, its three
// corners' indices first); then BTRE, BEDG and PGRF, not read. Versions
// 0003-0005 are the same without the counts.
struct Floor
{
    std::vector<LayoutTriangle> triangles;
};

// Reads a .flr's bytes. False if they aren't a floor.
bool ReadFloor(const std::string& bytes, Floor* floor);

// Whether the segment from p to q passes through the triangle (Moller and
// Trumbore's test, either face).
bool SegmentHitsTriangle(const LayoutPoint& p, const LayoutPoint& q, const LayoutTriangle& t);

}  // namespace common

#endif  // SRC_COMMON_PORTAL_LAYOUT_H_
