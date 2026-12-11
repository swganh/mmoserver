#!/usr/bin/env python3
"""Tests for building_layouts.py on templates built here.

    python3 -I tools/client/test_building_layouts.py
"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import building_layouts  # noqa: E402


def template(base=None, layout=None):
    """A template's bytes, as far as the tool reads them: its base (DERV)
    and its portalLayoutFilename, set here (layout) or not (None)."""
    out = b"FORM\0\0\0\0SBOT"
    if base:
        name = base.encode() + b"\0"
        out += b"FORM\0\0\0\0DERVXXXX" + len(name).to_bytes(4, "big") + name
    out += b"XXXX\0\0\0\0objectName\0\0"
    if layout is None:
        out += b"XXXX\0\0\0\0portalLayoutFilename\0\0"
    else:
        out += b"XXXX\0\0\0\0portalLayoutFilename\0\x01" + layout.encode() + b"\0"
    out += b"XXXX\0\0\0\0clientDataFile\0\0"
    return out


class BuildingLayoutsTest(unittest.TestCase):
    def setUp(self):
        self.files = {
            "object/building/base/shared_base_building.iff": template(),
            "object/building/base/shared_base_cantina.iff":
                template("object/building/base/shared_base_building.iff", "appearance/thm_all_cantina.pob"),
            "object/building/tatooine/shared_cantina_tatooine.iff":
                template("object/building/base/shared_base_cantina.iff", "appearance/thm_tato_cantina.pob"),
            "object/building/tatooine/shared_cantina_inherits.iff":
                template("object/building/base/shared_base_cantina.iff"),
            "object/building/tatooine/shared_wall.iff":
                template("object/building/base/shared_base_building.iff"),
            "object/building/tatooine/shared_set_empty.iff":
                template("object/building/base/shared_base_cantina.iff", ""),
            "object/building/tatooine/shared_missing_base.iff": template("object/building/base/shared_gone.iff"),
            "object/building/tatooine/shared_loop.iff": template("object/building/tatooine/shared_loop.iff"),
        }

    def layouts(self):
        return building_layouts.layouts(sorted(self.files), lambda n: self.files[n])

    def test_a_template_s_own_layout(self):
        self.assertEqual("appearance/thm_tato_cantina.pob",
                         self.layouts()["object/building/tatooine/shared_cantina_tatooine.iff"])

    def test_a_layout_inherited_from_the_base(self):
        self.assertEqual("appearance/thm_all_cantina.pob",
                         self.layouts()["object/building/tatooine/shared_cantina_inherits.iff"])

    def test_no_layout_anywhere_is_left_out(self):
        found = self.layouts()
        for name in ("object/building/tatooine/shared_wall.iff",
                     "object/building/base/shared_base_building.iff",
                     "object/building/tatooine/shared_set_empty.iff",
                     "object/building/tatooine/shared_missing_base.iff",
                     "object/building/tatooine/shared_loop.iff"):
            self.assertNotIn(name, found)

    def test_a_real_client_template_without_a_layout(self):
        # The basic camp's POI template (Publish 14) sets no layout and
        # derives from the base POI building.
        data = (b"FORM\x00\x00\x00\xa0SBOTFORM\x00\x00\x00BDERVXXXX\x00\x00\x006"
                b"object/building/poi/base/shared_base_poi_building.iff\x00"
                b"XXXX\x00\x00\x00\x17portalLayoutFilename\x00\x00")
        self.assertIsNone(building_layouts.own_layout(data))
        self.assertEqual("object/building/poi/base/shared_base_poi_building.iff",
                         building_layouts.base_template(data))


if __name__ == "__main__":
    unittest.main()
