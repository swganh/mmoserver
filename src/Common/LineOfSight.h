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

#ifndef SRC_COMMON_LINE_OF_SIGHT_H_
#define SRC_COMMON_LINE_OF_SIGHT_H_

#include <cmath>

namespace common {

// Line of sight over the open ground (KNOWN_ISSUES #66): whether the
// terrain stands between two points, from the heightmap alone. Buildings
// and other collision are not part of it.
//
// The sight line runs from `eye` to `target` (x, height, z). It is sampled
// every `step` metres, leaving out the first and last `step`, which the
// two ends' own ground takes; the terrain hides the target where it rises
// more than `tolerance` above the line, which allows for the heightmap's
// coarseness (a cell of 1-2 m) and small bumps. `heightAt(x, z)` is the
// ground's height.
struct SightPoint
{
    float x;
    float y;
    float z;
};

template <typename HeightAt>
inline bool TerrainHides(const SightPoint& eye, const SightPoint& target, HeightAt heightAt,
                         float step = 1.0f, float tolerance = 0.5f)
{
    float dx = target.x - eye.x;
    float dz = target.z - eye.z;
    float length = std::sqrt(dx * dx + dz * dz);
    if (length <= 2.0f * step)
    {
        return false;
    }
    for (float along = step; along <= length - step; along += step)
    {
        float t = along / length;
        float lineHeight = eye.y + (target.y - eye.y) * t;
        if (heightAt(eye.x + dx * t, eye.z + dz * t) > lineHeight + tolerance)
        {
            return true;
        }
    }
    return false;
}

}  // namespace common

#endif  // SRC_COMMON_LINE_OF_SIGHT_H_
