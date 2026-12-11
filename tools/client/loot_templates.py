#!/usr/bin/env python3
"""Lists the client's loot object templates with their name and description
keys, for the loot migrations (tools/reference/loot_sql.py).

    python3 tools/client/loot_templates.py <folder with object/tangible/loot/...>

Reads each shared_*.iff (an object template: its SHOT form holds
"objectName" and "detailedDescription", each a string file and a key) and
prints one line a template: path<TAB>name file<TAB>name key<TAB>detail
file<TAB>detail key. Client data stays out of the repository; this reads an
extracted folder (tools/client/tre.py extract ... object/tangible/loot/).
"""

import os
import re
import sys


def keys(data):
    """The objectName and detailedDescription string ids of a template."""
    found = {}
    for field in (b"objectName", b"detailedDescription"):
        i = data.find(field + b"\x00")
        if i < 0:
            continue
        rest = data[i + len(field) + 1:]
        # A string id: a flag byte, then file and key as C strings.
        parts = re.findall(rb"[a-z0-9_/]{2,}", rest[:200])
        if len(parts) >= 2:
            found[field.decode()] = (parts[0].decode(), parts[1].decode())
    return found


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    root = sys.argv[1]
    for dirpath, _, files in os.walk(root):
        for name in sorted(files):
            if not (name.startswith("shared_") and name.endswith(".iff")):
                continue
            path = os.path.join(dirpath, name)
            rel = path[path.index("object/"):] if "object/" in path else os.path.relpath(path, root)
            found = keys(open(path, "rb").read())
            n = found.get("objectName", ("", ""))
            d = found.get("detailedDescription", ("", ""))
            print("\t".join((rel.replace(os.sep, "/"), n[0], n[1], d[0], d[1])))


if __name__ == "__main__":
    main()
