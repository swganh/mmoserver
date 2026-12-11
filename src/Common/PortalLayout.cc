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

#include <cmath>
#include <cstdint>
#include <cstring>

namespace common {

namespace {

struct Chunk
{
    std::string tag;   // the chunk's tag, or a FORM's type
    bool form;
    size_t body;       // where its contents start (after a FORM's type)
    size_t end;
};

// The chunks between begin and end. Stops at a chunk that runs past end.
std::vector<Chunk> Chunks(const std::string& d, size_t begin, size_t end)
{
    std::vector<Chunk> out;
    size_t o = begin;
    while (o + 8 <= end)
    {
        uint32_t size = (uint32_t(uint8_t(d[o + 4])) << 24) | (uint32_t(uint8_t(d[o + 5])) << 16)
                        | (uint32_t(uint8_t(d[o + 6])) << 8) | uint32_t(uint8_t(d[o + 7]));
        size_t next = o + 8 + size;
        if (next > end)
        {
            break;
        }
        Chunk c;
        c.form = d.compare(o, 4, "FORM") == 0;
        if (c.form)
        {
            if (size < 4)
            {
                break;
            }
            c.tag = d.substr(o + 8, 4);
            c.body = o + 12;
        }
        else
        {
            c.tag = d.substr(o, 4);
            c.body = o + 8;
        }
        c.end = next;
        out.push_back(c);
        o = next;
    }
    return out;
}

const Chunk* Find(const std::vector<Chunk>& chunks, const char* tag, bool form)
{
    for (const Chunk& c : chunks)
    {
        if (c.form == form && c.tag == tag)
        {
            return &c;
        }
    }
    return nullptr;
}

float Float(const std::string& d, size_t at)
{
    float f;
    std::memcpy(&f, d.data() + at, 4);
    return f;
}

int32_t Int(const std::string& d, size_t at)
{
    int32_t i;
    std::memcpy(&i, d.data() + at, 4);
    return i;
}

// FORM IDTL / FORM 0000 / VERT, INDX
void ReadIndexedTriangles(const std::string& d, const Chunk& idtl, std::vector<LayoutTriangle>* out)
{
    std::vector<Chunk> versions = Chunks(d, idtl.body, idtl.end);
    if (versions.empty() || !versions[0].form)
    {
        return;
    }
    std::vector<Chunk> parts = Chunks(d, versions[0].body, versions[0].end);
    const Chunk* vert = Find(parts, "VERT", false);
    const Chunk* indx = Find(parts, "INDX", false);
    if (!vert || !indx)
    {
        return;
    }
    size_t vertexCount = (vert->end - vert->body) / 12;
    size_t indexCount = (indx->end - indx->body) / 4;
    for (size_t i = 0; i + 2 < indexCount; i += 3)
    {
        LayoutPoint p[3];
        bool ok = true;
        for (int k = 0; k < 3; ++k)
        {
            int32_t index = Int(d, indx->body + (i + k) * 4);
            if (index < 0 || size_t(index) >= vertexCount)
            {
                ok = false;
                break;
            }
            size_t at = vert->body + size_t(index) * 12;
            p[k] = LayoutPoint{Float(d, at), Float(d, at + 4), Float(d, at + 8)};
        }
        if (ok)
        {
            out->push_back(LayoutTriangle{p[0], p[1], p[2]});
        }
    }
}

// A box as its twelve triangles.
void AddBox(const LayoutPoint& hi, const LayoutPoint& lo, std::vector<LayoutTriangle>* out)
{
    LayoutPoint v[8];
    for (int i = 0; i < 8; ++i)
    {
        v[i] = LayoutPoint{(i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z};
    }
    static const int faces[6][4] = {
        {0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
    for (const auto& f : faces)
    {
        out->push_back(LayoutTriangle{v[f[0]], v[f[1]], v[f[2]]});
        out->push_back(LayoutTriangle{v[f[0]], v[f[2]], v[f[3]]});
    }
}

// Any collision shape: meshes and boxes, and the groups that hold them.
void ReadShape(const std::string& d, const Chunk& shape, std::vector<LayoutTriangle>* out, int depth)
{
    if (depth > 16 || !shape.form)
    {
        return;
    }
    if (shape.tag == "IDTL")
    {
        ReadIndexedTriangles(d, shape, out);
    }
    else if (shape.tag == "EXBX")
    {
        std::vector<Chunk> versions = Chunks(d, shape.body, shape.end);
        if (!versions.empty() && versions[0].form)
        {
            std::vector<Chunk> parts = Chunks(d, versions[0].body, versions[0].end);
            const Chunk* box = Find(parts, "BOX ", false);
            if (box && box->end - box->body >= 24)
            {
                AddBox(LayoutPoint{Float(d, box->body), Float(d, box->body + 4), Float(d, box->body + 8)},
                       LayoutPoint{Float(d, box->body + 12), Float(d, box->body + 16), Float(d, box->body + 20)},
                       out);
            }
        }
    }
    else if (shape.tag == "CMSH" || shape.tag == "CMPT" || shape.tag == "DTAL" || shape.tag == "CPST"
             || shape.tag.find_first_not_of("0123456789") == std::string::npos)
    {
        // A mesh, a group, or a version form: what's inside.
        for (const Chunk& c : Chunks(d, shape.body, shape.end))
        {
            ReadShape(d, c, out, depth + 1);
        }
    }
}

// A NUL-terminated string at `at`, moving `at` past it.
std::string String(const std::string& d, size_t* at, size_t end)
{
    size_t z = d.find('\0', *at);
    if (z == std::string::npos || z >= end)
    {
        *at = end;
        return std::string();
    }
    std::string s = d.substr(*at, z - *at);
    *at = z + 1;
    return s;
}

}  // namespace

bool ReadPortalLayout(const std::string& bytes, PortalLayout* layout)
{
    layout->cells.clear();
    std::vector<Chunk> top = Chunks(bytes, 0, bytes.size());
    if (top.empty() || !top[0].form || top[0].tag != "PRTO")
    {
        return false;
    }
    std::vector<Chunk> versions = Chunks(bytes, top[0].body, top[0].end);
    if (versions.empty() || !versions[0].form)
    {
        return false;
    }
    std::vector<Chunk> layoutParts = Chunks(bytes, versions[0].body, versions[0].end);
    const Chunk* cels = Find(layoutParts, "CELS", true);
    if (!cels)
    {
        return false;
    }
    // The portals' outlines.
    layout->portals.clear();
    if (const Chunk* prts = Find(layoutParts, "PRTS", true))
    {
        for (const Chunk& portal : Chunks(bytes, prts->body, prts->end))
        {
            LayoutPortal out;
            if (!portal.form && portal.tag == "PRTL" && portal.end - portal.body >= 4)
            {
                int32_t count = Int(bytes, portal.body);
                for (int32_t k = 0; k < count && portal.body + 4 + size_t(k + 1) * 12 <= portal.end; ++k)
                {
                    size_t at = portal.body + 4 + size_t(k) * 12;
                    out.outline.push_back(LayoutPoint{Float(bytes, at), Float(bytes, at + 4), Float(bytes, at + 8)});
                }
            }
            else if (portal.form && portal.tag == "IDTL")
            {
                std::vector<Chunk> idtlVersions = Chunks(bytes, portal.body, portal.end);
                if (!idtlVersions.empty() && idtlVersions[0].form)
                {
                    std::vector<Chunk> idtlParts = Chunks(bytes, idtlVersions[0].body, idtlVersions[0].end);
                    if (const Chunk* vert = Find(idtlParts, "VERT", false))
                    {
                        for (size_t at = vert->body; at + 12 <= vert->end; at += 12)
                        {
                            out.outline.push_back(LayoutPoint{Float(bytes, at), Float(bytes, at + 4), Float(bytes, at + 8)});
                        }
                    }
                }
            }
            else
            {
                continue;
            }
            layout->portals.push_back(out);
        }
    }
    for (const Chunk& cell : Chunks(bytes, cels->body, cels->end))
    {
        if (!cell.form || cell.tag != "CELL")
        {
            continue;
        }
        LayoutCell out;
        std::vector<Chunk> cellVersions = Chunks(bytes, cell.body, cell.end);
        if (!cellVersions.empty() && cellVersions[0].form)
        {
            std::vector<Chunk> parts = Chunks(bytes, cellVersions[0].body, cellVersions[0].end);
            for (const Chunk& part : parts)
            {
                if (!part.form && part.tag == "DATA" && part.end - part.body > 5)
                {
                    size_t at = part.body + 5;  // portal count, sees the world
                    out.name = String(bytes, &at, part.end);
                    String(bytes, &at, part.end);  // its appearance
                    if (at < part.end && bytes[at] != 0)
                    {
                        ++at;
                        out.floor = String(bytes, &at, part.end);
                    }
                }
                else if (part.form && part.tag == "PRTL")
                {
                    // A doorway out of the cell.
                    std::vector<Chunk> linkVersions = Chunks(bytes, part.body, part.end);
                    if (linkVersions.empty() || linkVersions[0].form)
                    {
                        continue;
                    }
                    const Chunk& link = linkVersions[0];
                    size_t at = link.body;
                    if (link.tag == "0005")
                    {
                        ++at;  // disabled
                    }
                    else if (link.tag != "0004")
                    {
                        continue;
                    }
                    if (at + 10 > link.end)
                    {
                        continue;
                    }
                    LayoutLink out2;
                    out2.passable = bytes[at] != 0;
                    out2.portal = Int(bytes, at + 1);
                    out2.cell = Int(bytes, at + 6);
                    out.links.push_back(out2);
                }
                else if (part.form)
                {
                    ReadShape(bytes, part, &out.collision, 0);
                }
            }
        }
        layout->cells.push_back(out);
    }
    return true;
}

bool ReadFloor(const std::string& bytes, Floor* floor)
{
    floor->triangles.clear();
    std::vector<Chunk> top = Chunks(bytes, 0, bytes.size());
    if (top.empty() || !top[0].form || top[0].tag != "FLOR")
    {
        return false;
    }
    std::vector<Chunk> versions = Chunks(bytes, top[0].body, top[0].end);
    if (versions.empty() || !versions[0].form)
    {
        return false;
    }
    std::vector<Chunk> parts = Chunks(bytes, versions[0].body, versions[0].end);
    const Chunk* vert = Find(parts, "VERT", false);
    const Chunk* tris = Find(parts, "TRIS", false);
    if (!vert || !tris)
    {
        return false;
    }
    // Version 0006 counts its points and triangles first; 0003-0005 don't.
    bool counted = versions[0].tag == "0006";
    size_t head = counted ? 4 : 0;
    if (vert->end - vert->body < head || tris->end - tris->body < head)
    {
        return false;
    }
    const size_t kTriangleBytes = 60;
    int32_t vertexCount = counted ? Int(bytes, vert->body) : int32_t((vert->end - vert->body) / 12);
    if (vertexCount < 0 || vert->body + head + size_t(vertexCount) * 12 > vert->end)
    {
        return false;
    }
    int32_t triangleCount = counted ? Int(bytes, tris->body) : int32_t((tris->end - tris->body) / kTriangleBytes);
    for (int32_t k = 0; k < triangleCount; ++k)
    {
        size_t at = tris->body + head + size_t(k) * kTriangleBytes;
        if (at + kTriangleBytes > tris->end)
        {
            break;
        }
        LayoutPoint p[3];
        bool ok = true;
        for (int c = 0; c < 3; ++c)
        {
            int32_t index = Int(bytes, at + size_t(c) * 4);
            if (index < 0 || index >= vertexCount)
            {
                ok = false;
                break;
            }
            size_t v = vert->body + head + size_t(index) * 12;
            p[c] = LayoutPoint{Float(bytes, v), Float(bytes, v + 4), Float(bytes, v + 8)};
        }
        if (ok)
        {
            floor->triangles.push_back(LayoutTriangle{p[0], p[1], p[2]});
        }
    }
    return true;
}

bool SegmentHitsTriangle(const LayoutPoint& p, const LayoutPoint& q, const LayoutTriangle& t)
{
    const float kEpsilon = 1e-7f;
    float dir[3] = {q.x - p.x, q.y - p.y, q.z - p.z};
    float e1[3] = {t.b.x - t.a.x, t.b.y - t.a.y, t.b.z - t.a.z};
    float e2[3] = {t.c.x - t.a.x, t.c.y - t.a.y, t.c.z - t.a.z};
    float h[3] = {dir[1] * e2[2] - dir[2] * e2[1], dir[2] * e2[0] - dir[0] * e2[2], dir[0] * e2[1] - dir[1] * e2[0]};
    float a = e1[0] * h[0] + e1[1] * h[1] + e1[2] * h[2];
    if (std::fabs(a) < kEpsilon)
    {
        return false;  // parallel to the triangle
    }
    float f = 1.0f / a;
    float s[3] = {p.x - t.a.x, p.y - t.a.y, p.z - t.a.z};
    float u = f * (s[0] * h[0] + s[1] * h[1] + s[2] * h[2]);
    if (u < 0.0f || u > 1.0f)
    {
        return false;
    }
    float qv[3] = {s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]};
    float v = f * (dir[0] * qv[0] + dir[1] * qv[1] + dir[2] * qv[2]);
    if (v < 0.0f || u + v > 1.0f)
    {
        return false;
    }
    float along = f * (e2[0] * qv[0] + e2[1] * qv[1] + e2[2] * qv[2]);
    return along >= 0.0f && along <= 1.0f;
}

}  // namespace common
