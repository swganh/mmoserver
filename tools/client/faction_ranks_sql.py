#!/usr/bin/env python3
"""Writes the faction ranks migration from the client's rank table.

    python3 -I tools/client/faction_ranks_sql.py <datatables/faction/rank.iff> \
        > mmoserverdb/migrations/099_faction_ranks.sql

The client's datatables/faction/rank.iff (Publish 14): each rank's index
(the rank byte the client shows), its name key (string/en/faction_recruiter
.stf), the faction standing a promotion to it costs over the faction's
minimum, and the delegate ratios (for giving faction points to another
player). The table is the server's to tune: a server changes a cost with an
UPDATE (docs/FACTIONS.md).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datatable  # noqa: E402


def main():
    columns, rows = datatable.read(sys.argv[1])
    expected = ["INDEX", "NAME", "COST", "DELEGATE_RATIO_FROM", "DELEGATE_RATIO_TO"]
    if columns != expected:
        sys.exit("unexpected columns %s" % columns)
    out = sys.stdout
    out.write("-- The civil war's ranks (docs/FACTIONS.md), from the client's\n"
              "-- datatables/faction/rank.iff (Publish 14): %d ranks. rank is the rank\n"
              "-- byte the client shows; name the key in string/en/faction_recruiter.stf;\n"
              "-- cost the faction standing a promotion to it needs over the faction's\n"
              "-- minimum; the delegate ratios are for giving faction points to another\n"
              "-- player. The server's to tune: change a cost with an UPDATE.\n"
              "-- Written by tools/client/faction_ranks_sql.py; edit that, not this.\n\n" % len(rows))
    out.write("CREATE TABLE IF NOT EXISTS swganh.faction_ranks (\n"
              "  `rank` tinyint(3) unsigned NOT NULL,\n"
              "  name varchar(64) NOT NULL,\n"
              "  cost int(10) unsigned NOT NULL,\n"
              "  delegate_ratio_from int(10) unsigned NOT NULL,\n"
              "  delegate_ratio_to int(10) unsigned NOT NULL,\n"
              "  PRIMARY KEY (`rank`)\n"
              ") ENGINE=InnoDB DEFAULT CHARSET=utf8;\n\n")
    out.write("INSERT IGNORE INTO swganh.faction_ranks (`rank`, name, cost, delegate_ratio_from, delegate_ratio_to) VALUES\n")
    out.write(",\n".join("  (%d, '%s', %d, %d, %d)" % (int(r[0]), r[1], int(r[2]), int(r[3]), int(r[4])) for r in rows))
    out.write(";\n")


if __name__ == "__main__":
    main()
