# MMOServer #

MMOServer is a server emulator for [Star Wars Galaxies][1], aiming at the
Pre-Combat Upgrade (pre-CU) experience. It was originally developed by the
SWG:ANH team. The servers are written in C++ with Lua scripting.

The project is being revived. Guides for running a server and getting
started are on the [wiki](https://github.com/swganh/mmoserver/wiki) (kept in
`docs/wiki`; `tools/wiki/publish.sh` publishes them). Reference:

- [docs/ROADMAP.md](docs/ROADMAP.md): where it stands and where it is going
- [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md): open bugs and what has been fixed
- [docs/TEST_PLAN.md](docs/TEST_PLAN.md): client tests, done and to do
- [docs/PUBLIC_TESTING.md](docs/PUBLIC_TESTING.md): for public testers: connecting, what to try, reporting bugs
- [docs/WINDOWS.md](docs/WINDOWS.md): the Windows development environment
- [docs/SCRIPTING.md](docs/SCRIPTING.md): the plan for scripts and content
- [docs/CODE_REVIEW_2026.md](docs/CODE_REVIEW_2026.md): the code review the
  revival started from

## Building on Linux ##

Linux is the primary platform. These steps are tested on Ubuntu 24.04 LTS and
26.04 LTS, and run in CI on every push.

### 1. Install the dependencies ###

Ubuntu 24.04:

    sudo apt install build-essential cmake ninja-build \
        libboost-all-dev libtbb-dev libmysqlcppconn-dev libsodium-dev liblua5.1-0-dev \
        libtolua++5.1-dev libnoise-dev libglm-dev libgtest-dev \
        libmysqlclient-dev zlib1g-dev

Ubuntu 26.04 no longer has `libtolua++5.1-dev`. Leave it out; the build
downloads tolua++ (checksum-verified) and compiles it itself:

    sudo apt install build-essential cmake ninja-build \
        libboost-all-dev libtbb-dev libmysqlcppconn-dev libsodium-dev liblua5.1-0-dev \
        libnoise-dev libglm-dev libgtest-dev \
        libmysqlclient-dev zlib1g-dev

The script engine needs Lua **5.1**; newer Lua versions do not work.

### 2. Build ###

    ./build_server.sh -t

This checks the prerequisites (and prints the `apt install` line for anything
missing), configures and builds with CMake presets, runs the unit tests (`-t`),
and stages `config/`, `script/` and `logs/` next to the servers in
`build/linux-debug/bin`. Run `./build_server.sh -h` for all options:

| Option | Effect |
|---|---|
| `-r` | Release build (`build/linux-release`, RelWithDebInfo) |
| `-c` | Delete the build directory first |
| `-t` | Run the unit tests |
| `--vcpkg` | Build the dependencies with vcpkg instead of using system packages |
| `--heightmaps LIST` | Download heightmaps: `tatooine,naboo` or `all` |

Existing files in `bin/config` are kept on rebuilds, so local settings such as
database credentials survive.

### Building with CMake directly ###

The script is a thin wrapper. Any of these work on their own:

    cmake -B build && cmake --build build && ctest --test-dir build

    cmake --workflow --preset linux-debug      # configure + build + test
    cmake --preset linux-release && cmake --build --preset linux-release

Presets: `linux-debug`, `linux-release`, `linux-vcpkg-debug`,
`linux-vcpkg-release`. Binaries end up in `<build dir>/bin`.

### Building with vcpkg ###

[vcpkg][2] builds every dependency from source, so it works on distributions
without the packages above and will be the route for Windows builds. Lua 5.1
and tolua++ are not in the vcpkg registry; they come from the overlay ports in
`tools/vcpkg/ports`.

    sudo apt install build-essential cmake ninja-build git curl zip unzip tar pkg-config libtirpc-dev \
        autoconf autoconf-archive automake libtool
    ./build_server.sh --vcpkg -t

This uses `$VCPKG_ROOT` if it is set, and otherwise clones vcpkg into
`build/vcpkg`. The first build compiles Boost, MySQL Connector/C++ and the
rest, which takes a while.

### Heightmaps ###

The zone servers read terrain from `heightmaps/<planet>.hmpw`. The files are
large (150 to 230 MB to download and about 470 MB unpacked, per planet), so
they are not downloaded by default:

    ./build_server.sh --heightmaps tatooine
    tools/heightmaps/download.sh tatooine naboo   # or on its own; no arguments = all

The archives come from the [v0.6.0 release][3] and are checked against
`tools/heightmaps/SHA256SUMS` before they are unpacked into `data/heightmaps`.

### Navigation data (optional) ###

Creatures can't see or shoot through buildings and a city's walls, and find
their way round them and through buildings' rooms, when the zone servers
have the buildings' layouts, their floors and the scenery's collision. These are your own client's files and
are never in the repository: extract them into `data/navigation`, list
which layout each building uses and the scenery's collision, as
`data/navigation/README.md` says (`tools/client/tre.py`,
`tools/client/building_layouts.py` and `tools/client/scenery.py`). Without
them the servers still run; only hills and dunes block sight.
`build_server.sh` links the folder next to the servers.

## Running ##

### 1. Set up the database ###

The servers use **MariaDB**, the supported database on Linux and Windows
(tested with 10.11 and 11.8). MySQL is not supported: the schema and
stored procedures rely on MariaDB's defaults (see `docs/ROADMAP.md`,
"Database"). Install it and create the databases:

    sudo apt install mariadb-server
    sudo ./mmoserverdb/setup.sh install

This imports the schema and game data, spawns the first set of harvestable
resources, removes the sample accounts, and creates a `swganh` database user with a random password. The connection
settings go into `mmoserverdb/local.cfg` (not in git) and into
`bin/config/general.cfg` of every build; later builds pick them up
automatically.

If game clients connect from other machines, pass the address they should
use: `--public-address 192.168.1.10`. To change it later without
reinstalling, run `sudo ./mmoserverdb/setup.sh set-address 192.168.1.10` and
restart the servers. To start over, add `--force` to `install`. That drops
the databases, including all accounts and characters.

After a `git pull`, bring an existing database up to date with
`sudo ./mmoserverdb/setup.sh update`: it reloads the stored procedures and
applies any new data changes from `mmoserverdb/migrations` (accounts and
characters are kept). Databases installed before resources were spawned by `install`
have none; run `sudo ./mmoserverdb/setup.sh spawn-resources` and restart the
zones.

Resources expire after 1 to 22 days. The zones replace expired ones with new
resources of the same type, at startup and every 10 minutes.

Create an account to log in with:

    sudo ./mmoserverdb/setup.sh add-account <name>

### 2. Start the servers ###

    ./server.sh start                    # tutorial and tatooine
    ./server.sh start tutorial naboo     # or pick the zones
    ./server.sh status
    ./server.sh stop

`start` launches the Connection, Chat, Login and Ping servers, then the
zones, each detached from the terminal and logging to
`build/linux-debug/bin/logs/<name>.out`. Zones other than tutorial need their
heightmap (`./build_server.sh --heightmaps tatooine`) and take a minute or
two to load. Add `-r` to run the release build.

For debugging, `debug` starts the same servers in a tmux session
(`sudo apt install tmux gdb`), one window per server showing its output live:

    ./server.sh debug                    # tutorial and tatooine
    ./server.sh debug -g tutorial        # each server under gdb

Switch windows with Ctrl-b n / Ctrl-b p (window 0 shows the status), detach
with Ctrl-b d and come back with `tmux attach -t mmoserver`. A server that
exits or crashes keeps its window open. With `-g`, a crash stops in gdb and
prints the backtrace, which is also saved in the server's log. Type `q` and
Enter in a server's window to quit it; `./server.sh stop` stops them all and
closes the session.

Game clients log in on UDP port 44990; the ConnectionServer uses 44991 and
the PingServer 44992. If the firewall is on (`sudo ufw status`), open them
for clients on other machines:

    sudo ufw allow 44990:44992/udp

Keep the internal ports (5000 and the zones' 50xx) closed to the outside;
the servers only use them among themselves.

### 3. Connect a client ###

Point the client's `login.cfg` at the server and log in with an account
created by `setup.sh add-account`:

    [ClientGame]
    loginServerAddress0=192.168.1.10
    loginServerPort0=44990

Staff (CSR) clients: the client's own admin switch in the same `.cfg`
(`[ClientGame]`, the `0fd345d9=true` line used with SWG emulator
clients) also shows object IDs in names, and the client refuses admin
commands without it ("No such mood or chat type: kill") even on a CSR
account. Keep it in staff clients' setup; testers' clients don't need it.

If the client gets no response, run `sudo tcpdump -ni any udp port 44990`
on the server while logging in. No packets means a network problem between
the machines; packets arriving with no reply usually means the firewall.

### 4. The web portal (optional) ###

`portal/` is a small web application for players and staff: players sign in
with their game account to change their password or email, or reset a
forgotten password; staff look up, create, ban and reset accounts, with
permissions set per role. It is separate from the servers and optional:

    sudo portal/install.sh check
    sudo portal/install.sh install --admin <your account>
    portal/install.sh run

See [portal/README.md](portal/README.md).

## Windows ##

Windows is supported for development: build, run and debug the servers with
Visual Studio 2022 or later against the database on a Linux machine. The
same vcpkg manifest builds the dependencies:

    .\build_server.ps1 -Test -Heightmaps tatooine
    .\server.ps1 start tutorial tatooine

Setting it up, connecting to the database and debugging:
[docs/WINDOWS.md](docs/WINDOWS.md).

  [1]: https://en.wikipedia.org/wiki/Star_Wars_Galaxies
  [2]: https://vcpkg.io
  [3]: https://github.com/swganh/mmoserver/releases/tag/v0.6.0
