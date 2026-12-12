# Navigation data (from your own client)

The zone servers read the buildings' collision from here, so that creatures
can't see or shoot through walls (KNOWN_ISSUES #66; their outer walls now),
and will read the floors and path graphs of buildings, caves and dungeons so
that NPCs can find their way through them (pathfinding; not read yet). These are the client's own files: they are
not in the repository and must not be committed. Extract them from your
client into this folder:

    python3 -I tools/client/tre.py extract <client folder> '*.pob' data/navigation --archives tools/client/publish14_archives.txt
    python3 -I tools/client/tre.py extract <client folder> 'appearance/collision/*.flr' data/navigation --archives tools/client/publish14_archives.txt

Then list which layout each building template uses (the servers read this
file, `building_layouts.txt`, from here):

    python3 -I tools/client/building_layouts.py <client folder> --archives tools/client/publish14_archives.txt

And the scenery: the walls, pillars, archways and the like the client places
itself from its world snapshot, which the servers have no objects for. This
reads each planet's snapshot, the objects' templates and their appearances'
collision, and writes `scenery_<planet>.txt` here (one for each planet; the
zone reads its own):

    python3 -I tools/client/scenery.py <client folder> --archives tools/client/publish14_archives.txt

`build_server.sh` links this folder next to the servers as `navigation/`.
Without `building_layouts.txt`, buildings don't block line of sight; without
a planet's `scenery_<planet>.txt`, its scenery doesn't.

`tre.py` keeps the paths inside the archives, so this folder ends up with
`appearance/*.pob` and `appearance/collision/*.flr`. With a tool such as
SIE instead, keep the same paths.

What the files are:

- `.pob` (portal object, one per building or cave): its cells (rooms),
  the portals (doorways) between them, each cell's collision mesh and the
  building's path graph between its doorways. Each cell names its floor.
- `.flr` (floor, one per cell): the floor's triangles and the cell's own
  path graph.

The open world needs nothing from here: the heightmaps
(`data/heightmaps`) give the ground and the water.
