#!/usr/bin/env python3
"""List which portal layout (.pob) each building template uses, from the client.

    python3 -I tools/client/building_layouts.py <client folder> [--archives LIST] [--out FILE]

The zone servers read the buildings' collision from their layouts
(data/navigation, KNOWN_ISSUES #66). The server knows a building by its
object template (object/building/.../shared_<name>.iff); the template
names its layout in its portalLayoutFilename. This reads every
object/building template in the client's archives, following each
template's base templates (DERV) for one it inherits, and writes one line
per template that has a layout:

    object/building/tatooine/shared_cantina_tatooine.iff<TAB>appearance/thm_tato_cantina.pob

to --out (default data/navigation/building_layouts.txt), which the
servers read. Nothing from the client is stored in the repository:
data/navigation is not committed.

A template property, as read from the client's files: the property's name,
NUL, then a byte saying whether this template sets it (0: no, the base
template's holds); a string property set here follows as its text, NUL.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tre  # noqa: E402

PROPERTY = b"portalLayoutFilename\0"


def own_layout(data):
    """The layout this template sets itself: a name, "" for one set empty,
    or None when it leaves it to its base template."""
    at = data.find(PROPERTY)
    if at < 0:
        return None
    at += len(PROPERTY)
    if at >= len(data) or data[at] != 1:
        return None
    end = data.find(b"\0", at + 1)
    if end < 0:
        return None
    return data[at + 1:end].decode("latin1")


def base_template(data):
    """The template this one derives from (its first DERV), or None."""
    at = data.find(b"DERV")
    if at < 0:
        return None
    # FORM DERV / XXXX <size> <name> NUL
    at = data.find(b"XXXX", at)
    if at < 0 or at + 8 > len(data):
        return None
    start = at + 8
    end = data.find(b"\0", start)
    if end < 0:
        return None
    name = data[start:end].decode("latin1")
    return name or None


def layout_of(name, read, seen=None):
    """The layout template `name` uses, following its base templates."""
    seen = seen or set()
    while name and name not in seen:
        seen.add(name)
        try:
            data = read(name)
        except KeyError:
            return None
        own = own_layout(data)
        if own is not None:
            return own or None
        name = base_template(data)
    return None


def layouts(names, read):
    """{template: layout} for each template name that has a layout."""
    out = {}
    for name in names:
        layout = layout_of(name, read)
        if layout:
            out[name] = layout
    return out


def main(argv):
    argv, archives = tre.split_archives_option(argv)
    out_path = os.path.join("data", "navigation", "building_layouts.txt")
    if "--out" in argv:
        i = argv.index("--out")
        if i + 1 >= len(argv):
            raise SystemExit("--out needs a file")
        out_path = argv[i + 1]
        argv = argv[:i] + argv[i + 2:]
    if len(argv) != 1:
        print(__doc__)
        return 2
    client = tre.Client(argv[0], archives)
    found = layouts(client.names("object/building/*.iff"), client.read)
    os.makedirs(os.path.dirname(out_path) or ".", exist_ok=True)
    with open(out_path, "w") as f:
        f.write("# Building templates and their portal layouts, from the client"
                " (tools/client/building_layouts.py)\n")
        for name in sorted(found):
            f.write("%s\t%s\n" % (name, found[name]))
    print("%d building templates with a layout -> %s" % (len(found), out_path))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
