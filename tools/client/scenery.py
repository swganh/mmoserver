#!/usr/bin/env python3
"""List the collision of a planet's scenery, from the client.

    python3 -I tools/client/scenery.py <client folder> [--archives LIST] [--planet NAME ...] [--out FOLDER]
    python3 -I tools/client/scenery.py --extracted <folder> [--planet NAME ...] [--out FOLDER]

The client places most of a city's walls, pillars, archways and other
structures itself, from its world snapshot (snapshot/<planet>.ws); the
server knows nothing of them, so without this creatures walk and shoot
through them (KNOWN_ISSUES #66). For each planet this reads the snapshot's
objects, each object's template (its appearanceFilename, following base
templates), the appearance's collision shape, and writes
<out>/scenery_<planet>.txt (default data/navigation, never in the
repository), which the zone servers read:

    # comment
    shape <index> <triangles>
    x y z x y z x y z            one line a triangle, in the object's coordinates
    object <id> <shape> x y z qx qy qz qw <template>

Objects whose appearance has no collision are left out. Buildings
(object/building/) are in, their outer walls from their portal layouts' first
cell: the servers have many of them already (and leave those out when they
read this), but not a city's filler blocks, banks, garages and the like.
--extracted reads files extracted from the client (tre.py extract) under
a folder instead of the archives.

The formats, as read from the Publish 14 client's files (IFF: FORM sizes
big-endian, data little-endian):
- snapshot: FORM WSNP / FORM 0001 / FORM NODS of FORM NODE / FORM 0000 /
  DATA (object id, parent id, template index, cell index (int32), the
  rotation w, x, y, z, the position x, y, z, a radius (floats)), with an
  object's contents as NODEs within it; then OTNL, the template names
  (a count, then NUL-terminated names).
- .apt: FORM APT  / FORM 0000 / NAME, the appearance it stands for.
- .lod (FORM DTLA), .msh (FORM MESH), .cmp (FORM CMPA): a FORM APPR / FORM
  0003 holding the bounding shape, then the collision shape. A .cmp's
  PARTs (an appearance under appearance/, then a 3 x 4 transform, row by
  row with the translation last in each) add theirs.
- shapes: FORM EXBX / 0001 / BOX (max x, y, z, min x, y, z); FORM CMSH /
  0000 / IDTL / 0000 / VERT (x, y, z), INDX (int32, three a triangle);
  FORM XCYL / 0000 / CYLN (base x, y, z, radius, height); FORM CMPT, DTAL
  and CPST group shapes; EXSP (a sphere, on a few small items) and NULL
  add nothing.
"""

import math
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tre  # noqa: E402

PLANETS = ["corellia", "dantooine", "dathomir", "endor", "lok", "naboo", "rori", "talus", "tatooine",
           "yavin4"]


def chunks(d, begin, end):
    """(tag, form type or None, body start, end) for the chunks in d[begin:end]."""
    o = begin
    while o + 8 <= end:
        size = struct.unpack(">I", d[o + 4:o + 8])[0]
        nxt = o + 8 + size
        if nxt > end:
            return
        if d[o:o + 4] == b"FORM":
            yield "FORM", d[o + 8:o + 12].decode("latin1"), o + 12, nxt
        else:
            yield d[o:o + 4].decode("latin1"), None, o + 8, nxt
        o = nxt


def box_triangles(hi, lo):
    v = [((hi if i & 1 else lo)[0], (hi if i & 2 else lo)[1], (hi if i & 4 else lo)[2]) for i in range(8)]
    faces = [(0, 1, 3, 2), (4, 5, 7, 6), (0, 1, 5, 4), (2, 3, 7, 6), (0, 2, 6, 4), (1, 3, 7, 5)]
    out = []
    for a, b, c, e in faces:
        out.append((v[a], v[b], v[c]))
        out.append((v[a], v[c], v[e]))
    return out


def cylinder_triangles(base, radius, height, sides=8):
    ring = [(base[0] + radius * math.cos(2 * math.pi * k / sides), base[2] + radius * math.sin(2 * math.pi * k / sides))
            for k in range(sides)]
    lo, hi = base[1], base[1] + height
    out = []
    for k in range(sides):
        (x1, z1), (x2, z2) = ring[k], ring[(k + 1) % sides]
        out.append(((x1, lo, z1), (x2, lo, z2), (x2, hi, z2)))
        out.append(((x1, lo, z1), (x2, hi, z2), (x1, hi, z1)))
        out.append(((base[0], hi, base[2]), (x1, hi, z1), (x2, hi, z2)))
        out.append(((base[0], lo, base[2]), (x2, lo, z2), (x1, lo, z1)))
    return out


def shape_triangles(d, tag, sub, body, end, depth=0):
    """The triangles of a collision shape (a FORM at body..end)."""
    if depth > 16 or tag != "FORM":
        return []
    if sub == "IDTL":
        out = []
        for _, v, vb, ve in chunks(d, body, end):
            parts = {t: (b, e) for t, _, b, e in chunks(d, vb, ve)}
            if "VERT" not in parts or "INDX" not in parts:
                continue
            vb2, ve2 = parts["VERT"]
            ib, ie = parts["INDX"]
            verts = [struct.unpack("<3f", d[vb2 + 12 * k:vb2 + 12 * k + 12]) for k in range((ve2 - vb2) // 12)]
            index = struct.unpack("<%di" % ((ie - ib) // 4), d[ib:ib + (ie - ib) // 4 * 4])
            for k in range(0, len(index) - 2, 3):
                if all(0 <= index[k + m] < len(verts) for m in range(3)):
                    out.append((verts[index[k]], verts[index[k + 1]], verts[index[k + 2]]))
        return out
    if sub == "EXBX":
        for _, _, vb, ve in chunks(d, body, end):
            for t, _, b, e in chunks(d, vb, ve):
                if t == "BOX " and e - b >= 24:
                    f = struct.unpack("<6f", d[b:b + 24])
                    return box_triangles(f[0:3], f[3:6])
        return []
    if sub == "XCYL":
        for _, _, vb, ve in chunks(d, body, end):
            for t, _, b, e in chunks(d, vb, ve):
                if t == "CYLN" and e - b >= 20:
                    f = struct.unpack("<5f", d[b:b + 20])
                    return cylinder_triangles(f[0:3], f[3], f[4])
        return []
    if sub in ("CMSH", "CMPT", "DTAL", "CPST") or sub.isdigit():
        out = []
        for t, s, b, e in chunks(d, body, end):
            out += shape_triangles(d, t, s, b, e, depth + 1)
        return out
    return []  # EXSP, NULL and anything else: nothing


def transform(points, m):
    """Points through a 3 x 4 row-major transform."""
    return tuple((m[0] * x + m[1] * y + m[2] * z + m[3], m[4] * x + m[5] * y + m[6] * z + m[7],
                  m[8] * x + m[9] * y + m[10] * z + m[11]) for x, y, z in points)


def appearance_triangles(name, read, depth=0, cache=None):
    """The collision triangles of an appearance (.apt, .lod, .msh, .cmp)."""
    cache = {} if cache is None else cache
    if name in cache:
        return cache[name]
    cache[name] = []
    if depth > 8:
        return []
    try:
        d = read(name)
    except KeyError:
        return []
    top = next(chunks(d, 0, len(d)), None)
    if not top or top[0] != "FORM":
        return []
    out = []
    version = next(chunks(d, top[2], top[3]), None)
    if top[1] == "APT ":
        if version:
            for t, _, b, e in chunks(d, version[2], version[3]):
                if t == "NAME":
                    out = appearance_triangles(d[b:e].split(b"\0")[0].decode("latin1"), read, depth + 1, cache)
    elif top[1] in ("DTLA", "MESH", "CMPA") and version:
        for t, s, b, e in chunks(d, version[2], version[3]):
            if t == "FORM" and s == "APPR":
                appr = next(chunks(d, b, e), None)
                if appr:
                    shapes = [c for c in chunks(d, appr[2], appr[3]) if c[0] == "FORM"]
                    if len(shapes) > 1:
                        out += shape_triangles(d, *shapes[1])
            elif t == "PART":
                z = d.index(b"\0", b)
                part = "appearance/" + d[b:z].decode("latin1")
                m = struct.unpack("<12f", d[z + 1:z + 49]) if z + 49 <= e else (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0)
                out += [transform(tri, m) for tri in appearance_triangles(part, read, depth + 1, cache)]
    cache[name] = out
    return out


def pob_triangles(name, read):
    """The outer walls of a portal layout (.pob): its first cell's (r0's)
    collision. See data/navigation/README.md and src/Common/PortalLayout.h
    for the format."""
    try:
        d = read(name)
    except KeyError:
        return []
    top = next(chunks(d, 0, len(d)), None)
    if not top or top[1] != "PRTO":
        return []
    version = next(chunks(d, top[2], top[3]), None)
    for t, s, b, e in chunks(d, version[2], version[3]) if version else []:
        if t == "FORM" and s == "CELS":
            cell = next(chunks(d, b, e), None)
            if not cell:
                return []
            cell_version = next(chunks(d, cell[2], cell[3]), None)
            out = []
            for t2, s2, b2, e2 in chunks(d, cell_version[2], cell_version[3]) if cell_version else []:
                if t2 == "FORM" and s2 != "PRTL":
                    out += shape_triangles(d, t2, s2, b2, e2)
            return out
    return []


def template_property(name, key, read, seen=None):
    """A template's string property `key`, following its base templates."""
    key = key.encode() + b"\0"
    seen = seen or set()
    while name and name not in seen:
        seen.add(name)
        try:
            data = read(name)
        except KeyError:
            return None
        at = data.find(key)
        if at >= 0 and at + len(key) < len(data) and data[at + len(key)] == 1:
            end = data.find(b"\0", at + len(key) + 1)
            return data[at + len(key) + 1:end].decode("latin1") or None
        derv = data.find(b"DERV")
        name = None
        if derv >= 0:
            x = data.find(b"XXXX", derv)
            if x >= 0:
                end = data.find(b"\0", x + 8)
                name = data[x + 8:end].decode("latin1") or None
    return None


def template_appearance(name, read):
    """A template's appearanceFilename, following its base templates."""
    return template_property(name, "appearanceFilename", read)


def snapshot_objects(d):
    """The snapshot's outdoor objects (not in a cell): (id, template, w, x, y, z rotation, position)."""
    top = next(chunks(d, 0, len(d)))
    version = next(chunks(d, top[2], top[3]))
    names, nodes = [], None
    for t, s, b, e in chunks(d, version[2], version[3]):
        if t == "OTNL":
            count = struct.unpack("<I", d[b:b + 4])[0]
            at = b + 4
            for _ in range(count):
                z = d.index(b"\0", at)
                names.append(d[at:z].decode("latin1"))
                at = z + 1
        elif t == "FORM" and s == "NODS":
            nodes = (b, e)
    out = []
    if nodes:
        for t, s, b, e in chunks(d, *nodes):
            if t != "FORM" or s != "NODE":
                continue
            version = next(chunks(d, b, e), None)
            for t2, _, b2, e2 in chunks(d, version[2], version[3]) if version else []:
                if t2 == "DATA" and e2 - b2 >= 44:
                    oid, parent, index, cell = struct.unpack("<4i", d[b2:b2 + 16])
                    rot = struct.unpack("<4f", d[b2 + 16:b2 + 32])
                    pos = struct.unpack("<3f", d[b2 + 32:b2 + 44])
                    if parent == 0 and cell == 0 and 0 <= index < len(names):
                        out.append((oid, names[index], rot, pos))
                    break
    return out


def scenery(planet, read):
    """(shapes, objects) for a planet: shapes a list of triangle lists, objects
    (id, shape index, position, rotation x, y, z, w, template)."""
    d = read("snapshot/%s.ws" % planet)
    shape_of = {}  # template -> shape index (or None)
    shapes, objects, cache = [], [], {}
    for oid, template, (w, x, y, z), pos in snapshot_objects(d):
        if template not in shape_of:
            # A building's outer walls from its portal layout (the servers
            # read the layouts of the buildings they have; many a city's
            # buildings, its filler blocks, banks and garages, they don't,
            # and leave those to this); anything else's from its appearance.
            tris = []
            if template.startswith("object/building/"):
                layout = template_property(template, "portalLayoutFilename", read)
                tris = pob_triangles(layout, read) if layout else []
            if not tris:
                appearance = template_appearance(template, read)
                tris = appearance_triangles(appearance, read, cache=cache) if appearance else []
            shape_of[template] = len(shapes) if tris else None
            if tris:
                shapes.append(tris)
        if shape_of[template] is not None:
            objects.append((oid, shape_of[template], pos, (x, y, z, w), template))
    return shapes, objects


def write(path, planet, shapes, objects):
    with open(path, "w") as f:
        f.write("# The scenery's collision on %s, from the client (tools/client/scenery.py)\n" % planet)
        for i, tris in enumerate(shapes):
            f.write("shape %d %d\n" % (i, len(tris)))
            for tri in tris:
                f.write(" ".join("%.3f" % c for p in tri for c in p) + "\n")
        for oid, shape, pos, rot, template in objects:
            f.write("object %d %d %.3f %.3f %.3f %.6f %.6f %.6f %.6f %s\n" % ((oid, shape) + tuple(pos) + tuple(rot)
                                                                            + (template,)))


def main(argv):
    argv, archives = tre.split_archives_option(argv)

    def option(name, many=False):
        nonlocal argv
        values = []
        while name in argv:
            i = argv.index(name)
            if i + 1 >= len(argv):
                raise SystemExit("%s needs a value" % name)
            values.append(argv[i + 1])
            argv = argv[:i] + argv[i + 2:]
        return values if many else (values[-1] if values else None)

    out = option("--out") or os.path.join("data", "navigation")
    planets = option("--planet", many=True) or PLANETS
    extracted = option("--extracted")
    if extracted:
        root = os.path.abspath(extracted)

        def read(name):
            path = os.path.abspath(os.path.join(root, name))
            if not path.startswith(root + os.sep) or not os.path.isfile(path):
                raise KeyError(name)
            with open(path, "rb") as f:
                return f.read()
    elif len(argv) == 1:
        client = tre.Client(argv[0], archives)

        def read(name):
            if name not in client.files:
                raise KeyError(name)
            return client.read(name)
    else:
        print(__doc__)
        return 2
    os.makedirs(out, exist_ok=True)
    for planet in planets:
        try:
            shapes, objects = scenery(planet, read)
        except KeyError:
            print("%s: no snapshot" % planet)
            continue
        path = os.path.join(out, "scenery_%s.txt" % planet)
        write(path, planet, shapes, objects)
        print("%s: %d objects with collision, %d shapes -> %s" % (planet, len(objects), len(shapes), path))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
