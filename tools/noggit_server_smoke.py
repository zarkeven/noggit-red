#!/usr/bin/env python3
"""End-to-end protocol test for noggit-server (no editor needed).

    python3 tools/noggit_server_smoke.py path/to/noggit-server[.exe]

Starts the server on a free port with a temporary data folder, plays several editors of
different builds, restarts the server once, and checks rooms, version negotiation, the map
store, resync, save forwarding, server -> editor file pushes and persistence.
Exit code 0 = all checks passed.
"""
import hashlib
import os
import socket
import struct
import subprocess
import sys
import tempfile
import time
import zlib

WIRE = 2          # what the test editors speak by default (old builds must keep working)
SERVER_WIRE = 3   # the server's newest wire version
DATA = 1

# ---------------------------------------------------------------- encoding (QDataStream, LE)

def u32(v): return struct.pack('<I', v)
def i32(v): return struct.pack('<i', v)

def qstr(s):
    b = s.encode('utf-16-le')
    return u32(len(b)) + b

def qbytes(b): return u32(len(b)) + b

def frame(t, payload=b'', target=0):
    comp = 0
    if len(payload) >= 1024:
        payload = struct.pack('>I', len(payload)) + zlib.compress(payload)
        comp = 1
    body = struct.pack('<HIIQB', t, 0, target, 0, comp) + payload
    return u32(len(body)) + body

def hello(pw, name, map_id=1, basename='TestMap', uid=100, build=4000,
          wire_min=WIRE, wire_max=WIRE, data_min=DATA, data_max=DATA, host_key='', github=None):
    p = (u32(wire_max) + qstr(pw) + qstr(name) + qstr(name.lower()) + i32(map_id) + qstr(basename)
         + u32(uid) + u32(wire_min) + u32(data_min) + u32(data_max) + i32(build) + qstr(host_key))
    if github is not None:  # github user differs from the lower-cased name
        p = (u32(wire_max) + qstr(pw) + qstr(name) + qstr(github) + i32(map_id) + qstr(basename)
             + u32(uid) + u32(wire_min) + u32(data_min) + u32(data_max) + i32(build) + qstr(host_key))
    return frame(1, p)

def save_files(files, resync=False):
    p = bytes([1 if resync else 0]) + u32(len(files))
    for path, data in files:
        p += qstr(path) + qbytes(data)
    return p

# ---------------------------------------------------------------- decoding

class Reader:
    def __init__(self, b): self.b, self.o = b, 0
    def u32(self):
        v = struct.unpack_from('<I', self.b, self.o)[0]; self.o += 4; return v
    def i32(self):
        v = struct.unpack_from('<i', self.b, self.o)[0]; self.o += 4; return v
    def bytes(self):
        n = self.u32(); v = self.b[self.o:self.o + n]; self.o += n; return v
    def str(self): return self.bytes().decode('utf-16-le')
    def bool(self):
        v = self.b[self.o] != 0; self.o += 1; return v

def parse_welcome(p):
    r = Reader(p)
    w = {'id': r.u32(), 'color': r.u32()}
    w['peers'] = [r.bytes() for _ in range(r.u32())]
    w['wire'], w['data_format'], w['server_build'] = r.u32(), r.u32(), r.i32()
    w['files'], w['pending'] = r.u32(), r.u32()
    w['host'] = r.o < len(r.b) and r.bool()
    return w

def parse_checkouts(p):
    r = Reader(p)
    map_id, n = r.i32(), r.u32()
    return {(r.i32(), r.i32()): r.str() for _ in range(n)}

def checkout_frame(tiles, check_out=True):
    return frame(116, bytes([1 if check_out else 0]) + u32(len(tiles)) + b''.join(i32(x) + i32(y) for x, y in tiles))

def parse_save_files(p):
    r = Reader(p)
    resync = r.bool()
    return resync, [(r.str(), r.bytes()) for _ in range(r.u32())]

def file_request(paths=(), have=(), to_peer=0):
    p = u32(len(paths)) + b''.join(qstr(x) for x in paths)
    p += u32(len(have)) + b''.join(qstr(path) + qbytes(sha) for path, sha in have)
    return frame(120, p + u32(to_peer))

def parse_push(p):
    r = Reader(p)
    d = {'transfer': r.u32(), 'part': r.u32(), 'parts': r.u32(), 'origin': r.str(), 'replace': r.bool()}
    d['files'] = [(r.str(), r.bytes(), r.bytes()) for _ in range(r.u32())]
    return d

class Conn:
    def __init__(self, port):
        self.sock = socket.create_connection(('127.0.0.1', port))
        self.sock.settimeout(0.2)
        self.buf = b''

    def send(self, b): self.sock.sendall(b)

    def read(self, n=1, timeout=3.0):
        out, end = [], time.time() + timeout
        while len(out) < n and time.time() < end:
            while len(self.buf) >= 4:
                ln = struct.unpack('<I', self.buf[:4])[0]
                if len(self.buf) < 4 + ln:
                    break
                body, self.buf = self.buf[4:4 + ln], self.buf[4 + ln:]
                t, snd, tgt, seq, comp = struct.unpack('<HIIQB', body[:19])
                pl = body[19:]
                if comp:
                    pl = zlib.decompress(pl[4:])
                if t in (8, 9):  # ping/pong
                    continue
                out.append({'type': t, 'sender': snd, 'seq': seq, 'payload': pl})
                if len(out) >= n:
                    break
            if len(out) >= n:
                break
            try:
                d = self.sock.recv(1 << 20)
                if not d:
                    break
                self.buf += d
            except socket.timeout:
                pass
        return out

    def read_until(self, t, timeout=5.0):
        got, end = [], time.time() + timeout
        while time.time() < end:
            f = self.read(1, timeout=end - time.time())
            if not f:
                break
            got += f
            if f[0]['type'] == t:
                break
        return got

    def close(self): self.sock.close()

# ---------------------------------------------------------------- test

FAILED = []

def check(cond, msg):
    print(('PASS ' if cond else 'FAIL ') + msg)
    if not cond:
        FAILED.append(msg)

def free_port():
    s = socket.socket(); s.bind(('127.0.0.1', 0)); p = s.getsockname()[1]; s.close(); return p

def start(server, port, data):
    # Server output goes to a file, not a pipe: an unread pipe fills up and blocks the
    # server on its next log line, which looks exactly like a hung server.
    log = tempfile.NamedTemporaryFile(prefix='noggit-server-log-', suffix='.txt', delete=False)
    proc = subprocess.Popen([server, '--port', str(port), '--data', data, '--config', os.path.join(data, 'ServerConfig'), '--op', 'OpUser'], stdin=subprocess.PIPE,
                            env=dict(os.environ, NOGGIT_SERVER_PASSWORD='secret', NOGGIT_SERVER_HOST_KEY='hostkey'),
                            stdout=log, stderr=subprocess.STDOUT)
    proc.log_file = log
    for _ in range(50):
        try:
            socket.create_connection(('127.0.0.1', port), timeout=0.2).close()
            return proc
        except OSError:
            time.sleep(0.1)
    raise RuntimeError('server did not start')

def console(proc, command):
    proc.stdin.write((command + '\n').encode()); proc.stdin.flush()

def stop(proc, graceful):
    if proc.poll() is not None:
        check(False, f'server stayed up until the end of the phase (exited early with code {proc.returncode:#x})')
    if graceful and os.name != 'nt':
        proc.terminate()   # SIGTERM: clean shutdown path
    else:
        proc.kill()
    try:
        proc.wait(timeout=10)
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait()
    proc.log_file.close()
    with open(proc.log_file.name, 'rb') as f:
        out = f.read().decode(errors='replace')
    try:
        os.remove(proc.log_file.name)
    except OSError:
        pass
    return out

def joined(c):
    f = c.read(3)   # Welcome, UidBlockGrant, CheckoutList
    if len(f) < 3 or f[0]['type'] != 2 or f[1]['type'] != 7 or f[2]['type'] != 117:
        return None, None
    c.checkouts = parse_checkouts(f[2]['payload'])
    return parse_welcome(f[0]['payload']), struct.unpack('<II', f[1]['payload'])

def setup_config_phase(server):
    """ServerConfig as written by Setup Server.bat: server.json (port, hashed password,
    domain) and ops.json with a plain passkey typed by hand (hashed on load)."""
    import hashlib, json
    data = tempfile.mkdtemp(prefix='noggit-server-setup-')
    cfg = os.path.join(data, 'ServerConfig'); os.makedirs(cfg)
    port = free_port()
    salt = 'ab' * 16
    with open(os.path.join(cfg, 'server.json'), 'w', encoding='utf-8') as f:
        json.dump({'port': port, 'password_salt': salt,
                   'password_sha256': hashlib.sha256((salt + 'pa55word').encode()).hexdigest(),
                   'public_address': 'noggit.example.com'}, f)
    with open(os.path.join(cfg, 'ops.json'), 'w', encoding='utf-8') as f:
        json.dump([{'name': 'Dave', 'passkey': 'dave-key-123'}], f)
    log = tempfile.NamedTemporaryFile(prefix='noggit-server-log-', suffix='.txt', delete=False)
    env = {k: v for k, v in os.environ.items() if k not in ('NOGGIT_SERVER_PASSWORD', 'NOGGIT_SERVER_HOST_KEY')}
    proc = subprocess.Popen([server, '--data', data, '--config', cfg], stdin=subprocess.PIPE, env=env,
                            stdout=log, stderr=subprocess.STDOUT)
    proc.log_file = log
    for _ in range(50):
        try:
            socket.create_connection(('127.0.0.1', port), timeout=0.2).close()
            break
        except OSError:
            time.sleep(0.1)
    check(proc.poll() is None, 'server.json sets the port')
    try:
        c = Conn(port); c.send(hello('wrong', 'Eve'))
        f = c.read(1); check(bool(f) and f[0]['type'] == 3, 'server.json hashed password: a wrong one is rejected')
        c.close()
        c = Conn(port); c.send(hello('pa55word', 'Dave', host_key='dave-key-123'))
        w, _ = joined(c)
        check(w is not None, 'server.json hashed password: the right one is accepted')
        check(w is not None and w['host'], 'a passkey typed into ops.json works')
        c.close()
        text = open(os.path.join(cfg, 'ops.json'), encoding='utf-8').read()
        check('dave-key-123' not in text and 'passkey_sha256' in text, 'a plain passkey in ops.json is replaced by its hash')
    finally:
        out = stop(proc, graceful=True)
    check('noggit.example.com' in out, 'the banner shows the domain from server.json')
    return out

def fnv64(b):
    h = 1469598103934665603
    for x in b:
        h = ((h ^ x) * 1099511628211) & 0xffffffffffffffff
    return h

def varint(v):
    out = b''
    while v >= 0x80:
        out += bytes([(v & 0x7f) | 0x80]); v >>= 7
    return out + bytes([v])

def byte_patch(base, target):
    """Same format as Collab::makeBytePatch (one run per differing byte range, no merging)."""
    out, prev, i = u32(len(target)), 0, 0
    at = lambda a, k: a[k] if k < len(a) else 0
    while i < len(target):
        if target[i] == at(base, i):
            i += 1; continue
        s = i
        while i < len(target) and target[i] != at(base, i):
            i += 1
        out += varint(s - prev) + varint(i - s) + target[s:i]; prev = i
    return out

def parse_ack(p):
    r = Reader(p)
    n_frames, n = r.u32(), r.u32()
    return n_frames, [(r.i32(), r.i32(), r.i32(), r.i32()) for _ in range(n)]

def v3_checks(port):
    """Wire v3: edit acks, chunk patches (and their whole-state fallback for v2 editors),
    patch base mismatch, ChunkRequest, and a silent connection's name being taken over."""
    V3 = dict(map_id=11, basename='PatchMap', wire_max=SERVER_WIRE)
    p = Conn(port); p.send(hello('secret', 'Pat', **V3)); wp, _ = joined(p)
    q = Conn(port); q.send(hello('secret', 'Quin', **V3)); joined(q)
    o = Conn(port); o.send(hello('secret', 'Old', map_id=11, basename='PatchMap')); wo, _ = joined(o)  # wire v2
    p.read(2); q.read(1)  # PeerJoined notices
    check(wp is not None and wp['wire'] == SERVER_WIRE and wo is not None and wo['wire'] == WIRE,
          'v3 and v2 editors share a room with their own wire versions')

    key = i32(5) + i32(6) + i32(7) + i32(8)
    base = bytes(range(256)) * 8
    p.send(frame(100, u32(1) + key + qbytes(base)))
    ack = [f for f in p.read(1) if f['type'] == 122]
    check(bool(ack) and parse_ack(ack[0]['payload']) == (1, []), 'v3 editor gets an EditAck for its edit')
    q.read(1); o.read(1)

    target = bytearray(base); target[10:14] = b'EDIT'
    target = bytes(target)
    patch = byte_patch(base, target)
    p.send(frame(121, u32(1) + key + struct.pack('<Q', fnv64(base)) + qbytes(patch)))
    fq = q.read(1); fo = o.read(1)
    check(bool(fq) and fq[0]['type'] == 121 and len(fq[0]['payload']) < 64, 'v3 peers get the small patch')
    check(bool(fo) and fo[0]['type'] == 100 and target in fo[0]['payload'], 'v2 peers get the patched whole state')
    ack = [f for f in p.read(1) if f['type'] == 122]
    check(bool(ack) and parse_ack(ack[0]['payload']) == (2, []), 'patch acknowledged')

    p.send(frame(121, u32(1) + key + struct.pack('<Q', fnv64(base)) + qbytes(patch)))  # stale base now
    ack = [f for f in p.read(1) if f['type'] == 122]
    check(bool(ack) and parse_ack(ack[0]['payload']) == (3, [(5, 6, 7, 8)]), 'a patch on a stale base is refused with need_full')
    check(not q.read(1, timeout=0.5), 'a refused patch is not relayed')

    q.send(frame(123, u32(1) + key))
    fr = q.read(1)
    check(bool(fr) and fr[0]['type'] == 100 and fr[0]['sender'] == 0 and target in fr[0]['payload'],
          'ChunkRequest returns the server copy')

    # a silent connection keeps its name only for a few seconds
    # (test editors never ping, so `p` has been silent since its last message)
    early = Conn(port); early.send(hello('secret', 'Quin', **V3))
    f = early.read(1)
    check(bool(f) and f[0]['type'] == 3, 'a name in active use is still refused')
    early.close()
    q.send(frame(8, struct.pack('<q', 0)))   # Quin pings; Pat stays silent
    time.sleep(6.5)
    p2 = Conn(port); p2.send(hello('secret', 'Pat', **V3)); w2, _ = joined(p2)
    check(w2 is not None, 'a reconnecting editor takes over its silent old connection')
    left = [f for f in q.read(3, timeout=1.0) if f['type'] == 5]
    check(bool(left), 'the room is told the old connection left')

    mver = b'REVM' + struct.pack('<II', 4, 18)
    p2.send(frame(103, save_files([('world/maps/PatchMap/backups/2026-11-09/PatchMap_1_1.adt', mver + b'old')])))
    check(not any(f['type'] == 103 for f in q.read(2, timeout=0.8)), 'files in map subfolders (backups) are refused')
    for x in (p, q, o, p2):
        x.close()

def main():
    server = os.path.abspath(sys.argv[1])
    data = tempfile.mkdtemp(prefix='noggit-server-test-')
    port = free_port()
    proc = start(server, port, data)
    adt = 'world/maps/TestMap/TestMap_1_2.adt'
    MVER = b'REVM' + struct.pack('<I', 4) + struct.pack('<I', 18)   # MVER chunk as on disk
    adt_v1 = MVER + b'ADT-v1' * 400
    adt_v2 = MVER + b'ADT-v2' * 400
    try:
        c = Conn(port); c.send(hello('nope', 'Mallory'))
        f = c.read(1); check(bool(f) and f[0]['type'] == 3, 'wrong password is rejected')

        c = Conn(port); c.send(hello('secret', 'Future', wire_min=99, wire_max=99))
        f = c.read(1)
        reason = Reader(f[0]['payload']).str() if f else ''
        check(bool(f) and f[0]['type'] == 3 and 'Update the server' in reason, 'editor needing a newer wire version is told to update the server')

        a = Conn(port); a.send(hello('secret', 'Alice', uid=500, build=4031))
        w, (first, count) = joined(a)
        check(w is not None and w['files'] == 0 and w['data_format'] == DATA, 'Alice joins an empty store with data format 1')
        check(first == 501 and count == 50000, f'Alice uid block starts above her highest uid ({first})')

        a.send(frame(109, save_files([(adt, adt_v1), ('../evil.adt', b'x'), ('world/maps/Other/x.adt', b'y')])))
        time.sleep(0.5)
        stored = os.path.join(data, 'TestMap_1', 'files', *adt.split('/'))
        check(os.path.isfile(stored) and open(stored, 'rb').read() == adt_v1, 'seed upload is stored in the map store')
        check(not any('evil' in n for _, _, fs in os.walk(data) for n in fs), 'paths outside the map are refused')

        key = i32(1) + i32(2) + i32(3) + i32(4)
        a.send(frame(100, u32(1) + key + qbytes(b'chunk-state-A')))
        a.send(frame(101, u32(1) + u32(777) + i32(1) + i32(2) + qbytes(b'object-777')))
        time.sleep(0.3)

        # older build, compatible ranges: joins and gets the stored map + unsaved edits
        b = Conn(port); b.send(hello('secret', 'Bob', uid=900, build=3990, wire_max=SERVER_WIRE + 1))
        w, (bfirst, _) = joined(b)
        check(w is not None and w['files'] == 1 and w['pending'] == 2, f'Bob (other build) sees 1 stored file and 2 unsaved edits ({w})')
        check(w is not None and w['wire'] == SERVER_WIRE, 'wire version is negotiated down to the common one')
        check(bfirst == 50501, f'Bob uid block does not overlap Alice ({bfirst})')
        fa = a.read(1); check(bool(fa) and fa[0]['type'] == 4, 'Alice is told Bob joined')

        b.send(frame(104, u32(0)))
        got = b.read_until(106)
        types = [g['type'] for g in got]
        check(types == [103, 100, 101, 106], f'resync = files, chunk, object, done ({types})')
        if types == [103, 100, 101, 106]:
            resync, files = parse_save_files(got[0]['payload'])
            check(resync and files == [(adt, adt_v1)], 'resync carries the stored file')
            check(got[0]['sender'] == 0 and got[1]['sender'] == 0, 'replayed edits come from the server (sender 0)')
            check(b'chunk-state-A' in got[1]['payload'] and b'object-777' in got[2]['payload'], 'replayed edits are intact')

        c = Conn(port); c.send(hello('secret', 'Cara', uid=1))
        joined(c); a.read(1); b.read(1)
        sha = hashlib.sha1(adt_v1).digest()
        c.send(frame(104, u32(1) + qstr(adt.upper()) + qbytes(sha)))
        types = [g['type'] for g in c.read_until(106)]
        check(103 not in types, 'a file the editor already has (any case) is not resent')

        a.send(frame(100, u32(1) + key + qbytes(b'chunk-state-A2')))
        fb = b.read(1)
        check(bool(fb) and fb[0]['type'] == 100 and fb[0]['seq'] > 0 and b'chunk-state-A2' in fb[0]['payload'], 'live edit relayed in order to the room')
        c.read(1)

        csv = 'world/maps/TestMap/notes.csv'
        csv_bytes = b'id,name\r\n1,test\r\n'
        a.send(frame(103, save_files([
            (adt, adt_v2),
            (csv, csv_bytes),
            ('world/maps/TestMap/payload.exe', MVER + b'MZ'),
            ('world/maps/TestMap/TestMap_lights.json', b'{"a": 1}'),
            ('world/maps/TestMap/TestMap_9_9.adt', b'MZ\x90\x00not an adt at all'),
            ('world/maps/TestMap/bad.csv', b'a,b\x00\x01\x02'),
        ])))
        fb = b.read(1)
        forwarded = parse_save_files(fb[0]['payload'])[1] if fb and fb[0]['type'] == 103 else None
        check(forwarded == [(adt, adt_v2), (csv, csv_bytes)], f'save is forwarded with only the allowed files ({forwarded and [p for p, _ in forwarded]})')
        stored_names = {n.lower() for _, _, fs in os.walk(data) for n in fs}
        check('notes.csv' in stored_names, 'text .csv is stored')
        check(not stored_names & {'payload.exe', 'testmap_lights.json', 'testmap_9_9.adt', 'bad.csv'},
              'other file types, ADTs without an MVER header and binary .csv are refused')
        c.read(1)
        time.sleep(0.3)
        check(open(stored, 'rb').read() == adt_v2, 'save updates the server copy')

        d = Conn(port); d.send(hello('secret', 'Dan', map_id=2, basename='Other'))
        w, _ = joined(d)
        check(w is not None and w['files'] == 0 and not w['peers'], 'another map gets its own empty room')
        a.send(frame(100, u32(1) + i32(9) + i32(9) + i32(0) + i32(0) + qbytes(b'other-room-test')))
        check(not d.read(1, timeout=0.5), 'edits stay inside their map room')

        e = Conn(port); e.send(hello('secret', 'Eve', data_min=2, data_max=2))
        f = e.read(1)
        check(bool(f) and f[0]['type'] == 3 and 'data format' in Reader(f[0]['payload']).str(), 'build with an incompatible data format is refused')

        # --- kick / ban (own map room so the other checks' queues stay untouched) ---------
        MOD = dict(map_id=7, basename='ModMap')
        def reject_reason(c):
            for f in c.read_until(3, timeout=3):
                if f['type'] == 3:
                    return Reader(f['payload']).str()
            return None
        def peer_id_of(conn):
            return conn.welcome['id']
        def join_mod(name, **kw):
            c = Conn(port); c.send(hello('secret', name, **MOD, **kw))
            c.welcome, _ = joined(c)
            return c
        host = join_mod('Host', host_key='hostkey')
        check(bool(host.welcome) and host.welcome['host'], 'editor with the right host key is host')
        fake = join_mod('Faker', host_key='wrong')
        check(bool(fake.welcome) and not fake.welcome['host'], 'a wrong host key gives no host rights')
        bob2 = join_mod('Bob2')
        cara2 = join_mod('Cara2', github='cara-gh')
        host.read(3); fake.read(2); bob2.read(1)   # PeerJoined notices

        fake.send(frame(111, u32(peer_id_of(bob2)) + qstr('no')))
        check(not bob2.read(1, timeout=0.6), 'a non-host cannot kick')

        host.send(frame(111, u32(peer_id_of(bob2)) + qstr('spamming')))
        reason = reject_reason(bob2)
        check(reason == 'Kicked by Host: spamming', f'kicked editor is told who and why ({reason})')
        again = join_mod('Bob2')
        check(bool(again.welcome), 'a kicked editor can join again')
        again.close()

        host.send(frame(112, u32(peer_id_of(cara2)) + qstr('griefing')))
        reason = reject_reason(cara2)
        check(reason == 'Banned by Host: griefing', f'banned editor is told who and why ({reason})')
        retry = Conn(port); retry.send(hello('secret', 'Cara2 renamed', **MOD, github='cara-gh'))
        reason = reject_reason(retry)
        check(reason is not None and 'banned' in reason, f'banned GitHub user cannot rejoin under another name ({reason})')
        lists = [f for f in host.read_until(114) if f['type'] == 114]
        r = Reader(lists[-1]['payload']) if lists else None
        count = r.u32() if r else -1
        ban_id = r.str() if count > 0 else ''
        check(count == 1, f'host gets the ban list ({count})')
        host.send(frame(115, qstr(ban_id)))
        lists = [f for f in host.read_until(114) if f['type'] == 114]
        check(bool(lists) and Reader(lists[-1]['payload']).u32() == 0, 'lifting the ban empties the list')
        back = join_mod('Cara2', github='cara-gh')
        check(bool(back.welcome), 'an unbanned editor can join again')
        for c in (host, fake, back):
            c.close()

        # --- map checkout via checkouts.json + operators ------------------------------------
        CO = dict(map_id=9, basename='CoMap')
        def join_co(name, **kw):
            c = Conn(port); c.send(hello('secret', name, **CO, **kw))
            c.welcome, _ = joined(c)
            return c
        def latest_list(c, timeout=3.0):
            # wait for a list, then drain whatever else is queued and keep the newest
            got = [f for f in c.read_until(117, timeout=timeout) if f['type'] == 117]
            got += [f for f in c.read(50, timeout=0.5) if f['type'] == 117]
            return parse_checkouts(got[-1]['payload']) if got else None
        def notices(c, timeout=1.0):
            return [Reader(f['payload']).str() for f in c.read(5, timeout=timeout) if f['type'] == 118]

        alice = join_co('Alice')
        check(alice.welcome is not None and alice.checkouts == {}, 'login ends with the (empty) checkout list')
        bob = join_co('Bob'); alice.read(1)
        dup = Conn(port); dup.send(hello('secret', 'alice', **CO))
        reason = None
        for f in dup.read_until(3):
            if f['type'] == 3: reason = Reader(f['payload']).str()
        check(reason is not None and 'already used' in reason, f'names are unique per map ({reason})')

        alice.send(checkout_frame([(34, 28)]))
        la, lb = latest_list(alice), latest_list(bob)
        check(la == {(34, 28): 'Alice'} and lb == la, f'check-out reaches everyone ({la}, {lb})')
        co_file = os.path.join(data, 'ServerConfig', 'checkouts.json')
        text = open(co_file, encoding='utf-8').read()
        check(text == '[\n  {\n    "Map": "9",\n    "Tile": "34, 28",\n    "Checked_out_by": "Alice"\n  }\n]\n',
              f'checkouts.json uses the Map / Tile / Checked_out_by format ({text!r})')

        bob.send(frame(100, u32(1) + i32(34) + i32(28) + i32(0) + i32(0) + qbytes(b'bob-edit')))
        check(not any(f['type'] == 100 for f in alice.read(2, timeout=0.8)), "edits to someone else's tile are not relayed")
        check(any('checked out' in n for n in notices(bob)), 'the editor is told why')
        bob.send(frame(100, u32(1) + i32(1) + i32(1) + i32(0) + i32(0) + qbytes(b'bob-free')))
        check(any(f['type'] == 100 and b'bob-free' in f['payload'] for f in alice.read(1)), 'edits to free tiles still go through')
        bob.send(frame(103, save_files([('world/maps/CoMap/CoMap_34_28.adt', MVER + b'bob')])))
        check(not any(f['type'] == 103 for f in alice.read(1, timeout=0.8)), "saves of someone else's tile are refused")

        bob.send(checkout_frame([(34, 28)], False))
        n = notices(bob)
        check(any('Could not check in' in x for x in n) and latest_list(alice, 0.8) is None,
              f"a normal editor cannot check in someone else's tile ({n})")

        time.sleep(1.1)  # file times must differ
        with open(co_file, 'w', encoding='utf-8') as f:
            f.write('[{"Map": 9, "Tile": "34, 28", "Checked_out_by": "Alice"},'
                    ' {"Map": "9", "Tile": "2, 3", "Checked_out_by": "Bob"}]')
        lb = latest_list(bob, 5)
        check(lb == {(34, 28): 'Alice', (2, 3): 'Bob'}, f'hand edits to checkouts.json are picked up ({lb})')

        op = join_co('OpUser'); alice.read(1); bob.read(1)
        check(op.welcome is not None and op.welcome['host'], '--op names are operators (host rights)')
        op.send(checkout_frame([(34, 28)], False))
        lo = latest_list(op)
        check(lo == {(2, 3): 'Bob'}, f"an operator can force check-in someone else's tile ({lo})")
        check(open(co_file, encoding='utf-8').read().count('Checked_out_by') == 1, 'force check-in is written to checkouts.json')

        console(proc, 'op Bob')
        n = notices(bob, 2)
        check(any('operator' in x for x in n), f'console "op" tells the player ({n})')
        ops_file = os.path.join(data, 'ServerConfig', 'ops.json')
        check('Bob' in open(ops_file, encoding='utf-8').read(), 'console "op" is saved in ops.json')
        bob.send(checkout_frame([(2, 3)], False))
        check(latest_list(alice) == {}, 'an op made from the console can force check-in right away')
        console(proc, 'deop Bob')
        time.sleep(0.5)
        check('Bob' not in open(ops_file, encoding='utf-8').read(), 'console "deop" removes the operator')
        console(proc, 'opkey Carol-Key-77 Carol')
        time.sleep(0.5)
        text = open(ops_file, encoding='utf-8').read()
        check('passkey_sha256' in text and 'Carol-Key-77' not in text, 'console "opkey" stores only a hash of the passkey')
        carol = join_co('Carol', host_key='wrong-key'); alice.read(1); bob.read(1)
        check(carol.welcome is not None and not carol.welcome['host'], 'an operator name without its passkey gets no rights')
        carol.close(); time.sleep(0.3); alice.read(1); bob.read(1)
        carol = join_co('Carol', host_key='Carol-Key-77'); alice.read(1); bob.read(1)
        check(carol.welcome is not None and carol.welcome['host'], 'an operator with the right passkey gets host rights')
        carol.close(); time.sleep(0.3); alice.read(1); bob.read(1)
        alice.send(checkout_frame([(5, 5)])); latest_list(bob)
        console(proc, 'release 9 5,5')
        check(latest_list(bob) == {}, 'console "release" force checks-in a tile')
        for c in (alice, bob, op, dup):
            c.close()

        # --- server -> editor file transfer (PushFiles / FileRequest), own map room ----------
        PM = dict(map_id=11, basename='PushMap')
        def join_pm(name, **kw):
            c = Conn(port); c.send(hello('secret', name, **PM, **kw))
            c.welcome, _ = joined(c)
            return c
        def pushes(c, timeout=2.0, n=10):
            return [parse_push(f['payload']) for f in c.read(n, timeout=timeout) if f['type'] == 119]
        def pm_notices(c, timeout=1.0):
            return [Reader(f['payload']).str() for f in c.read(5, timeout=timeout) if f['type'] == 118]
        pm_adt = 'world/maps/PushMap/PushMap_3_4.adt'
        pm_csv = 'world/maps/PushMap/areas.csv'
        pm_adt_bytes = MVER + b'push-adt' * 300
        pm_csv_bytes = b'id,name\n7,Goldshire\n'

        pa = join_pm('OpUser')             # --op: operator rights
        pb = join_pm('PushB'); pa.read(1)
        pc = join_pm('PushC'); pa.read(1); pb.read(1)
        pa.send(frame(109, save_files([(pm_adt, pm_adt_bytes), (pm_csv, pm_csv_bytes)])))
        time.sleep(0.4)

        pb.send(file_request())
        got = pushes(pb, n=1)
        ok = len(got) == 1 and sorted((x[0], x[1]) for x in got[0]['files']) == sorted([(pm_adt, pm_adt_bytes), (pm_csv, pm_csv_bytes)])
        check(ok, 'FileRequest for everything gets every stored file as PushFiles')
        if got:
            check(all(hashlib.sha1(b).digest() == sha for _, b, sha in got[0]['files']), 'pushed files carry a matching SHA-1')
            check(got[0]['origin'] == 'the server' and not got[0]['replace'] and got[0]['parts'] == 1,
                  f'a requested push comes from the server and keeps unsaved edits ({got[0]["origin"]})')
        check(not pushes(pc, 0.5), 'a FileRequest answer goes only to the requester')

        pb.send(file_request(have=[(pm_adt.upper(), hashlib.sha1(pm_adt_bytes).digest())]))
        got = pushes(pb, n=1)
        check(len(got) == 1 and [x[0] for x in got[0]['files']] == [pm_csv], 'files the editor already has (any case) are skipped')

        pb.send(file_request(paths=[pm_adt], have=[(pm_adt, hashlib.sha1(pm_adt_bytes).digest())]))
        n = pm_notices(pb)
        check(any('already have' in x for x in n), f'requesting only up-to-date files gives a notice instead ({n})')

        pb.send(file_request(paths=['../../evil.adt']))
        n = pm_notices(pb)
        check(any('not inside' in x for x in n), f'a path outside the map is refused ({n})')
        pb.send(file_request(paths=['world/maps/TestMap/TestMap_1_2.adt']))
        n = pm_notices(pb)
        check(any('not inside' in x for x in n), f"another map's file is refused ({n})")
        pb.send(file_request(paths=['PushMap_9_9.adt']))
        n = pm_notices(pb)
        check(any('no copy' in x for x in n), f'a file the server does not store is reported ({n})')

        pb.send(file_request(to_peer=0xffffffff))
        n = pm_notices(pb)
        check(any('Only hosts and operators' in x for x in n) and not pushes(pc, 0.5),
              f'a normal editor cannot push files to others ({n})')

        pa.send(file_request(paths=['PushMap_3_4.adt'], to_peer=pc.welcome['id']))
        got = pushes(pc, n=1)
        check(len(got) == 1 and [x[0] for x in got[0]['files']] == [pm_adt] and got[0]['origin'] == 'OpUser',
              'an operator can have the server send a file to one editor (map-relative path)')
        check(not pushes(pb, 0.5), 'a push to one editor reaches only that editor')
        n = pm_notices(pa)
        check(any('Sent 1 file' in x for x in n), f'the operator is told what was sent ({n})')

        pa.send(file_request(to_peer=0xffffffff))
        gb, gc = pushes(pb, n=1), pushes(pc, n=1)
        check(len(gb) == 1 and len(gc) == 1 and len(gb[0]['files']) == 2 and gb[0]['transfer'] == gc[0]['transfer'],
              'an operator can push every file to everyone else (one transfer)')
        check(not pushes(pa, 0.5), 'a push to everyone skips the operator who asked')
        pm_notices(pa, 0.3)

        console(proc, 'push PushMap all PushB')
        gb, gc = pushes(pb, n=1), pushes(pc, 0.5)
        check(len(gb) == 1 and len(gb[0]['files']) == 2 and not gc, 'console "push <map> all <name>" reaches only that editor')
        console(proc, 'push 11 PushMap_3_4.adt')
        got = [pushes(c, n=1) for c in (pa, pb, pc)]
        check(all(len(g) == 1 and [x[0] for x in g[0]['files']] == [pm_adt] for g in got),
              'console "push <map id> <file>" reaches everyone on that map')

        put_dir = tempfile.mkdtemp(prefix='noggit-put-')
        new_adt = os.path.join(put_dir, 'new tile.adt')
        new_bytes = MVER + b'put-adt' * 500
        with open(new_adt, 'wb') as fh:
            fh.write(new_bytes)
        console(proc, f'put PushMap "{new_adt}" PushMap_5_5.adt')
        got = [pushes(c, n=1) for c in (pa, pb, pc)]
        target = 'world/maps/PushMap/PushMap_5_5.adt'
        check(all(len(g) == 1 and g[0]['files'] == [(target, new_bytes, hashlib.sha1(new_bytes).digest())] and g[0]['replace'] for g in got),
              'console "put" sends a local file to everyone and replaces their unsaved edits')
        stored_put = os.path.join(data, 'PushMap_11', 'files', *target.split('/'))
        check(os.path.isfile(stored_put) and open(stored_put, 'rb').read() == new_bytes, 'console "put" stores the file in the map store')

        bad = os.path.join(put_dir, 'payload.exe')
        with open(bad, 'wb') as fh:
            fh.write(b'MZ\x90\x00')
        console(proc, f'put PushMap "{bad}"')
        console(proc, f'put PushMap "{new_adt}" ../../../escape.adt')
        console(proc, f'put PushMap "{bad}" PushMap_6_6.adt')
        check(not any(pushes(c, 0.6) for c in (pa, pb, pc)), 'console "put" refuses other file types, bad headers and paths outside the map')
        check(not any(n.lower() in ('payload.exe', 'escape.adt', 'pushmap_6_6.adt') for _, _, fs in os.walk(data) for n in fs),
              'refused "put" files are not stored')

        big1, big2 = MVER + b'A' * (30 * 1024 * 1024), MVER + b'B' * (30 * 1024 * 1024)
        pa.send(frame(103, save_files([('world/maps/PushMap/PushMap_7_7.adt', big1), ('world/maps/PushMap/PushMap_7_8.adt', big2)])))
        pb.read(1, timeout=10); pc.read(1, timeout=10)    # the forwarded save
        pb.send(file_request(paths=['PushMap_7_7.adt', 'PushMap_7_8.adt']))
        got = pushes(pb, timeout=20, n=2)
        check(len(got) == 2 and [g['part'] for g in got] == [0, 1] and all(g['parts'] == 2 for g in got)
              and got[0]['transfer'] == got[1]['transfer']
              and sorted(len(f[1]) for g in got for f in g['files']) == sorted([len(big1), len(big2)]),
              f'a push larger than one frame is split between files into numbered parts ({[(g["part"], g["parts"]) for g in got]})')
        for c in (pa, pb, pc):
            c.close()

        # map-level point/spot lights: latest list stored, replayed, dropped when _lgt.wdt is saved
        a.send(frame(110, b'lights-v1'))
        fb = b.read_until(110)   # Bob may still have the earlier chunk queued
        check(bool(fb) and fb[-1]['type'] == 110 and fb[-1]['payload'] == b'lights-v1', 'light list is relayed to the room')
        a.send(frame(110, b'lights-v2'))
        b.read(1)
        time.sleep(0.3)
        g = Conn(port); g.send(hello('secret', 'Gina', uid=1)); joined(g)
        g.send(frame(104, u32(0)))
        lights = [x['payload'] for x in g.read_until(106) if x['type'] == 110]
        check(lights == [b'lights-v2'], f'joiner gets only the latest light list ({lights})')
        a.send(frame(103, save_files([('world/maps/TestMap/TestMap_lgt.wdt', MVER + b'LGT')])))
        time.sleep(0.3)
        h = Conn(port); h.send(hello('secret', 'Hal', uid=1)); joined(h)
        h.send(frame(104, u32(0)))
        check(not any(x['type'] == 110 for x in h.read_until(106)), 'saving _lgt.wdt drops the stored light list')
        g.close(); h.close()
        a.send(frame(110, b'lights-v3'))

        v3_checks(port)

        a.send(frame(101, u32(1) + u32(888) + i32(1) + i32(2) + qbytes(b'object-888')))
        time.sleep(3.5)   # stores are flushed every 3 s
        for x in (a, b, c, d):
            x.close()
    finally:
        log = stop(proc, graceful=True)

    proc = start(server, port, data)
    try:
        f = Conn(port); f.send(hello('secret', 'Finn', uid=1))
        w, (ffirst, _) = joined(f)
        check(w is not None and w['files'] == 3, 'store (ADT + _lgt.wdt + .csv) survives a restart')
        check(w is not None and w['pending'] == 3, f'unsaved edits (incl. lights) after the save survive a restart ({w and w["pending"]})')
        check(ffirst >= 150501, f'uid blocks continue after a restart ({ffirst})')
        f.send(frame(104, u32(0)))
        got = f.read_until(106)
        check(any(g['type'] == 101 and b'object-888' in g['payload'] for g in got), 'restored edits are replayed')
        check(any(g['type'] == 110 and g['payload'] == b'lights-v3' for g in got), 'restored light list is replayed')
        check(not any(b'chunk-state-A' in g['payload'] for g in got if g['type'] == 100), 'edits older than the save are dropped')
        f.close()

        # --- someone who only knows the address -----------------------------------------
        def closed(conn, timeout=2.0):
            conn.sock.settimeout(timeout)
            try:
                while True:
                    if not conn.sock.recv(4096):
                        return True
            except (ConnectionError, OSError):
                return True
            except socket.timeout:
                return False

        idle = Conn(port)                       # never says Hello
        big = Conn(port)                        # declares a 1 MB frame before logging in
        big.send(u32(1024 * 1024) + b'x' * 64)
        check(closed(big), 'unauthenticated oversized frame is cut off')
        bomb = Conn(port)                       # tiny compressed Hello claiming 1 GB inflated
        body = struct.pack('<HIIQB', 1, 0, 0, 0, 1) + struct.pack('>I', 1 << 30) + zlib.compress(b'x' * 100)
        bomb.send(u32(len(body)) + body)
        check(closed(bomb), 'compressed frame claiming a huge size is refused before inflating')
        files = Conn(port)                      # files before logging in
        files.send(frame(103, save_files([(adt, adt_v1)])))
        check(closed(files), 'files sent before login are refused')
        time.sleep(11)
        check(closed(idle, 1.0), 'connection without a Hello is dropped after the handshake timeout')

        for _ in range(5):
            x = Conn(port); x.send(hello('wrong', 'Guesser')); x.read(1); x.close()
        late = Conn(port); late.send(hello('secret', 'Guesser'))
        check(closed(late), 'an IP is blocked after 5 wrong passwords, even with the right one')
    finally:
        log += stop(proc, graceful=True)

    log += setup_config_phase(server)

    if FAILED:
        print('\n--- server log\n' + log)
        print(f'{len(FAILED)} check(s) FAILED')
        return 1
    print('ALL PASS')
    return 0

if __name__ == '__main__':
    sys.exit(main())
