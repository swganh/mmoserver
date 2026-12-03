#!/usr/bin/env python3
"""Print the heightmap's ground height and water bit around a spot.

The zone's heightmaps (data/heightmaps/<planet>.hmpw, docs/KNOWN_ISSUES.md #59)
are 15361 x 15361 16-bit values, a metre apart, north row first; the low 15
bits are the height in tenths of a metre, the top bit (0x8000) marks water.
This shows what the server believes about a place, e.g. a lair or creature
seen in water:

    python3 tools/heightmaps/water_map.py data/heightmaps/naboo.hmpw 4929 -6214

prints the spot's height and water bit, then a map 60 m across (north up,
2 m a character): '~' water, '.' land, '@' the spot.
"""
import struct
import sys

SIZE = 15361


def round_coord(c):
    # As the zone's Heightmap::round_coord: halves away from zero.
    return int(c + 0.5) if c >= 0 else int(c - 0.5)


def read(f, x, z):
    xt = round_coord(x) + SIZE // 2
    zt = SIZE // 2 - round_coord(z)
    if not (0 <= xt < SIZE and 0 <= zt < SIZE):
        return None
    f.seek((zt * SIZE + xt) * 2)
    (raw,) = struct.unpack("<H", f.read(2))
    return (raw & 0x7FFF) / 10.0, bool(raw & 0x8000)


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    path, x, z = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
    radius, step = 30, 2
    with open(path, "rb") as f:
        spot = read(f, x, z)
        if spot is None:
            sys.exit("outside the map")
        print("%s at %.0f, %.0f: ground %.1f, %s" % (path, x, z, spot[0], "WATER" if spot[1] else "land"))
        lows = []
        for dz in range(radius, -radius - 1, -step):
            row = ""
            for dx in range(-radius, radius + 1, step):
                if dx == 0 and dz == 0:
                    row += "@"
                    continue
                value = read(f, x + dx, z + dz)
                row += " " if value is None else ("~" if value[1] else ".")
                if value:
                    lows.append(value[0])
            print(row)
        print("ground from %.1f to %.1f" % (min(lows), max(lows)))


if __name__ == "__main__":
    main()
