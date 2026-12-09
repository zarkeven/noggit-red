# Live Session (real-time multi-user editing)

Several editors work on the same map at once through **noggit-server**, a separate
executable. There are two ways to run it:

- **Peer to peer:** an editor picks *Live Session > Host session (peer to peer)...*. Noggit
  starts `noggit-server` on that PC in its own command prompt window, joins it, and uploads
  its map.
- **VPS mode:** you run `noggit-server` yourself on a VPS or any always-on machine.

Either way, everyone else uses *Join server...*. Every edit shows up for everyone
while it is being made. When anyone saves, the server stores the saved files and every other
editor's project folder gets them too. The server keeps its own copy of each map, so people
can join at any time, even when nobody else is online.

## Peer to peer: hosting from Noggit

*Live Session > Host session (peer to peer)...* asks for a port, a session password and your name. It then:

1. starts `Server/noggit-server.exe` from Noggit's folder in a new command prompt window, titled
   *Noggit Live Session server - port N*;
2. passes the password through the environment, so it never appears on the command line;
3. gives the server a fresh store in the temp folder, because your map files are the
   session's starting point;
4. joins it on 127.0.0.1 as soon as it listens, and uploads your map folder and unsaved edits
   without asking.

The server window lists the addresses others can use: this PC's LAN/VPN IPs. Over the
internet, forward the TCP port on your router or use a VPN such as Tailscale or ZeroTier. The
session panel shows the same addresses.

The session lasts as long as the server window is open. *Leave server* only disconnects your
editor. Close the window, or press Ctrl+C in it, to end the session for everyone. If the port is
taken, or the server can't start, the window stays open and shows why. If a server is already
listening on that port (for example a window you left open), Noggit joins it instead of starting
a second one.

## Running the server yourself (VPS mode)

`noggit-server` builds with every Noggit build, with the same build number. It lands in its own
`Server` folder next to `noggit.exe`:

```
Server/
  noggit-server.exe
  Qt5Core.dll, Qt5Network.dll   (all it needs; copy the folder anywhere as is)
  ServerConfig/                 checkouts.json, bans.json, ops.json
  ServerData/                   stored maps (created on first run)
```

It needs only Qt Core and Qt Network, so it also builds on Linux.

```
noggit-server --port 4810 [--data <dir>] [--config <dir>] [--checkouts <file>] [--op <name>]...
```

- `--data` defaults to `ServerData` and `--config` to `ServerConfig`, both next to the server.
- Port, password and domain can also come from `ServerConfig/server.json` (see below). The
  command line and environment variables win over it.

### Easy setup on Windows: Setup Server.bat

Double-click `Setup Server.bat` in the `Server` folder. It asks:

1. **Port and password.** Enter keeps the current values. The password is stored only as a
   salted SHA-256 hash.
2. **Will it run under a subdomain?** If yes, it asks for the domain (for example
   `noggit.example.com`) and shows what it resolves to. The server window then shows it as the
   address editors join with. Point a DNS A record at the machine's public IP.
3. **Do you want to set up Operators?** If yes, enter each operator's name and a passkey, or
   press Enter to generate one. Each passkey must be unique. New passkeys are shown once at the
   end; give each one to that person privately.
4. **Restart the server on computer restart?** If yes, it creates the Windows task
   *Noggit Live Session Server*. That needs one administrator prompt. The task starts the server
   in the background at boot and restarts it if it crashes. Output goes to
   `ServerData/server.log`. If no, it removes an existing task.

It writes `ServerConfig/server.json` and `ServerConfig/ops.json`, and can be run again at any
time. It also prints the firewall command for the port. To run the server in a window instead
(with the console commands below), use `Start Server.bat`.

`server.json` written by hand looks like this; `password` may be plain text instead of the hash:

```json
{ "port": 4810, "password_salt": "...", "password_sha256": "...", "public_address": "noggit.example.com" }
```

- Set the password with the `NOGGIT_SERVER_PASSWORD` environment variable, or with
  `--password`. The environment variable keeps it out of the process list.
- Open the TCP port in the firewall.
- Ctrl+C or SIGTERM saves every map store before the server exits.
- Unsaved edits are also written to disk every 3 seconds.

### Ubuntu VPS

Ubuntu 22.04 (Qt 5) and 24.04 (Qt 6 or Qt 5) both work:

```
sudo apt install build-essential cmake qtbase5-dev          # or: qt6-base-dev
git clone <this repo> noggit && cd noggit                  # submodules are not needed
cmake -S src/noggit-server -B build-server -DCMAKE_BUILD_TYPE=Release -DNOGGIT_SERVER_BUILD_NUMBER=$(cat build_number.txt)
cmake --build build-server -j
python3 tools/noggit_server_smoke.py build-server/noggit-server   # optional self-test
```

**Easy setup:** run `bash src/noggit-server/deploy/setup.sh` (or pass `--server <binary>`). It
asks the same questions as `Setup Server.bat` on Windows: port and password, a subdomain,
operators with passkeys, and "restart on computer restart". If you answer yes to the last
question, it installs the systemd service with sudo:

- it copies the binary to `/usr/local/bin`;
- it runs the server as the `noggit` system user;
- it keeps maps and config in `/var/lib/noggit-server` (config files in `ServerConfig/`);
- it can start the server right away.

If you answer no, the config goes to `ServerConfig/` next to the binary. Run it again at any
time to change settings.

To set up the service by hand instead, follow the steps at the top of
`src/noggit-server/deploy/noggit-server.service`. Those steps:

- install the binary;
- create a `noggit` system user;
- put the password in `/etc/noggit-server.env`;
- enable the unit.

Maps are then stored in `/var/lib/noggit-server`, config files in
`/var/lib/noggit-server/ServerConfig`, and logs go to `journalctl -u noggit-server`.
Also open the port with `sudo ufw allow 4810/tcp`.

The workflow `.github/workflows/noggit-server-ubuntu.yml` builds the server and runs the
self-test on Ubuntu 22.04 (Qt 5) and 24.04 (Qt 6).

## Joining

1. Open the project and the map in Noggit.
2. Choose *Live Session > Join server...* and enter the server address, port, password and your name.
   They are remembered in the registry (`HKEY_CURRENT_USER\Software\Noggit\Noggit`, `collab` key).
   With *Remember password and host key* ticked (the default), the password and host key are
   saved too, encrypted with Windows DPAPI for your Windows user, so only your account on this PC
   can read them. Untick it and join to delete them. The Host dialog does the same for its
   session password.

What happens next depends on whether the server already has the map:

- **The server has the map.** It sends every file that differs from yours and its unsaved
  edits. Every tile you have loaded is reloaded from the session's copy before those edits are
  applied, even when its files already matched, so local unsaved changes are dropped. Your undo
  history is cleared. The Join dialog warns first if you have unsaved changes.
- **The server has never seen this map.** You are asked whether to upload your copy of the
  map folder, plus your unsaved edits. Everyone who joins later starts from that copy.

The *Show session panel* window lists who is connected and shows the server build, the ping,
and each editor's build. It also has *Go to peer*, *Send my unsaved tiles*, *Get server's files*
and *Leave*.

## Files from the server

Editors send files to the server when they save. The server also sends files to editors:

| When | What arrives |
|---|---|
| Joining | Every stored file that differs from yours, then its unsaved edits (resync). All loaded tiles are reloaded. |
| Someone saves | The saved files, forwarded by the server. |
| *Get server's files* (session panel) | Every stored file that differs from yours. You send the SHA-1 of what you have, so identical files are not sent. |
| Host / operator: *Send server files to them / to all* | The server's copy of every map file, to the selected editor, or to everyone else when nobody is selected. |
| Server console: `push <map> <file\|all> [name]` | The server's copy of one file (or all of them) to one editor or everyone on that map. |
| Server console: `put <map> <local file> [path in map]` | A file from the server's own disk. It is checked, stored as the map's copy (like a save) and sent to everyone on that map. |

`<map>` is the map id or its basename. A file name without a folder is taken as inside
`world/maps/<map>/`. Paths with spaces go in double quotes. A map is known to the console once
someone joined it since the server started.

**How the editor applies them** (`CollabSession::receivePushFiles`):

- Each file must have the SHA-1 sent with it, and pass the same checks as a save (see Security).
  It must also resolve inside the project folder, even through folder links. Anything else is
  refused and logged.
- Files are written atomically. A file whose bytes are already on disk is not rewritten.
- Loaded tiles whose ADTs changed are reloaded, and the undo history is cleared, as on join.
- **Unsaved edits:** a tile you have unsaved edits on keeps them in memory, and the status bar
  says so; your next save of it replaces the server's copy. `put` is the exception. The stored
  file then replaces the server's own unsaved edits of that tile, so editors reload it too.
- A changed main WDT needs the map reopened, like after a resync.

**On the wire:** `FileRequest` (editor -> server) names the files (empty = all), the hashes the
editor has, and who receives them: the editor itself, one peer, or everyone else. Sending to
others needs host or operator rights. `PushFiles` (server -> editor) carries a transfer id, part
number and part count, the origin, the `replace_unsaved` flag, and the files with their SHA-1.
A large push is split between files into parts of at most 48 MB of file data, so each part can be
written on its own. Both messages were added within wire version 2. An older server relays
`FileRequest` without answering, and editors ignore `PushFiles` that doesn't come from the server.

## What is synced

| What | How |
|---|---|
| Terrain, textures + alpha, holes, vertex colours, area id, MCNK flags, shadows, ground-effect exclusion, liquids, sound emitters | After each stroke, plus every 100 ms while a stroke is open (only chunks that changed). Wire v3 sends only the changed bytes of each chunk state (a byte patch against the state the session already has); the server applies it to its copy and gives v2 editors the whole state. |
| M2 / WMO add, delete, move, rotate, scale, doodad sets | Per object, by uid. Every placed model is sent, including scripts, node editor and detail doodads, which have no undo entry. |
| Point and spot lights | The map's whole light list, checked every 100 ms and sent when it changes (tool, gizmo drag, properties, undo). Incoming lists wait while you are dragging a light yourself. |
| Undo / redo | Re-sends the chunks and objects the undone/redone action touched. |
| Saves | Every changed file in the map folder goes to the server. The server stores them and forwards them, and other editors write the same bytes. |
| Presence | Camera, cursor and tool, drawn as coloured markers with names in the 3D view and as dots on the minimap. |
| Git checkouts | When you check ADTs out or in, other editors pull the checkout manifest immediately. |

Remote edits on tiles you don't have loaded wait in memory and are applied when that tile loads
(when you fly there). They never load a tile by themselves: a join replays every unsaved edit on
the server, often spread over the whole continent.

## Ordering, reconnects and dropped connections

- **Edit order (wire v3).** The server orders every edit. It acknowledges each editor's own edit
  messages by number (`EditAck`). An editor ignores a remote edit of a chunk, object or the light
  list while its own newer edit of the same thing is not acknowledged yet (or was sent after the
  remote one arrived): the server has that one last, so everyone ends with the same state. Before
  this, two people editing the same chunk each kept the other's version.
- **Patches.** A chunk patch names the hash of the state it was made against. When the server's
  copy differs (someone else edited that chunk in between) it drops the patch and asks for the
  whole state (`need_full` in the ack). A receiver without the base asks with `ChunkRequest`.
- **Dropped connections.** The server closes a connection it has not heard from for 45 s (editors
  ping every 2 s), and a new join may take over the name of a connection silent for 6 s. The
  editor treats 30 s without a word from the server as a drop.
- **Reconnect.** After a drop (not after Leave, a kick, a ban or a wrong password) the editor
  reconnects by itself (2, 4, 8, 15, then every 30 s, about 8 minutes in all). Edits made
  meanwhile are kept: right before the reconnect resync they are captured, then put back and sent
  once the resync is done.
- **Server window on Windows.** QuickEdit is turned off, because a click into the console used to
  freeze the whole server until a key was pressed.

## What the server stores

For each map, the server has a folder `<data>/<basename>_<map id>/` containing:

- `files/`: the map folder as last saved by anyone, for example `world/maps/Foo/Foo_32_31.adt`;
- `live.bin`: unsaved edits, meaning the latest state of each edited chunk, each edited object,
  each pushed tile, and the map's light list (dropped once someone saves `_lgt.wdt`);
- `meta.json`: the data format, the next free uid block, and who saved last and when.

Server config files go in one `ServerConfig` folder: `checkouts.json`, `bans.json` and
`ops.json`. By default it is `Server/ServerConfig/` next to the server, and `--config <dir>` puts
it elsewhere. Hosting from Noggit uses the same `Server/ServerConfig/` in Noggit's folder, so it
lasts across sessions. Files an older server left directly in `<data>/` (or an old
`<project>/checkouts.json`) are moved there on start.

A save of a tile replaces that tile's files and drops its older unsaved edits. Each map is its
own room, so editors on different maps never see each other's edits.

The server never decodes chunk or object data. It stores and forwards the bytes keyed by
tile, chunk and uid. It also refuses file paths outside `world/maps/<map>/`.

## Mixing builds

Builds of different ages can share a server as long as their data is compatible. Two
version ranges in `src/noggit/collab/CollabProtocol.hpp` decide this:

- **Wire version** (`WireVersionMin`..`WireVersion`) covers the handshake and the message set.
  An editor and the server work together when their ranges overlap. Handshake structs only
  grow at the end, and older readers ignore the extra fields. The server forwards message
  types it doesn't know, and editors ignore types they don't know.
- **Data format** (`DataFormatMin`..`DataFormat`) covers how chunk and object state is encoded.
  Each stored map has one data format, fixed when its store is created. An editor can join
  that map if the format is inside the editor's range.

The build number itself is never checked. If a build is refused, the message says whether the
editor or the server needs updating, or which data format the map uses.

When you change what `ChunkStateCodec` or `ObjectStateCodec` write:

1. Bump `DataFormat`.
2. Keep reading and writing the old format, or raise `DataFormatMin` on purpose.

When you change messages or handshake fields in an incompatible way, bump `WireVersion` (and
`WireVersionMin` if old builds can no longer work).

## Map checkout (checkouts.json, no Git)

In a Live Session, map checkout needs no GitHub repository. The session server keeps the
checkouts in `checkouts.json`, sends them to everyone, and enforces them.

```json
[
  {
    "Map": "2547",
    "Tile": "34, 28",
    "Checked_out_by": "Zarkeven"
  }
]
```

| Field | Meaning |
|---|---|
| `Map` | Map id. Written as a string; a number is accepted too. |
| `Tile` | `"TileX, TileY"`. `"34_28"` is accepted too. |
| `Checked_out_by` | The editor's name in the session, as typed in the Host/Join dialog. |

**Where the file lives:**

- **Host session:** `Server/ServerConfig/checkouts.json` in the host's Noggit folder.
- **VPS mode:** `ServerConfig/checkouts.json` next to the server (or in `--config <dir>`), or any
  file given with `--checkouts <file>`.
- You can edit the file by hand while the server runs. Changes are picked up within a few
  seconds and sent to everyone.

**Using it.** Use *World & Git > Map Checkout* as usual. While you're joined it talks to the
session server instead of GitHub:

- Check-out and check-in requests go to the server, and the list updates for everyone at once.
  The overlays, the "your checkouts" list and save blocking all follow the server's list.
- No git pull, commit or push happens. Saves already reach everyone through the session.
- When you leave the session, Noggit goes back to the Git checkout manifest, if you use one.

**Rules, enforced by the server:**

- A tile checked out by someone can only be edited and saved by them. In everyone else's editor
  the brushes skip that tile, and any other action that changes it (objects, single-chunk tools)
  is undone right away with a notice. The server also drops anyone else's edits and saved files
  for that tile, so older builds can't change it either.
- Tiles nobody has checked out are open to everyone. The server orders all messages, and the
  last edit to a chunk or object wins.
- Names identify owners, so names are unique per map. A second "Alice" on the same map is
  refused with "already used".
- Only the owner can check a tile in, except **hosts and operators**, who can force check-in
  anyone's tile. That only releases the lock: nothing of that person's work is saved or
  committed.

## Server operators and console

Operators are like `op` on a Minecraft server. They have host rights: the Kick, Ban and Bans
buttons (after rejoining), and force check-in of anyone's tiles (right away).

- **With passkeys (recommended):** run `Setup Server.bat`, or type `opkey <passkey> <name>` in
  the server window. The operator types the passkey in Noggit's Join dialog under
  *Host key / passkey*, along with their name. Without it, that name gets no rights.
- **From the command line:** `noggit-server --op Zarkeven --op Alice ...` (name only)
- **While running:** type commands into the server window (or its stdin). Operators are
  stored in `ServerConfig/ops.json`.

| Command | |
|---|---|
| `op <name>` / `deop <name>` | Add / remove an operator (name only). Connected editors with that name get a notice. |
| `opkey <passkey> <name>` | Add an operator who must also type `<passkey>`, or give an existing one a new passkey. |
| `ops` | List operators. |
| `list` | Who is connected, on which map, host/op. |
| `checkouts [map id]` | List checked-out tiles. |
| `release <map id> <x>,<y>` | Force check-in of a tile (nothing is saved). |
| `kick <name> [reason]` | Disconnect an editor. |
| `push <map> <file\|all> [name]` | Send the server's copy of a map file (or all) to one editor or everyone on that map. |
| `put <map> <local file> [path in map]` | Store a file from the server's disk as the map's copy and send it to everyone on that map. |
| `stop` | Save every map store and quit. |
| `help` | This list. |

Operators are identified by session name, like checkouts. An operator **without** a passkey
gives operator rights to anyone who joins with that name. So give every operator a passkey,
and use a server password. `ops.json` stores passkeys only as salted hashes. A plain
`"passkey"` typed into it by hand is hashed the next time the server starts.

## UIDs

The server gives each editor its own block of 50 000 object uids per map, starting above the
highest uid any editor has reported. The next free block is stored in `meta.json`, so a
restart never hands out the same block twice. `MapIndex::newGUID` uses only the block while
connected, and asks for the next one when fewer than 10 000 are left.

## Automatic backups

While you are the session host, Noggit backs up the world on a timer. Settings are in
*Settings > Preferences > Live Session*:

| Setting | Default | |
|---|---|---|
| Back up the world automatically while I am the session host | on | |
| Backup every | 30 min | Slider from 1 minute to 3 hours. |
| Keep the last | 50 | Older automatic backups are deleted. Manual backups are never deleted. |
| Save changed tiles first | off | Saves before each backup. Like any save, it goes to the server and every editor. |

- **What a backup is:** the same as *World & Git > Backup World*. The map's WDT, WDL and ADT
  files on disk are copied into the map's backups folder, plus a minimap preview. *Revert to
  Backup* lists them.
- **Marking:** automatic backups contain a `.noggit_auto_backup` marker file, so pruning only
  ever removes those.
- **When it runs:**
  - the first backup comes one interval after you become host;
  - a backup is skipped when no map file on disk changed since the last one, so a short interval
    doesn't pile up identical copies.
- **Unsaved edits:** without "Save changed tiles first", a backup holds the map as last saved.
  Unsaved session edits are on the server until someone saves.
- **Where:** backups go to the host's own project folder. In VPS mode, every editor who joined
  with the host key backs up to their own disk.

## Kicking and banning

The host can remove people from the session in the session panel: select an editor, then
press **Kick** or **Ban** (a reason is optional and is shown to them). **Bans...** lists every
ban on the server, and lets you lift one.

- **Who is host:**
  - **Host session:** the editor that started the server window. Noggit gives that server a
    random host key through its environment and joins with it. The key is remembered per port,
    so a restarted Noggit is still host of a server window that is still open.
  - **VPS mode:** start the server with `--host-key <key>` (or `NOGGIT_SERVER_HOST_KEY`).
    Editors who type that key in the Join dialog's *Host key* field are hosts. Without a key,
    nobody can kick or ban.
- **Kick:** disconnects the editor with "Kicked by <host>: <reason>". They can join again.
- **Ban:** also refuses their IP address and GitHub user from then on, including under another
  name. An editor on the server's own machine is banned by name instead, because its address is
  `127.0.0.1`. Bans are stored in `ServerConfig/bans.json` and survive restarts.
- The server checks every request. Only hosts can kick or ban, a host can't be kicked or
  banned, and a wrong host key gives no rights.

## Security

Anyone who knows the server's address can connect to it, so the server and the editors don't
trust each other's files.

**Which files may travel.** Only Blizzard map formats and CSV text, checked in
`Collab::isAllowedMapFile`:

| Type | Rule |
|---|---|
| `.adt` (incl. `_tex0`, `_obj0`, `_obj1`, `_lod`), `.wdt` (incl. `_lgt`, `_occ`, `_fogs`, `_mpv`), `.wdl` | Must start with the `MVER` chunk (on-disk bytes `REVM`), at most 64 MB. |
| `.csv` | Must be plain text: no NUL or other control bytes besides tab, CR and LF. |

Everything else is refused, including Noggit's own `_lights.json`; lights sync through their
own message and `_lgt.wdt`. The path must also be safe (no `..`, not absolute) and directly
inside `world/maps/<this map>/`. Files in subfolders, such as Noggit's `backups/`, are never
scanned, hashed, sent, stored or written. A server store that holds such files from an older build
ignores them and logs how many there are; they can be deleted by hand.

On join the editor hashes its map files on a worker thread and reuses hashes of files whose size
and time did not change.

The rule is enforced three times:

1. **The sending editor** only scans and sends allowed files.
2. **The server** checks every file before storing it, and forwards only the files that passed,
   never the sender's original message. Stores written by older builds are re-checked when loaded.
3. **Every receiving editor** checks again before writing, so even a modified server can't
   plant files. Refused files are logged, and the editor shows a notice.

Files the server pushes (`push`, `put`, *Get server's files*) follow the same rule. `put` checks
a file from the server's disk before storing it, and the server checks every stored file again
before it sends it.

**Before login.** Until the password is accepted:

- A connection may send only a Hello of at most 64 KB. A bigger declared size is cut off as
  soon as its length arrives.
- A compressed frame whose declared size is too big is refused before it is inflated.
- Files, edits and any other message before login close the connection.
- A connection with no valid Hello within 10 s is dropped.
- At most 8 unauthenticated connections per IP are allowed at once.
- 5 wrong passwords from one IP within 10 minutes block that IP for 15 minutes, even with the
  right password.
- The password check takes the same time whether or not it matches.

After login, a single message is at most 96 MB.

**Encryption.** Traffic is plain TCP, so the password and map data can be read on the network.
Over the internet, use a VPN (Tailscale, ZeroTier), or put the server behind a TLS tunnel.

`tools/noggit_server_smoke.py` checks all of the above against a running server.

## Limits (v1)

- Plain TCP with a password and no encryption. Use a VPN, or put the server behind a TLS
  tunnel if the traffic matters.
- Not synced: area triggers (DBC), and new tiles created in the WDT (save,
  then have others reopen the map).
- Edits made without an undo entry (some imports, scripts, menu bulk operations) are not sent
  automatically. Use *Send my unsaved tiles*, or save.
- Undoing your own stroke restores your old state even if someone edited that chunk after you.
- Only the saver's Git checkout auto-commit runs. Other editors' working trees then hold the
  same files uncommitted, so they may need to discard them before the next `git pull`.
