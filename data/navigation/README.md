# Navigation data (from your own client)

The zone servers will read the floors and path graphs of buildings, caves
and dungeons from here, so that NPCs can find their way through them
(pathfinding; not read yet). These are the client's own files: they are
not in the repository and must not be committed. Extract them from your
client into this folder:

    python3 -I tools/client/tre.py extract <client folder> '*.pob' data/navigation --archives tools/client/publish14_archives.txt
    python3 -I tools/client/tre.py extract <client folder> 'appearance/collision/*.flr' data/navigation --archives tools/client/publish14_archives.txt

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
