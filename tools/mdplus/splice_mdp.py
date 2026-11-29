#!/usr/bin/env python3
# (Sapphire CD32X docs/114: taken unchanged from Dracula X CD32X tools/mdplus/splice_mdp.py, MicroNut99/DraculaX_32X f458cd7, its docs/257)
"""splice_mdp.py - Dracula X CD32X docs/257: the MD+ turn-off spliced into a released packed launcher (build_mdp.sh runs it)

    splice_mdp.py <in.32X> <the listener, assembled plain> --where            -> the stub's offset, the address to go back to
    splice_mdp.py <in.32X> <the listener, assembled plain> --stub <stub.bin> [--game <GAME.32X>] -o <out.32X>

Checks first: the launcher is a packed one ("EDPK"), the listener assembled from the build's copy of the stack is the one
inside it byte for byte (so the DX_NOSUB one beside it is the same routines), and the 8 bytes at the hook are the
launcher's "move.w #0xED01,0xA1512C" followed by its Sega CD check. Nothing else of bank 0 changes; of the program's
bank (window 0's, 9) only the program and its length, and only with --game. The game's data are not touched."""
import struct, sys
a = sys.argv[1:]
def opt(n):
    if n not in a: return None
    i = a.index(n); v = a[i + 1]; del a[i:i + 2]; return v
where = '--where' in a
if where: a.remove('--where')
stub = opt('--stub'); game = opt('--game'); out = opt('-o'); bank = int(opt('--bank') or 9)
f = bytearray(open(a[0], 'rb').read()); plain = open(a[1], 'rb').read()
B = 0x80000
def die(m): sys.exit("*** splice_mdp: " + m)
if f[0x100:0x104] != b'SEGA' or f[0x1E0:0x1E4] != b'EDPK': die("not a packed launcher")
L = bytes(f[:B])
if L.count(plain) != 1: die("the copy's listener (hw_md.s without DX_NOSUB) is not the one in this launcher")
HOOK = bytes.fromhex('33FCED0100A1512C' '0CB95345474100400100')     # move.w #0xED01,0xA1512C; cmpi.l #"SEGA",0x400100
if L.count(HOOK) != 1: die("the launcher's Sega CD check is not there exactly once")
h = L.index(HOOK)
end = len(L.rstrip(b'\xFF').rstrip(b'\0'))
at = (end + 0x1FF) & ~0xFF                                           # past the launcher's last byte, a gap left
if where:
    print(at); print("0x%X" % (0x880000 + h + 8)); sys.exit(0)
s = open(stub, 'rb').read()
if at + len(s) > 0x3F000: die("no room in bank 0")
if any(b not in (0, 0xFF) for b in f[at:at + len(s)]): die("bank 0 is not empty where the stub goes")
f[at:at + len(s)] = s
f[h:h + 8] = struct.pack('>HIH', 0x4EF9, 0x880000 + at, 0x4E71)      # jmp stub; nop
print("    launcher: hook at 0x%X -> the stub at 0x%X (%d bytes, the DX_NOSUB listener in it)" % (h, at, len(s)))
if game:
    g = open(game, 'rb').read(); o = bank * B
    if f[o + 0x7FFF0:o + 0x7FFF4] != b'EDPK': die("no program in bank %d" % bank)
    old = struct.unpack('>I', f[o + 0x7FFF4:o + 0x7FFF8])[0]
    if g[0x100:0x104] != b'SEGA' or g[0x3BC:0x3C0] != b'CDB2': die("--game: not a prepped ROM")
    if len(g) > 0x3F7F6: die("the program reaches MD+'s registers (0x3F7F6)")
    if len(g) > 0x40000: die("the program reaches the table")
    f[o:o + max(old, len(g))] = bytes(max(old, len(g)))
    f[o:o + len(g)] = g
    f[o + 0x7FFF4:o + 0x7FFF8] = struct.pack('>I', len(g))
    print("    bank %d: the program, %d bytes (was %d)" % (bank, len(g), old))
open(out, 'wb').write(f)
