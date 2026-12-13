#!/usr/bin/env python3
"""Tests for scenery.py on client files built here.

    python3 -I tools/client/test_scenery.py
"""

import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import scenery  # noqa: E402


def chunk(tag, body):
    return tag.encode() + struct.pack(">I", len(body)) + body


def form(kind, body):
    return b"FORM" + struct.pack(">I", len(body) + 4) + kind.encode() + body


def floats(*fs):
    return struct.pack("<%df" % len(fs), *fs)


def box(hi, lo):
    return form("EXBX", form("0001", form("EXSP", form("0001", chunk("SPHR", floats(0, 0, 0, 9))))
                               + chunk("BOX ", floats(*(hi + lo)))))


def lod(collision):
    """A .lod whose collision shape is `collision` (after its bounding box)."""
    appr = form("APPR", form("0003", box((9, 9, 9), (-9, -9, -9)) + collision + form("HPTS", b"")))
    return form("DTLA", form("0007", appr))


def apt(target):
    return form("APT ", form("0000", chunk("NAME", target.encode() + b"\0")))


def template(appearance, base=None):
    out = b""
    if base:
        name = base.encode() + b"\0"
        out += b"FORM\0\0\0\0DERVXXXX" + struct.pack(">I", len(name)) + name
    if appearance is None:
        out += b"XXXX\0\0\0\0appearanceFilename\0\0"
    else:
        out += b"XXXX\0\0\0\0appearanceFilename\0\x01" + appearance.encode() + b"\0"
    return out


def node(oid, index, rot, pos, parent=0, cell=0, children=b""):
    data = struct.pack("<4i", oid, parent, index, cell) + floats(*rot) + floats(*pos) + floats(32.0)
    return form("NODE", form("0000", chunk("DATA", data) + children))


def snapshot(nodes, names):
    otnl = struct.pack("<I", len(names)) + b"".join(n.encode() + b"\0" for n in names)
    return form("WSNP", form("0001", form("NODS", b"".join(nodes)) + chunk("OTNL", otnl)))


class SceneryTest(unittest.TestCase):
    def setUp(self):
        names = ["object/static/structure/shared_wall.iff", "object/building/shared_house.iff",
                 "object/static/structure/shared_lamp.iff", "object/static/structure/shared_pillar.iff"]
        nodes = [
            node(1, 0, (1, 0, 0, 0), (10, 0, 20)),
            node(2, 1, (1, 0, 0, 0), (50, 0, 50)),        # a building: the servers' own
            node(3, 2, (1, 0, 0, 0), (0, 0, 0)),          # no collision
            node(4, 3, (0, 0, 1, 0), (-5, 1, 5)),         # a pillar, turned round
            node(5, 0, (1, 0, 0, 0), (1, 1, 1), parent=1, cell=1),  # inside a cell: left out
        ]
        self.files = {
            "snapshot/tatooine.ws": snapshot(nodes, names),
            "object/static/structure/shared_wall.iff": template(None, "object/static/structure/shared_wall_base.iff"),
            "object/static/structure/shared_wall_base.iff": template("appearance/wall.apt"),
            "object/static/structure/shared_lamp.iff": template("appearance/lamp.apt"),
            "object/static/structure/shared_pillar.iff": template("appearance/pillar.apt"),
            "appearance/wall.apt": apt("appearance/lod/wall.lod"),
            "appearance/lod/wall.lod": lod(box((0, 4, 4), (-0.5, 0, -4))),
            "appearance/lamp.apt": apt("appearance/lod/lamp.lod"),
            "appearance/lod/lamp.lod": lod(form("NULL", b"")),
            "appearance/pillar.apt": apt("appearance/lod/pillar.lod"),
            "appearance/lod/pillar.lod": lod(form("XCYL", form("0000", chunk("CYLN", floats(0, 0, 0, 0.5, 5))))),
        }

    def read(self, name):
        return self.files[name]

    def test_objects_with_collision_and_their_shapes(self):
        shapes, objects = scenery.scenery("tatooine", self.read)
        self.assertEqual([1, 4], [o[0] for o in objects])  # the building has no layout or appearance here
        wall, pillar = objects
        self.assertEqual(12, len(shapes[wall[1]]))            # a box
        self.assertEqual(32, len(shapes[pillar[1]]))          # an 8-sided column
        self.assertEqual((10.0, 0.0, 20.0), wall[2])
        # The snapshot's rotation (w, x, y, z), written x, y, z, w.
        self.assertEqual((0.0, 1.0, 0.0, 0.0), pillar[3])

    def test_a_building_s_walls_come_from_its_layout(self):
        # The house: a portal layout whose first cell has a box for walls.
        cell = form("CELL", form("0005", chunk("DATA", struct.pack("<i", 1) + b"\0r0\0x\0\0")
                                       + form("CMSH", form("0000", form("IDTL", form("0000",
                                           chunk("VERT", floats(0, 0, 0, 4, 0, 0, 4, 3, 0))
                                           + chunk("INDX", struct.pack("<3i", 0, 1, 2))))))))
        self.files["appearance/house.pob"] = form("PRTO", form("0003", chunk("DATA", struct.pack("<2i", 0, 1))
                                                                 + form("PRTS", b"") + form("CELS", cell)))
        self.files["object/building/shared_house.iff"] = (
            b"XXXX\0\0\0\0portalLayoutFilename\0\x01appearance/house.pob\0")
        shapes, objects = scenery.scenery("tatooine", self.read)
        self.assertEqual([1, 2, 4], [o[0] for o in objects])
        self.assertEqual(1, len(shapes[objects[1][1]]))

    def test_the_shape_is_the_collision_not_the_bounds(self):
        shapes, objects = scenery.scenery("tatooine", self.read)
        xs = [p[0] for tri in shapes[objects[0][1]] for p in tri]
        self.assertEqual((-0.5, 0.0), (min(xs), max(xs)))     # the wall, not the 18 m bounding box

    def test_a_component_s_parts_are_moved_by_their_transforms(self):
        part = struct.pack("<12f", 1, 0, 0, 100, 0, 1, 0, 0, 0, 0, 1, 0)
        self.files["appearance/lod/wall.lod"] = form("CMPA", form("0005",
            form("APPR", form("0003", box((1, 1, 1), (-1, -1, -1)) + form("NULL", b"")))
            + chunk("PART", b"lod/brick.lod\0" + part)))
        self.files["appearance/lod/brick.lod"] = lod(box((1, 1, 1), (0, 0, 0)))
        shapes, objects = scenery.scenery("tatooine", self.read)
        xs = [p[0] for tri in shapes[objects[0][1]] for p in tri]
        self.assertEqual((100.0, 101.0), (min(xs), max(xs)))

    def test_it_writes_a_file_the_server_reads(self):
        shapes, objects = scenery.scenery("tatooine", self.read)
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "scenery_tatooine.txt")
            scenery.write(path, "tatooine", shapes, objects)
            lines = open(path).read().splitlines()
        self.assertTrue(lines[0].startswith("#"))
        self.assertIn("shape 0 12", lines)
        self.assertTrue(any(line.startswith("object 1 0 10.000 0.000 20.000 0.000000 0.000000 0.000000 1.000000 ")
                            for line in lines))


if __name__ == "__main__":
    unittest.main()
