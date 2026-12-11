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

#ifndef SRC_COMMON_FOOTPRINT_H_
#define SRC_COMMON_FOOTPRINT_H_

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace common {

// Walking round buildings on the open ground (pathfinding, stage 1): a
// building's footprint is the convex outline of its outer walls on the
// ground, and a walker whose straight way crosses it goes round it, by its
// corners. Points are on the ground: x and z.
struct GroundPoint
{
    float x;
    float z;
};

inline float Cross(const GroundPoint& o, const GroundPoint& a, const GroundPoint& b)
{
    return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x);
}

inline float Distance(const GroundPoint& a, const GroundPoint& b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

// The convex hull of the points, counter-clockwise (x right, z up), without
// repeated or in-line points (Andrew's monotone chain). Fewer than three
// distinct points give what there is.
inline std::vector<GroundPoint> ConvexHull(std::vector<GroundPoint> points)
{
    std::sort(points.begin(), points.end(), [](const GroundPoint& a, const GroundPoint& b) {
        return a.x < b.x || (a.x == b.x && a.z < b.z);
    });
    points.erase(std::unique(points.begin(), points.end(), [](const GroundPoint& a, const GroundPoint& b) {
        return a.x == b.x && a.z == b.z;
    }), points.end());
    if (points.size() < 3)
    {
        return points;
    }
    std::vector<GroundPoint> hull(2 * points.size());
    size_t k = 0;
    for (size_t i = 0; i < points.size(); ++i)
    {
        while (k >= 2 && Cross(hull[k - 2], hull[k - 1], points[i]) <= 0)
        {
            --k;
        }
        hull[k++] = points[i];
    }
    for (size_t i = points.size() - 1, lower = k + 1; i > 0; --i)
    {
        while (k >= lower && Cross(hull[k - 2], hull[k - 1], points[i - 1]) <= 0)
        {
            --k;
        }
        hull[k++] = points[i - 1];
    }
    hull.resize(k - 1);
    return hull;
}

// A convex counter-clockwise outline pushed out by `by` metres: each edge
// moves out by `by`, the corners where the moved edges meet (a sharp
// corner's at most three times as far out).
inline std::vector<GroundPoint> Inflate(const std::vector<GroundPoint>& hull, float by)
{
    size_t n = hull.size();
    if (n < 3)
    {
        return hull;
    }
    std::vector<GroundPoint> out(n);
    for (size_t i = 0; i < n; ++i)
    {
        const GroundPoint& prev = hull[(i + n - 1) % n];
        const GroundPoint& here = hull[i];
        const GroundPoint& next = hull[(i + 1) % n];
        // Outward normals of the edges in and out of this corner (to the
        // right of a counter-clockwise edge).
        float l1 = Distance(prev, here);
        float l2 = Distance(here, next);
        GroundPoint n1 {(here.z - prev.z) / l1, -(here.x - prev.x) / l1};
        GroundPoint n2 {(next.z - here.z) / l2, -(next.x - here.x) / l2};
        float dot = n1.x * n2.x + n1.z * n2.z;
        float scale = by / std::max(1.0f + dot, 2.0f / 9.0f);  // a corner at most 3 * by out
        out[i] = GroundPoint {here.x + (n1.x + n2.x) * scale, here.z + (n1.z + n2.z) * scale};
    }
    return out;
}

// Where the segment from a to b goes through the inside of a convex
// counter-clockwise outline, as the fraction of the way along it that it
// enters at (Cyrus and Beck's clipping); negative if it doesn't (passing
// along an edge or touching a corner is not going through). An outline of
// fewer than three points has no inside.
inline float SegmentEnters(const GroundPoint& a, const GroundPoint& b, const std::vector<GroundPoint>& poly)
{
    const float kEpsilon = 1e-4f;
    size_t n = poly.size();
    if (n < 3)
    {
        return -1.0f;
    }
    float enter = 0.0f;
    float leave = 1.0f;
    GroundPoint d {b.x - a.x, b.z - a.z};
    for (size_t i = 0; i < n; ++i)
    {
        const GroundPoint& p = poly[i];
        const GroundPoint& q = poly[(i + 1) % n];
        // Inside is to the left of each edge: f(t) = cross(edge, a + t d - p) > 0.
        float ex = q.x - p.x;
        float ez = q.z - p.z;
        float f0 = ex * (a.z - p.z) - ez * (a.x - p.x);
        float df = ex * d.z - ez * d.x;
        float length = std::sqrt(ex * ex + ez * ez);
        float margin = kEpsilon * length;
        if (std::fabs(df) < 1e-12f)
        {
            if (f0 <= margin)
            {
                return -1.0f;  // parallel, on or outside this edge
            }
            continue;
        }
        float t = (margin - f0) / df;  // where it crosses this edge's line
        if (df > 0)
        {
            enter = std::max(enter, t);
        }
        else
        {
            leave = std::min(leave, t);
        }
        if (enter >= leave)
        {
            return -1.0f;
        }
    }
    return enter;
}

// Whether the point is inside the convex counter-clockwise outline.
inline bool Inside(const GroundPoint& p, const std::vector<GroundPoint>& poly)
{
    if (poly.size() < 3)
    {
        return false;
    }
    for (size_t i = 0; i < poly.size(); ++i)
    {
        if (Cross(poly[i], poly[(i + 1) % poly.size()], p) <= 0)
        {
            return false;
        }
    }
    return true;
}

// The shortest way from a to b that doesn't go through `block`, by the
// corners of `corners` (an outline round it, outside it): the corners to
// walk to, in order, then b. Straight to b when nothing is in the way, and
// also when a or b is inside `block` (it can't be gone round).
inline std::vector<GroundPoint> WayAround(const GroundPoint& a, const GroundPoint& b,
                                          const std::vector<GroundPoint>& block,
                                          const std::vector<GroundPoint>& corners)
{
    if (SegmentEnters(a, b, block) < 0 || Inside(a, block) || Inside(b, block))
    {
        return {b};
    }
    // Shortest paths over the points (a, b, the corners), where two points
    // are joined if the way between them doesn't go through `block`.
    std::vector<GroundPoint> nodes {a, b};
    nodes.insert(nodes.end(), corners.begin(), corners.end());
    size_t n = nodes.size();
    std::vector<float> best(n, std::numeric_limits<float>::max());
    std::vector<size_t> from(n, n);
    std::vector<bool> done(n, false);
    best[0] = 0.0f;
    for (size_t round = 0; round < n; ++round)
    {
        size_t u = n;
        for (size_t i = 0; i < n; ++i)
        {
            if (!done[i] && best[i] < std::numeric_limits<float>::max() && (u == n || best[i] < best[u]))
            {
                u = i;
            }
        }
        if (u == n || u == 1)
        {
            break;
        }
        done[u] = true;
        for (size_t v = 0; v < n; ++v)
        {
            if (done[v] || v == u || SegmentEnters(nodes[u], nodes[v], block) >= 0)
            {
                continue;
            }
            float through = best[u] + Distance(nodes[u], nodes[v]);
            if (through < best[v])
            {
                best[v] = through;
                from[v] = u;
            }
        }
    }
    if (from[1] == n)
    {
        return {b};  // no way round (shouldn't happen): straight on
    }
    std::vector<GroundPoint> way;
    for (size_t v = 1; v != 0; v = from[v])
    {
        way.push_back(nodes[v]);
    }
    std::reverse(way.begin(), way.end());
    return way;
}

}  // namespace common

#endif  // SRC_COMMON_FOOTPRINT_H_
