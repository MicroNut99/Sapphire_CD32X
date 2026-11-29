#!/bin/bash
# build_nosub.sh <the build's BootCamp copy, after build.sh> <SAPENG_PK.32X: in> <out .32X> <EDCD_W0>
# Sapphire CD32X docs/114: Dracula X's MD+ launcher (its tools/mdplus/build_mdp.sh, docs/257) for this game. The packed
# launcher keeps every byte of bank 0 but the 8 at its Sega CD check, which jump to mdp_stub.s past its end with the
# listener assembled with DX_NOSUB (merge_nosub.py): MD+ answers -> the listener on its own, the Sega CD never started;
# no MD+ and a Sega CD -> the launcher as before; neither -> the listener on its own (no CD music).
# Sapphire's listener has no DX_FB79 (Dracula X's command 79 on the 68000): fb79_direct is added inside DX_NOSUB, the
# keepvb branch's routine as it is (it calls the same fb_list). The switches are those of the cartridge-boot Sub-CPU
# build (build.sh step 7 + saeng_disc.sh's); splice_mdp.py refuses unless the plain listener is the one in bank 0.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; BC="$1"; IN="$2"; OUT="$3"; W0="$4"
A=${ROOTDIR:-/opt/toolchains/sega}/m68k-elf/bin/m68k-elf
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
F="--defsym DX_GENPLANE=1 --defsym DX_VSPLIT=1 --defsym DX_FBVDP=1 --defsym DX_VSSWAP=1 --defsym DX_HWIN=1 --defsym DX_PADVB=1 --defsym OL_MODE1=1 --defsym OL_M1W0BANK=$W0 --defsym OL_M1CTRL0=0x8000 --defsym OL_M1SAVE=1 --defsym OL_M1PAGE=1 --defsym OL_M1MDP=1"
mkdir -p "$W/root/stack/subcpu"; cp "$BC/stack/subcpu/"*.s "$W/root/stack/subcpu/"
python3 "$HERE/merge_nosub.py" "$W/root"
python3 - "$W/root/stack/subcpu/hw_md.s" <<'P'
import sys
p = sys.argv[1]; s = open(p).read()
a = "ns_start:\n"
assert s.count(a) == 1
s = s.replace(a, """| (Sapphire docs/114) fb79_direct: command 79 on the 68000 - the BootCamp's keepvb branch's routine (Dracula X's
| DX_FB79), as it is: COMM2 = op, COMM8 = the list's offset in the frame buffer; fb_list with level 4 masked; COMM12 =
| the result's bit 0, COMM0 = 0
fb79_direct:
        moveq   #0,d1
        move.w  0xA15122,d1
        move.l  0xA15128,d0
        andi.l  #0x1FFFE,d0
        addi.l  #0x840000,d0
        cmpi.w  #3,d1
        bhi.b   1f
        clr.l   -(sp)
        clr.l   -(sp)
        move.l  d0,-(sp)
        move.l  d1,-(sp)
        move.w  #0x2400,sr
        bsr.w   fb_list
        move.w  #0x2000,sr
        lea     16(sp),sp
        andi.w  #1,d0
        bra.b   2f
1:
        moveq   #0,d0
2:
        move.w  d0,0xA1512C
        move.w  #0,0xA15120
        rts
""" + a)
open(p, 'w').write(s)
P
blob() {  # <name> [defsyms]: md_start..md_init_end of that hw_md.s
  local n=$1; shift
  ( cd "$W/root/stack/subcpu" && $A-as -m68000 --register-prefix-optional $F -I"$BC/include" "$@" hw_md.s -o "$W/$n.o" )
  $A-objcopy -O binary -j .text "$W/$n.o" "$W/$n.text"
  python3 - "$W/$n.o" "$W/$n.text" "$W/$n.bin" "$A-nm" <<'P'
import subprocess, sys
o, t, out, nm = sys.argv[1:]
s = dict((l.split()[2], int(l.split()[0], 16)) for l in subprocess.run([nm, o], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3)
open(out, 'wb').write(open(t, 'rb').read()[s['md_start']:s['md_init_end']])
P
}
blob plain; blob nosub --defsym DX_NOSUB=1
cp "$W/nosub.bin" "$W/nosub_blob.bin"
[ $(stat -c %s "$W/nosub.bin") -lt $((0xA000 - 0x1000)) ] || { echo "*** the listener reaches 0xFFA000 (its buffer)"; exit 1; }
python3 "$HERE/splice_mdp.py" "$IN" "$W/plain.bin" --where > "$W/at"
AT=$(sed -n 1p "$W/at"); BACK=$(sed -n 2p "$W/at")
( cd "$W" && $A-as -m68000 --register-prefix-optional --defsym BACK=$BACK -o stub.o "$HERE/mdp_stub.s" && $A-ld -Ttext $((0x880000 + AT)) -e _start -o stub.elf stub.o && $A-objcopy -O binary stub.elf stub.bin )
python3 "$HERE/splice_mdp.py" "$IN" "$W/plain.bin" --stub "$W/stub.bin" --bank "$W0" -o "$OUT"
echo "    the listener on its own: $(stat -c %s "$W/nosub.bin") bytes (plain $(stat -c %s "$W/plain.bin"))"
