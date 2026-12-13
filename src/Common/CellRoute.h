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

#ifndef SRC_COMMON_CELL_ROUTE_H_
#define SRC_COMMON_CELL_ROUTE_H_

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include "Common/PortalLayout.h"

namespace common {

// Finding the way through a building's rooms (pathfinding, indoors): from a
// point in one cell to a point in another, by the cells' doorways (the
// layout's passable portals; cell 0 is outdoors). Points are in the
// building's coordinates.

// Where a doorway is walked through: the middle of its outline, at its
// lowest (the floor).
inline LayoutPoint DoorPoint(const LayoutPortal& portal)
{
    LayoutPoint at {0.0f, std::numeric_limits<float>::max(), 0.0f};
    if (portal.outline.empty())
    {
        return LayoutPoint {0.0f, 0.0f, 0.0f};
    }
    float sx = 0.0f, sz = 0.0f;
    for (const LayoutPoint& p : portal.outline)
    {
        sx += p.x;
        sz += p.z;
        at.y = std::min(at.y, p.y);
    }
    at.x = sx / float(portal.outline.size());
    at.z = sz / float(portal.outline.size());
    return at;
}

inline float Between(const LayoutPoint& a, const LayoutPoint& b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

// The first doorway on the shortest way from `from` in cell `fromCell` to
// `to` in cell `toCell`: true, with the portal in `portal` and the cell it
// leads into in `nextCell`. False if they are in the same cell (walk
// straight) or there is no way between them.
inline bool FirstDoor(const PortalLayout& layout, int fromCell, const LayoutPoint& from, int toCell,
                      const LayoutPoint& to, int* portal, int* nextCell)
{
    int cells = int(layout.cells.size());
    if (fromCell == toCell || fromCell < 0 || toCell < 0 || fromCell >= cells || toCell >= cells)
    {
        return false;
    }
    // A shortest way over the doorways: a doorway is reached at its point,
    // from the cell on either side; the first leg starts at `from`.
    struct Arrival
    {
        float cost = std::numeric_limits<float>::max();
        int firstPortal = -1;
        int firstCell = -1;
        LayoutPoint at {0, 0, 0};
        bool done = false;
    };
    std::vector<Arrival> inCell(static_cast<size_t>(cells));  // the best arrival into each cell
    inCell[size_t(fromCell)].cost = 0.0f;
    inCell[size_t(fromCell)].at = from;
    float best = std::numeric_limits<float>::max();
    int bestPortal = -1;
    int bestCell = -1;
    for (int round = 0; round < cells; ++round)
    {
        int c = -1;
        for (int k = 0; k < cells; ++k)
        {
            if (!inCell[size_t(k)].done && inCell[size_t(k)].cost < std::numeric_limits<float>::max()
                    && (c < 0 || inCell[size_t(k)].cost < inCell[size_t(c)].cost))
            {
                c = k;
            }
        }
        if (c < 0)
        {
            break;
        }
        Arrival& here = inCell[size_t(c)];
        here.done = true;
        if (c == toCell)
        {
            float total = here.cost + Between(here.at, to);
            if (total < best)
            {
                best = total;
                bestPortal = here.firstPortal;
                bestCell = here.firstCell;
            }
            continue;
        }
        for (const LayoutLink& link : layout.cells[size_t(c)].links)
        {
            if (!link.passable || link.portal < 0 || size_t(link.portal) >= layout.portals.size() || link.cell < 0
                    || link.cell >= cells)
            {
                continue;
            }
            LayoutPoint door = DoorPoint(layout.portals[size_t(link.portal)]);
            float cost = here.cost + Between(here.at, door);
            Arrival& there = inCell[size_t(link.cell)];
            if (!there.done && cost < there.cost)
            {
                there.cost = cost;
                there.at = door;
                there.firstPortal = (c == fromCell) ? link.portal : here.firstPortal;
                there.firstCell = (c == fromCell) ? link.cell : here.firstCell;
            }
        }
    }
    if (bestPortal < 0)
    {
        return false;
    }
    *portal = bestPortal;
    *nextCell = bestCell;
    return true;
}

}  // namespace common

#endif  // SRC_COMMON_CELL_ROUTE_H_
