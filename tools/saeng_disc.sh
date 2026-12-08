#!/bin/bash
# saeng_disc.sh <BootCamp checkout> <DraculaX_32X checkout> <Gate-of-Thunder_CD32X checkout> <work> <build dir> - Sapphire
# CD32X docs/67: the engine disc and the packed launcher for Sapphire's cart core (Gate of Thunder's goteng_disc.sh, its docs/38-40).
#   <BootCamp checkout>   MicroNut99/CD32X-BootCamp (main; its stack/ is never changed: only copied)
#   <DraculaX_32X ...>    its tools/m3rt, tools/m2host and tools/m2_machine.py: the renderers and the (unused) runtime the
#                         engine build links, as Gate of Thunder's build does
#   <Gate-of-Thunder ...> its tools/bg2/rt_bg2.patch and rt_spr.patch (BG2_PRIV / MORE / SAMEMAP / BORDER, BG2_X32's hook)
#   <work>                the work folder: disc/sapphire.cue, sys/syscard3.pce, track02.pak (game data, never committed)
#   <build dir>           made here: the BootCamp copy with saeng/ (this repo's), its cd/ files, then <build dir>/disc/SAPENG.cue +
#                         .bin, <build dir>/edboot/EDCD.32X and the packed launcher <build dir>/edboot/SAPENG_PK.32X (14 MB: the
#                         program, the track's pack, the System Card, SAPFWTAB.BIN; the Arcade Card's banks zero - tools/sap_pack.py)
# MUSIC=<dir>: the game's CD audio from the owner's rip (Session 1: Track 01.wav, Track 03-16.wav) as the disc's audio tracks
#   (the game's 1 as disc track 2, 3-16 as themselves), the program built with GOT_AUDIO (command 45 / 54 follow the engine's CD-DA).
# RTX="..." extra SH2 flags. SND=0: no sound (the PSG on the 32X's PWM by the secondary, GoT's snd.c; ADPCM left out: SAP_NO_ADPCM).
# MENU=0: without GoT's options menu.
# docs/67 (the second round): DXREV=<commit> - Dracula X's tools taken at that commit (default 8dd9b47, what the first runs
#   used; their later rt_bg2.c changes are not this build's); VSS=0 - without the stack's VSSWAP=1 HWIN=1 (on by default:
#   Gate of Thunder's kits have them since its v13 - without HWIN the status bar's V split waits behind a long list and is
#   missed); SAVE=0 - without the SD-card save (the BootCamp sdcard/ kit merged into the copy: SDSAVE=1 SDSAVE_OUT=76
#   SDSAVE_IN=77, EDCD_SAVE=1 - as Dracula X's v37); the stack's CDFADE=1 (command 104: MUSIC VOLUME, the game's fades);
#   the sprites cut at the status bar (tools/sap_spr.patch, SPR_YLIM); the entries past a smaller map let go (tools/sap_bg2.patch,
#   docs/68: the title's hangar stayed covered after the intro).
# docs/67 (third part): ADPCM=0 - without the ADPCM (the mirror of ADPCM RAM in bank 15 + 0x50000, SAP_ADPCM; on by
#   default); X32=0 - without Gate of Thunder's BG2_X32 (a palette the Genesis has no room for drawn by the 32X). docs/68:
#   on again by default, with the menu's COLOURS (AUTO: the 32X's palettes 256 entries of the map at most - the title's
#   small ones, not stage 1's large, which cost up to 654 cells a picture; EXACT: any; FAST: none).
set -e
BCS=$(readlink -f "$1"); DX=$(readlink -f "$2"); GOT=$(readlink -f "$3"); W=$(readlink -f "$4"); B=$5
# (docs/84: v19's first kit was built from a BootCamp without command 104 - /home/claude/cd32x-bootcamp, branch tpsg -
#  and hung at the title in ares; the pickup's checkout is /home/claude/repos/CD32X-BootCamp. Refuse such a BootCamp)
git -C "$BCS" grep -q CDFADE HEAD -- stack/subcpu/main.c || { echo "saeng_disc.sh: $BCS has no command 104 (CDFADE) at HEAD: use /home/claude/repos/CD32X-BootCamp (main)"; exit 1; }
DXREV=${DXREV:-8dd9b47}
REPO=$(cd "$(dirname "$0")/.." && pwd)
rm -rf "$B"; mkdir -p "$B"; B=$(readlink -f "$B")
(cd "$BCS" && git archive HEAD) | tar x -C "$B"
cp -r "$REPO/saeng" "$B/"
cp "$REPO/saeng/game_files.h" "$B/stack/subcpu/game_files.h"
mkdir -p "$B/tools/m3rt" "$B/tools/m2host" "$B/gen" "$B/saeng/cd"
mkdir -p "$B/.dx"; git -C "$DX" archive "$DXREV" tools/m3rt tools/m2host tools/m2_machine.py tools/m2_recomp.py tools/huc6280.py | tar x -C "$B/.dx"
cp "$B/.dx"/tools/m3rt/* "$B/tools/m3rt/"; cp "$B/.dx"/tools/m2host/* "$B/tools/m2host/"
# docs/124: Gate of Thunder's two patches taken at GOTREV (default 4a438c6, 12 Nov 2026 - the version v50's ROM was built
#   with: this script at d222960 with it gives v50's ROM byte for byte; Gate of Thunder's later patches no longer apply here)
GOTREV=${GOTREV:-4a438c6}
git -C "$GOT" show "$GOTREV:tools/bg2/rt_bg2.patch" | patch -s -p1 -d "$B/tools/m3rt"
git -C "$GOT" show "$GOTREV:tools/bg2/rt_spr.patch" | patch -s -p1 -d "$B/tools/m3rt"
patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_spr.patch"
patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_spr2.patch"   # (docs/76: two cells of a picture never share a cache slot)
patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_bg2.patch"
# docs/77: the briefing's lines in English - the work folder's subs_en.txt (15 lines: a stage's order in two lines and
# the answer, 32 characters at most each); not in the repository. Without the file: no ENGLISH TEXT item.
rm -f "$B/saeng/src/subs_en.h"
# docs/79: the between-stage dialogue's 112 lines in English (the work folder's subs_dlg.txt, a line each, 64 characters at
# most: split in two at a space) - sap_dlg_en[112][2]; not in the repository
rm -f "$B/saeng/src/subs_dlg.h"
[ -f "$W/subs_dlg.txt" ] && python3 - "$W/subs_dlg.txt" "$B/saeng/src/subs_dlg.h" <<'PYE'
import sys
l = [x.rstrip('\n') for x in open(sys.argv[1])][:112]
assert len(l) == 112, 'subs_dlg.txt: 112 lines'
def split(t):
    t = t.upper()
    assert len(t) <= 64 and '"' not in t and '\\' not in t, t
    if len(t) <= 32: return t, None
    sp = [i for i, c in enumerate(t) if c == ' ' and i <= 32 and len(t) - i - 1 <= 32]
    assert sp, t
    i = min(sp, key=lambda i: abs(len(t) / 2 - i))   # (the space nearest the middle: two lines of like length)
    return t[:i], t[i + 1:]
q = lambda x: '"%s"' % x if x else '0'
open(sys.argv[2], 'w').write('#define SAP_DLG\nstatic const char *const sap_dlg_en[112][2] = {\n' +
    ''.join('    { %s, %s },\n' % tuple(q(x) for x in split(t)) for t in l) + '};\n')
PYE
[ -f "$W/subs_en.txt" ] && python3 - "$W/subs_en.txt" "$B/saeng/src/subs_en.h" <<'PYE'
import sys
l = [x.rstrip('\n') for x in open(sys.argv[1])][:15]
assert len(l) == 15 and all(len(x) <= 32 and '"' not in x and '\\' not in x for x in l), 'subs_en.txt: 15 lines of 32 characters at most'
q = lambda x: '"%s"' % x.upper() if x else '0'
open(sys.argv[2], 'w').write('#define SAP_SUBS\nstatic const char *const sap_subs_en[5][3] = {\n' +
    ''.join('    { %s, %s, %s },\n' % (q(l[3 * i]), q(l[3 * i + 1]), q(l[3 * i + 2])) for i in range(5)) + '};\n')
PYE
[ "${COW:-$([ "${V10PIC:-1}" = 1 ] && echo 0 || echo 1)}" = 1 ] && patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_bg3.patch"   # (docs/76: changed tiles to other slots, the map after them; COW=0 without)
[ "${X32ALL:-1}" = 1 ] && { patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_bg4.patch"; RTX_X32ALL=1; }   # (docs/82: the intro drawn whole by the 32X; X32ALL=0 without)
[ "${COLNOW:-1}" = 1 ] && { patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_bg5.patch"; RTX_COLNOW=1; }   # (docs/83: a new screen's colours before its entries; COLNOW=0 without)
[ "${BLACK:-1}" = 1 ] && { patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_black.patch"; RTX_BLACK=1; }   # (docs/100: while every background colour is black, the Genesis colours nothing is placed on are set black; BLACK=0 without)
[ "${STABLE:-1}" = 1 ] && { patch -s -p1 -d "$B/tools/m3rt" < "$REPO/tools/sap_stable.patch"; RTX_STABLE=1; }   # (docs/102: a pack placed again keeps its old names - only what really moved is redrawn; STABLE=0 without)
# docs/110 (QUICK=0 without): the colours' quick path. In stage 1 the colours were placed again in half the pictures,
# 539 of 1,019 times for palette 9's values alone (its colours cycle) - each time the whole placement, while the master
# waits for the secondary. When the indices in use are as at the last placement and every palette whose values changed
# has each changed index on a Genesis slot of its own (exactly, not merged, not shared), the new values go into those
# slots - the same as the placement would give - and nothing else is done; anything else, the placement as before.
if [ "${QUICK:-1}" = 1 ]; then
  PADLESS=1                                        # (its code grows the SDRAM code past the hot halves' 1 KB step: the room docs/105 found)
  python3 - "$B/tools/m3rt/rt_bg2.c" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
def one(a,b):
    global s
    assert s.count(a)==1, a[:80]
    s=s.replace(a,b)
one("""    int ok;                                       /* (a pack failing picture after picture - stage 0 and 1's colours""",
"""    const uint32_t sap_ch0 = ch;                  /* (Sapphire docs/110: before any forced look below) */
    int ok;                                       /* (a pack failing picture after picture - stage 0 and 1's colours""")
one("""    if (ch == b->colhash) ok = b->col_ok;
    else if (b->hold)""", """    int sap_q = 0;
    if (ch != b->colhash && ch == sap_ch0 && b->col_ok && sap_qvalid) {   /* (docs/110: the quick path) */
        sap_q = 1;
        for (int p = 0; p < 16 && sap_q; p++) {
            if (b->used[p] != sap_qused[p]) { sap_q = 0; break; }
            if (!b->used[p] || sap_palh(b, v, p) == sap_qh[p]) continue;
            const int g = b->g[p]; if (g < 0) { sap_q = 0; break; }
            for (int i = 1; i < 16; i++) if (b->used[p] & B16(i)) {
                const int j = b->m[p][i]; if (!j) { sap_q = 0; break; }
                const unsigned c = v->color[p * 16 + i] & 0x1FF;
                if (c == b->gcol[g][j]) continue;
                if (b->gref[g][j] != 1 || (b->lossy[p] & B16(i))) { sap_q = 0; break; } }
        }
        /* (v40, docs/112: only the palettes whose values changed, only the indices that differ from their slot - v39
           wrote every palette in use: an unchanged palette's merged (approximate) index put its true colour into a
           slot it shares, and one not on the plane (g < 0) wrote outside the table. sap_quick_v39: how often that was) */
        if (sap_q) { for (int p = 0; p < 16; p++) if (b->used[p]) { const int g = b->g[p];
                const uint32_t h = sap_palh(b, v, p);
                if (h == sap_qh[p]) continue;
                for (int i = 1; i < 16; i++) if (b->used[p] & B16(i)) { const unsigned c = v->color[p * 16 + i] & 0x1FF;
                    if (b->gcol[g][b->m[p][i]] != c) b->gcol[g][b->m[p][i]] = (uint16_t)c; }
                sap_qh[p] = h; }
            sap_quick_n++; }
    }
    if (sap_q) ok = b->col_ok;
    else if (ch == b->colhash) ok = b->col_ok;
    else if (b->hold)""")
one("""    else ok = sap_cover_colours(b, v, chgd, ne, nbat, &ch);""", """    else { ok = sap_cover_colours(b, v, chgd, ne, nbat, &ch); sap_qnote(b, v); }""")
one("""    else { ok = colours(b, v, chgd); b->fails = ok ? 0 : b->fails + 1; if (b->fails >= BG2_FAILS) { b->hold = BG2_HOLD; b->fails = 0; } }
#endif
    b->colhash = ch; b->col_ok = ok;""", """    else { ok = colours(b, v, chgd); sap_qnote(b, v); b->fails = ok ? 0 : b->fails + 1; if (b->fails >= BG2_FAILS) { b->hold = BG2_HOLD; b->fails = 0; } }
#endif
    b->colhash = ch; b->col_ok = ok;""")
one("static int colours(Bg2 *b, const V32 *v, uint16_t *chgd)\n{", """/* (Sapphire docs/110: the quick path's record of the last placement - each palette's indices in use and a hash of their
   values) */
static uint16_t sap_qused[16]; static uint32_t sap_qh[16]; static int sap_qvalid; uint32_t sap_quick_n, sap_quick_v39;
static uint32_t sap_palh(const Bg2 *b, const V32 *v, int p)
{
    uint32_t h = (2166136261u ^ b->used[p]) * 16777619u;
    for (int i = 1; i < 16; i++) if (b->used[p] & B16(i)) h = (h ^ (v->color[p * 16 + i] & 0x1FF)) * 16777619u;
    return h;
}
static void sap_qnote(const Bg2 *b, const V32 *v)
{
    for (int p = 0; p < 16; p++) { sap_qused[p] = b->used[p]; sap_qh[p] = b->used[p] ? sap_palh(b, v, p) : 0; }
    sap_qvalid = 1;
}
static int colours(Bg2 *b, const V32 *v, uint16_t *chgd)
{""")
open(p,'w').write(s)
PYE
fi
# docs/110 (COLSTAT=1, a diagnostic build only - with SND=0 for the room): what makes the colours be placed again -
# per palette, pictures where its values / its indices in use changed when colours() ran (sap_colstat[], a dump)
if [ "${COLSTAT:-0}" = 1 ]; then
  python3 - "$B/tools/m3rt/rt_bg2.c" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="    int sap_q = 0;\n" if "    int sap_q = 0;\n" in s else "    if (ch == b->colhash) ok = b->col_ok;\n"
assert s.count(a)==1
s=s.replace(a,"""    {   static uint16_t lc[256], lu[16];
        if (ch != b->colhash) { sap_colstat[0]++;
            for (int p = 0; p < 16; p++) { int dv = 0;
                if (b->used[p] != lu[p]) sap_colstat[2 + 16 + p]++;
                for (int i = 1; i < 16; i++) if ((b->used[p] & B16(i)) && (v->color[p * 16 + i] & 0x1FF) != lc[p * 16 + i]) dv = 1;
                if (dv) sap_colstat[2 + p]++; } }
        else sap_colstat[1]++;
        for (int p = 0; p < 16; p++) { lu[p] = b->used[p]; for (int i = 1; i < 16; i++) lc[p * 16 + i] = v->color[p * 16 + i] & 0x1FF; }
        if (x32_set) sap_colstat[34] |= x32_set; }
"""+a)
s=s.replace("static int colours(Bg2 *b, const V32 *v, uint16_t *chgd)\n{","uint32_t sap_colstat[40];\nstatic int colours(Bg2 *b, const V32 *v, uint16_t *chgd)\n{",1)
open(p,'w').write(s)
PYE
fi
# docs/111 (SPRSTAT=1, diagnostic only): sprites unchanged since the buffer's last drawing but drawn again because a
# square under them changed (sap_spr_same, a dump)
if [ "${SPRSTAT:-0}" = 1 ]; then
  python3 - "$B/tools/m3rt/rt_spr.c" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="        if (same[i]) {\n            int hit = 0;"
assert s.count(a)==1
s=s.replace(a,"        if (same[i]) {\n            sap_spr_same++;\n            int hit = 0;")
s=s.replace("#define SPR_YT spr_ytop\n","#define SPR_YT spr_ytop\nuint32_t sap_spr_same;\n",1)
open(p,'w').write(s)
PYE
fi
# docs/107 (PADLESS=0 without): the SDRAM docs/105 found empty - dxspeed.ld's ALIGN(1024) before the hot halves and the bss's
# ALIGN(1024) + PAD_RAM + PAD_RT for a base RAM and Rt the engine does not have (1,760 bytes) - left out, in the build's copy
[ "${PADLESS:-0}" = 1 ] && python3 - "$B/saeng/dxspeed.ld" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="""    . = ALIGN(1024);                            /* (the cache's 64 sets x 16 bytes: the hot code's sets don't
                                                   move when the runtime's size does, docs/20) */
"""
assert s.count(a)==1; s=s.replace(a,"")
a="""    . = ALIGN(1024);
    . = . + PAD_RAM;                            /* (the base RAM at PAD_RAM mod 1 KB) */
    *(.bss.place_ram)
    . = . + PAD_RT;                             /* (8 KB on: the Rt at PAD_RAM + PAD_RT mod 1 KB) */
"""
assert s.count(a)==1; s=s.replace(a,"    *(.bss.place_ram)\n")
open(p,'w').write(s)
PYE
# docs/107 (SDSTABLE=1, needs PADLESS=1 for the room): sap_stable - 15 % of the secondary's time while the master waits for
# it (docs/106) - from the cart's ROM section into SDRAM, after all the SDRAM code there is (.sdlast.*: inserted before the
# renderers it moved them 1.7 KB against the cache's sets and stage 1 ran slower, 21.0 pictures a second against 22.9)
if [ "${SDSTABLE:-0}" = 1 ]; then
  sed -i 's/static void sap_stable(Bg2 \*b, const V32 \*v, uint16_t \*chgd, const uint16_t \*chgd_in) __attribute__((noinline, section(".rodata.sap_cover")));/static void sap_stable(Bg2 *b, const V32 *v, uint16_t *chgd, const uint16_t *chgd_in) __attribute__((noinline, section(".sdlast.sap_stable")));/' "$B/tools/m3rt/rt_bg2.c" && grep -q 'sdlast.sap_stable' "$B/tools/m3rt/rt_bg2.c"
  python3 - "$B/saeng/dxspeed.ld" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read(); a="    __sdcode_end = .;\n"; assert s.count(a)==1
s=s.replace(a,"    . = ALIGN(16);\n    *(.sdlast.*)\n"+a); open(p,'w').write(s)
PYE
fi
# docs/116 (X32SPR=1): with sprites on the screen the plane counts as changing a lot only from X32SPR_MIN tiles a picture
# (a new screen), not 24 (the stages' own tile animation passes 24 in most pictures), and held X32SPR_HOLD pictures, not 30
# (stage 1 passes 160 now and then: held 30 it ran at 19.4 pictures a second, not 23); bg2_ntchg: the count, to watch
if [ "${X32SPR:-1}" = 1 ]; then
  python3 - "$B/tools/m3rt/rt_bg2.c" "${X32SPR_MIN:-160}" "${X32SPR_HOLD:-8}" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="    if (ntchg >= 24) x32_heavy = 30; else if (x32_heavy) x32_heavy--;   /* (Sapphire docs/82) */\n"
assert s.count(a)==1
s=s.replace(a,"    bg2_ntchg = ntchg;\n    if (ntchg >= (bg2_x32_spr ? %s : 24)) x32_heavy = bg2_x32_spr ? %s : 30; else if (x32_heavy) x32_heavy--;   /* (Sapphire docs/116: with sprites, held %s pictures) */\n" % (sys.argv[2], sys.argv[3], sys.argv[3]))
a="int bg2_x32_all, bg2_x32_allow;"
assert s.count(a)==1
s=s.replace(a,"int bg2_ntchg, bg2_x32_spr;   /* (Sapphire docs/116: the tiles changed in the last picture; sprites on the screen) */\n"+a)
open(p,'w').write(s)
PYE
fi
# docs/123 (SCANFAST=0 without): bg2_frame's walk of every map entry for the tiles that changed (most pictures of a
# stage: its tile animation) was a tenth of the secondary's time in ares, 28 % of its list work. An entry whose tile lies
# outside the changed tiles' range is passed without the bit test: the list's time 28.9 -> 24.7 ms a picture (ares,
# stage 1). (Tried on top, no further gain and a slower recount: each 16 entries' tile range kept beside upal)
if [ "${SCANFAST:-1}" = 1 ]; then
  python3 - "$B/tools/m3rt/rt_bg2.c" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="""    if (ntchg) for (int a = 0; a < ne; a++) { const uint16_t e = v->vram[a]; const unsigned t = e & 0x7FF;
        if (tchg[t >> 3] & B8(t & 7)) { set_dirty(b, a); b->used[e >> 12] |= tget(b, T_MASK(t)) & ~1u; } }
"""
assert s.count(a)==1
s=s.replace(a,"""    if (ntchg) {                                  /* (Sapphire docs/123: the changed tiles' range first, then their byte) */
        unsigned lo = 0, hi = 255;
        while (lo < 255 && !tchg[lo]) lo++;
        while (hi > lo && !tchg[hi]) hi--;
        const unsigned t0 = lo * 8, span = hi * 8 + 7 - t0; const uint16_t *vp = v->vram;
        for (int a = 0; a < ne; a++) { const unsigned e = vp[a]; const unsigned t = e & 0x7FF;
            if (t - t0 > span) continue;
            const unsigned m = tchg[t >> 3]; if (!m) continue;
            if (m & B8(t & 7)) { set_dirty(b, a); b->used[e >> 12] |= tget(b, T_MASK(t)) & ~1u; } }
    }
""")
open(p,'w').write(s)
PYE
fi
# docs/123: DIAGNOSTICS' third line - the sprite drawing's own timings (sap_spr.patch's, docs/67) built with SAP_TIMES too
if [ "${TIMES:-1}" = 1 ]; then
  sed -i 's/^#ifdef SEC_TIMES$/#if defined(SEC_TIMES) || defined(SAP_TIMES)/' "$B/tools/m3rt/rt_spr.c"
  # (their sums in rt_cdpos - the recompiled game's disc table, 1 KB the engine build never touches: the bss is full)
  python3 - "$B/tools/m3rt/rt_spr.c" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="uint32_t sap_wdt(void); extern uint32_t sec_t[];"
assert s.count(a)==1
s=s.replace(a,"""uint32_t sap_wdt(void);
#ifdef SEC_TIMES
extern uint32_t sec_t[];
#else
extern uint16_t rt_cdpos[512];
#define sec_t ((uint32_t *)(((uintptr_t)rt_cdpos + 3) & ~(uintptr_t)3))
#endif""",1)
open(p,'w').write(s)
PYE
fi
# docs/116 (SPRBOX=0 without): a sprite's old box, to be cleared, is worked out again from its entry - over the lines
# sprites show on now (spr_ytop / spr_ylim). When those moved and the old box lies outside them, geo() returns 0 and
# leaves the box unset: spr_clear then ran with garbage rows (ares, recording playL, the briefing before stage 4: the
# master in spr_clear from ares frame 52,892 on, the game stopped for good; garbage rows also write over other memory).
# Here the old box over all lines, and nothing cleared if even that finds none
if [ "${SPRBOX:-1}" = 1 ]; then
  python3 - "$B/tools/m3rt/rt_spr.c" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="            Geo o; geo(le, &o);\n"
assert s.count(a)==1
b="""            Geo o; int og;                          /* (Sapphire docs/116: over all lines; none - nothing to clear) */
            { const int yl = spr_ylim, yt = spr_ytop; spr_ylim = SPR_LINES; spr_ytop = 0; og = geo(le, &o); spr_ylim = yl; spr_ytop = yt; }
            if (og) {
"""
s=s.replace(a,b)
a="            const uint16_t m = cols(&o); for (int r = o.y0 >> 4; r <= (o.y1 - 1) >> 4; r++) dirty[r] |= m;\n        }\n"
assert s.count(a)==1
s=s.replace(a,"            const uint16_t m = cols(&o); for (int r = o.y0 >> 4; r <= (o.y1 - 1) >> 4; r++) dirty[r] |= m;\n            }\n        }\n")
open(p,'w').write(s)
PYE
fi
python3 "$B/.dx/tools/m2_machine.py" "$B/gen" > /dev/null
SV=
if [ "${SAVE:-1}" = 1 ]; then
  python3 "$BCS/sdcard/subcpu/merge_sdsave.py" "$B" "$BCS" > "$B/merge_sdsave.log" || { cat "$B/merge_sdsave.log"; exit 1; }
  SV="EDCD_SAVE=1 SDSAVE=1 SDSAVE_OUT=76 SDSAVE_IN=77"; RTX="${RTX:+$RTX }-DSAP_SDSAVE"
fi
# docs/113 (MDP=0 without): MD+ - the EverDrive plays the music from the SD card (Sapphire_EDCD.cue / .bin beside the
# .32X; tools/sap_mdp_cue.py). The BootCamp's mdplus/merge_mdp.py in the build's copy (command 105, the listener's
# route to 0x03F7FA), MDP=1 M1MDP=1 to its build (used when there is no MD+: the program's test then answers "drive");
# with MD+ the launcher never starts the Sega CD - docs/114, NOSUB below; the program (eng.c SAP_MDP) sends the
# game's play / stop as MD+ commands when MD+ answers "RATE", the drive's commands 45 / 54 otherwise.
MDPV=
if [ "${MDP:-1}" = 1 ]; then
  python3 "$BCS/mdplus/merge_mdp.py" "$B" > "$B/merge_mdp.log" || { cat "$B/merge_mdp.log"; exit 1; }
  # (its three words in words: krikzz's mdp.sv takes only a word write - we_lo and we_hi both. merge_mdp's CHILLY_RV_MEMCPY
  #  copies bytes unless the listener is built M1WORDS=1, which would also put every other copy - the SD save's - in words;
  #  SAFE_CART_XFER_W is words for this copy alone, by the same route: m1_xfer, m1_cart's MDP line, m1_rvcpy. ares saw no
  #  command with the bytes)
  python3 - "$B/stack/subcpu/main.c" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a = "do_md_cmd3(MD_CMD_CHILLY_RV_MEMCPY, 0x400000 + 0x03F7FA, 0x200000, 6);"
assert s.count(a) == 1
s = s.replace(a, "do_md_cmd3(MD_CMD_SAFE_CART_XFER_W, 0x200000, 0x400000 + 0x03F7FA, 6);   /* (Sapphire docs/113: words) */")
open(p, 'w').write(s)
PYE
  (cd "$B" && python3 tools/check_boot.py --update > /dev/null) || { echo "*** check_boot --update after the MD+ word copy"; exit 1; }
  MDPV="MDP=1 M1MDP=1"; RTX="${RTX:+$RTX }-DSAP_MDP"
fi
python3 "$REPO/tools/sap_files.py" "$W/disc/sapphire.cue" "$W/sys/syscard3.pce" "$B/saeng/cd" > /dev/null
rm -f "$B/saeng/cd/SYSCARD.BIN"
if [ -n "$MUSIC" ]; then
  mkdir -p "$B/saeng/music"
  for n in 1 3 4 5 6 7 8 9 10 11 12 13 14 15 16; do
    d=$([ $n = 1 ] && echo 2 || echo $n); cp "$MUSIC/Track $(printf %02d $n).wav" "$B/saeng/music/Track$(printf %02d $d).wav"
  done
fi
# docs/113: the music path (GOT_AUDIO: the game's CD-DA followed - commands 45 / 54, or MD+) is on in every build now, MUSIC=
# or not: v38-v40 were built without MUSIC= and so had no music at all (v37 had it). AUDIO=0: without (ares comparisons with
# docs/103-112's numbers, which were measured without it).
[ "${AUDIO:-1}" = 1 ] && RTX="${RTX:+$RTX }-DGOT_AUDIO"
cd "$B"
[ "${SND:-1}" = 1 ] && RTX="${RTX:+$RTX }-DGOT_SND $([ "${ADPCM:-1}" = 1 ] && echo -DSAP_ADPCM || echo -DSAP_NO_ADPCM)"
[ "${MENU:-1}" = 1 ] && RTX="${RTX:+$RTX }-DGOT_MENU"
# docs/109 (EVENPACE=1, off: measured worse): an even pace - each picture on for the same number of frames (main.c SAP_PACE)
[ "${EVENPACE:-0}" = 1 ] && RTX="${RTX:+$RTX }-DSAP_PACE"
VER=${VER:-$(cat "$REPO/tools/VERSION")}   # (docs/72: the kit's version - on the menu's title and STATUS; tools/VERSION, one more a kit)
RTX="${RTX:+$RTX }-DDX_CRUMBS -DGOT_PACKED -DSAP_CDFADE -DSPR_YLIM -DGOT_VER=$VER"
[ "${TIMES:-1}" = 1 ] && RTX="$RTX -DSAP_TIMES"   # (docs/119: STATUS shows the master's time - reading, drawing, cells, waiting; TIMES=0 without)
# docs/79 (the owner, 16 Nov: "You can control of the stack now"; in the build's copy only, VSWRAP=0 without; with docs/80's VSTOP it cures the jump): VSPLIT's
# hint_vs puts the top entry's V back at the H interrupt of line 224. When that interrupt is taken after the next
# picture's first lines began (the vertical blank's work at level 6 ran past the blank), the top was never put back:
# the whole playfield at the status bar's V for one picture (ares: 1-2 in 600 frames of stage 1; the console: one in
# 20-30 s). Now a line number lower than the last one seen = a picture begun without that service: the top entry then.
[ "${VSWRAP:-1}" = 1 ] && python3 - "$B/stack/subcpu/hw_md.s" <<'PYE'
import sys
p = sys.argv[1]; s = open(p).read()
def rep(a, b):
    global s
    assert s.count(a) == 1, a
    s = s.replace(a, b)
rep("""2:
        move.w  #1,2(a1)                | back to the top entry
        moveq   #0,d2
        bra.b   3f
1:
        move.w  2(a1),d2                | vs_pos
""", """2:
        clr.w   136(a1)                 | (Sapphire docs/79: vs_last - no line of the next picture seen yet)
22:
        move.w  #1,2(a1)                | back to the top entry
        moveq   #0,d2
        bra.b   3f
1:
        cmp.w   136(a1),d0              | (Sapphire docs/79) a line before the last one seen: a new picture, and the
        move.w  d0,136(a1)              | interrupt of line 224 was not taken in the blank - the top entry now
        blo.b   22b
        move.w  2(a1),d2                | vs_pos
""")
rep("""        .long   0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0     | list 1
.endif                                      | DX-VSPLIT end""", """        .long   0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0     | list 1
        .word   0, 0                    | (Sapphire docs/79: vs_last, at 136)
.endif                                      | DX-VSPLIT end""")
open(p, 'w').write(s)
PYE
# docs/80 (VSTOP=0 without; the build's copy of the stack only): fb_vrun - the swap's kept runs at the vertical blank -
# reads VSRAM 0 / 1 back after them and makes that the shown list's top entry (DX's VSSWAP). When the kept runs held no
# VSRAM write (the playfield's V unchanged: most pictures) and hint_vs had not yet put the top back (its line-224
# interrupt behind the blank's, or fb_vrun late via fb_overdue), what it read was the status bar's V: the next picture
# whole at that V (ares: the playfield jumps for a frame, 1-2 in 600 frames of stage 1). Now the shown top is written
# to VSRAM first, so the read-back is the top or what the kept runs wrote, never a split's V.
[ "${VSTOP:-1}" = 1 ] && python3 - "$B/stack/subcpu/hw_md.s" <<'PYE'
import sys
p = sys.argv[1]; s = open(p).read()
a = """fb_vrun:
        movem.l d0-d1/a0-a2,-(sp)
        lea     fb_armed(pc),a0
        clr.w   (a0)
"""
assert s.count(a) == 1
s = s.replace(a, a + """        lea     vs_vars(pc),a0          | (Sapphire docs/80) splits running: the shown top into VSRAM before the kept
        tst.w   (a0)                    | runs, so the read-back after them is never a split's V
        beq.b   18f
        move.w  4(a0),d0
        move.l  8(a0,d0.w),d1
        move.w  #0x8F02,0xC00004
        move.l  #0x40000010,0xC00004
        move.l  d1,d0
        lsr.l   #8,d0
        lsr.l   #2,d0
        andi.w  #0x3FF,d0
        move.w  d0,0xC00000
        andi.w  #0x3FF,d1
        move.w  d1,0xC00000
18:
""")
open(p, 'w').write(s)
PYE
# docs/89 (PAIRSH=0 without; the build's copy of the stack only): command 79's op 1 - the pairs journalled into the 32X's
# frame buffer after a swap - ran with level 4 masked (the dispatcher's level for the routines that touch the VDP), but
# it touches no VDP: the H interrupt of line 223 (the top's V put back after the status bar's split) waited behind it,
# and the next picture's first lines were drawn at the status bar's V (the playfield jumps for one picture: ares, v23,
# stage 1: 8 in 7,000 frames). Now the pairs run with the H interrupt let in, and the waits for the display before the
# swap (a list that ends in a blank waited there with the H interrupt held, through line 223).
[ "${PAIRSH:-1}" = 1 ] && python3 - "$B/stack/subcpu/hw_md.s" <<'PYE'
import sys
p = sys.argv[1]; s = open(p).read()
a = """        lea     fb_jrn_n(pc),a3         | the commit, after its runs: the pairs kept into the frame buffer (the
        move.w  (a3),d0                 | one the SH2 draws in next: the swap has been)
        beq.w   12f
"""
assert s.count(a) == 1
s = s.replace(a, a + """        move.w  #0x2300,sr              | (Sapphire docs/89) no VDP here: the H interrupt let in
""")
a = """16:
        btst    #3,0xC00005             | (the list ended in a vertical blank: wait for the display first, so the
"""
assert s.count(a) == 1
s = s.replace(a, """        move.w  #0x2300,sr              | (Sapphire docs/89) the list's runs done, no VDP address in use: the H
                                        | interrupt let in while this waits for the display (line 223's top)
""" + a)
open(p, 'w').write(s)
PYE
# docs/90 (ARMWAIT=0 without; the build's copy of the stack only): a command 79 that came while the last one's kept runs
# still waited for their vblank (armed: the 32X swaps there) ran them at once - in the middle of the picture, before the
# 32X showed theirs (ares, v24, stage 1: in 1,690 of 7,000 frames, from line 0 to 222). The plane's new rows, its V and
# colours changed under the beam with the H interrupt held (level 7): the console's pictures with their lower part
# displaced and the status bar garbage. Now the command waits for that vblank first (the interrupts in: vblank_int runs
# the kept runs there), up to ~2.5 frames; then as before. And a swap found done already while the picture is being drawn
# arms its kept runs for the next vblank instead of running them under the beam.
[ "${ARMWAIT:-1}" = 1 ] && python3 - "$B/stack/subcpu/hw_md.s" <<'PYE'
import sys
p = sys.argv[1]; s = open(p).read()
a = """        bsr.w   fb_overdue              | (runs kept for a vblank whose interrupt has not run them: now)
"""
assert s.count(a) == 1
s = s.replace(a, """        move.w  sr,-(sp)                | (Sapphire docs/90) kept runs armed for the coming vblank: wait for it,
        move.w  #0x2300,sr              | the H and V interrupts in (no VDP address in use yet), vblank_int runs
        move.l  #12000,d0               | them as the 32X swaps; ~2.5 frames at most, then fb_overdue as before
        lea     fb_armed(pc),a1
18:
        tst.w   (a1)
        beq.b   19f
        subq.l  #1,d0
        bne.b   18b
19:
        move.w  (sp)+,sr
""" + a)
a = """        bne.b   15f
        bsr.w   fb_vrun                 | shown already (the list ended in a blank): the kept runs now,
        move.w  (sp)+,sr                | and the pairs (the buffer not shown is the one drawn in next)
        bra.w   13f
"""
assert s.count(a) == 1
s = s.replace(a, """        bne.b   15f
        btst    #3,0xC00005             | (Sapphire docs/90) shown already - in the display (ares: 1,641 of 7,000
        beq.b   20f                     | frames, lines 0-222): not under the beam, at the next vblank
        bsr.w   fb_vrun                 | shown already (the list ended in a blank): the kept runs now,
        move.w  (sp)+,sr                | and the pairs (the buffer not shown is the one drawn in next)
        bra.w   13f
20:
        lea     fb_armed(pc),a3
        move.w  #1,(a3)
        move.w  (sp)+,sr
        bra.w   13f
""")
open(p, 'w').write(s)
PYE
# docs/103 (LISTVS=0 without; the build's copy of the stack only): the V splits in command 79's list. A list op 0x5nnn holds
# n words, triples [index][entry high][entry low] as command 78's arguments (index bit 15: the commit, count in its low
# bits): fb_list calls set_vs_line for each, as the command would. The SH2 used to send them by command 78 right after
# each swap - two round trips, ~7 ms a picture, on the path the picture's time is decided by (ares: 115 lines of 262).
# With VSSWAP the commit is taken at the list's own swap (fb_vrun), so the splits still change with the picture.
[ "${LISTVS:-1}" = 1 ] && python3 - "$B/stack/subcpu/hw_md.s" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="""        cmpi.w  #0x4000,d0
        beq.w   10f
"""
assert s.count(a)==1
s=s.replace(a,a+"""        cmpi.w  #0x5000,d0              | (Sapphire docs/103) 0x5nnn: V splits, command 78's triples
        beq.w   30f
""")
a="""4:
        move.w  (a0)+,(a2)              | 0x2nnn: data
        dbra    d1,4b
        bra.w   2b
"""
assert s.count(a)==1
s=s.replace(a,a+"""30:
        cmpi.l  #1,d3
        beq.w   9f                      | (none inside the commit's runs)
31:
        moveq   #0,d0
        move.w  (a0)+,d0                | the index (bit 15: the commit, its count below)
        move.l  (a0)+,d2                | the entry
        movem.l d1/a0-a1,-(sp)
        move.l  d2,-(sp)
        move.l  d0,-(sp)
        bsr.w   set_vs_line             | (as command 78: into the list not shown; the commit taken at the swap)
        addq.l  #8,sp
        movem.l (sp)+,d1/a0-a1
        subq.w  #3,d1
        bpl.b   31b
        bra.w   2b
""")
open(p,'w').write(s)
PYE
[ "${LISTVS:-1}" = 1 ] && RTX="$RTX -DSAP_LISTVS"
# docs/104 (HWINDUE=0 without; the build's copy of the stack only): HWIN lets VSPLIT's H interrupt in before each of a list's
# control runs. The interrupt is set for every line, so one was pending at nearly every run in the display: hint_vs taken
# for a line with nothing to do, ~250 68000 cycles a run (ares, stage 1: a map entry - control run and one data word - took
# a line; a list of 150 entries ran from line 54 into the blank and its swap waited a frame). Now let in only when a split
# is due (the line about to be drawn at or past the next entry's) or in the blank (line 224's work): what HWIN took
# before at the first run after it was due, taken there still.
[ "${HWINDUE:-1}" = 1 ] && python3 - "$B/stack/subcpu/hw_md.s" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="""        cmpi.w  #0x1000,d0
        bne.b   19f
        move.w  #0x2300,sr
        move.w  #0x2400,sr
19:
"""
assert s.count(a)==1
s=s.replace(a,"""        cmpi.w  #0x1000,d0
        bne.b   19f
        lea     vs_vars(pc),a3          | (Sapphire docs/104) only when a split is due, or in the blank
        move.w  0xC00008,d2
        lsr.w   #8,d2
        addq.w  #1,d2                   | the line about to be drawn (as hint_vs reckons it)
        cmpi.w  #224,d2
        bhs.b   28f
        move.w  2(a3),d0                | vs_pos
        cmp.w   (a3),d0
        bhs.b   19f                     | no split left in this picture
        lsl.w   #2,d0
        add.w   4(a3),d0
        move.l  8(a3,d0.w),d0
        swap    d0
        lsr.w   #4,d0                   | its line
        cmp.w   d0,d2
        blo.b   19f                     | not yet
28:
        move.w  #0x2300,sr
        move.w  #0x2400,sr
19:
""")
open(p,'w').write(s)
PYE
# docs/124 (SPLITWAIT=0 without; with HWINDUE): the score bar's top edge jumped a line in 496 of 14,232 frames of the
# owner's v45 video (docs/119). The window above is open only at a list's control runs. When the split falls at the end
# of the line being drawn (the line about to be drawn = the split's), its H interrupt is not pending yet: the window
# passed empty, and the next control run could come after the line had begun - the split a line late. Now the list waits
# there, interrupts in, until hint_vs has taken that split (vs_pos moves) - at most about three lines, one or two splits
# a picture. A split already late (past its line) is let in at once, as before. The console decides: ares shows no jump
[ "${HWINDUE:-1}" = 1 ] && [ "${SPLITWAIT:-1}" = 1 ] && python3 - "$B/stack/subcpu/hw_md.s" <<'PYE'
import sys
p=sys.argv[1]; s=open(p).read()
a="""        cmp.w   d0,d2
        blo.b   19f                     | not yet
28:
        move.w  #0x2300,sr
        move.w  #0x2400,sr
19:
"""
assert s.count(a)==1
s=s.replace(a,"""        cmp.w   d0,d2
        blo.b   19f                     | not yet
        bhi.b   28f                     | (Sapphire docs/124) already past its line: let it in now
        move.w  2(a3),d0                | (docs/124) the split falls at this line's end: wait for its H interrupt,
        move.w  #0x2300,sr              | interrupts in, until hint_vs has taken it (vs_pos moves; ~3 lines at most)
        moveq   #47,d2
27:
        cmp.w   2(a3),d0
        bne.b   26f
        dbra    d2,27b
26:
        move.w  #0x2400,sr
        bra.b   19f
28:
        move.w  #0x2300,sr
        move.w  #0x2400,sr
19:
""")
open(p,'w').write(s)
PYE
{ [ "${VSWRAP:-1}" = 1 ] || [ "${VSTOP:-1}" = 1 ] || [ "${PAIRSH:-1}" = 1 ] || [ "${ARMWAIT:-1}" = 1 ] || [ "${LISTVS:-1}" = 1 ] || [ "${HWINDUE:-1}" = 1 ]; } && (cd "$B" && python3 tools/check_boot.py --update-genplane > /dev/null)   # (the copy's own sums: its build.sh checks them)
# SPREAD=1: docs/72's merge_fresh (tools/sap_bg2.patch, BG2_SPREAD) - better on the PC harness's windows (2.23 % against 3.24 %),
# worse over the whole recording in ares (mean 5.49 % against 4.89 %): off. It needs SDRAM (saeng/Makefile SPR_BC 228).
[ "${SPREAD:-0}" = 1 ] && RTX="$RTX -DBG2_SPREAD"
[ "${LNMARK:-0}" = 1 ] && RTX="$RTX -DSAP_LNMARK"   # (docs/73: the core's sprite line marks - off: bad on the console)
# V10PIC=1 (the default from v17, docs/81): v10's picture reading (eng_sync) and no copy-on-write of the plane's tiles
# (sap_bg3.patch off): the owner saw v10's intro on the console as the best; v11-v16's changes there measured better in
# ares only. V10PIC=0: v16's.
[ "${V10PIC:-1}" = 1 ] && RTX="$RTX -DSAP_V10PIC"
[ -n "${SLOW:-}" ] && RTX="$RTX -DSAP_SLOW=$SLOW"
[ -n "${TRACE:-}" ] && RTX="$RTX -DSAP_TRACE"   # (docs/84: diagnostic builds only - each picture's steps timed, for --dump-sdram)
[ -n "${RTX_X32ALL:-}" ] && RTX="$RTX -DSAP_X32ALL"
[ -n "${RTX_X32ALL:-}" ] && [ "${X32SPR:-1}" = 1 ] && RTX="$RTX -DSAP_X32SPR"   # (docs/116: a new screen drawn by the 32X with sprites on it too; X32SPR=1)
[ -n "${RTX_COLNOW:-}" ] && RTX="$RTX -DSAP_COLNOW"
[ -n "${RTX_BLACK:-}" ] && RTX="$RTX -DSAP_BLACK"
[ -n "${RTX_STABLE:-}" ] && RTX="$RTX -DSAP_STABLE"
[ -n "${FREELESS:-}" ] && RTX="$RTX -DSAP_FREE_LESS=$FREELESS"   # (docs/97: ares only - the cover's room less n 32X palettes, as a second player's sprites take them; never a kit)
[ "${COVER:-1}" = 1 ] && RTX="$RTX -DSAP_COVER"   # (docs/86: palettes placed again drawn by the 32X while the plane is rewritten; COVER=0 without)
[ "${REPL:-0}" = 1 ] && RTX="$RTX -DSAP_REPL"   # (docs/86: a re-placement's rest at once, not paced - tried, not needed in ares; REPL=1 to have it)
[ "${QUIET:-0}" = 1 ] && RTX="$RTX -DSAP_QUIET"   # (docs/82: tried, no gain measured - off)   # (docs/82: test builds - the console's pace in ares; never in a kit)
PV=; [ "${PADVB:-1}" = 1 ] && { PV="PADVB=1"; RTX="$RTX -DSAP_PADVB"; }   # (docs/67: the pad at every blank - COMM4 / COMM6 the stack's then,
                                                                           #  so ares's logs have no engine frame: PADVB=0 for the comparison runs)
env PACKED=1 EDCD_PACKED=1 EDCD_W0=15 GEN="$B/gen" ENG=1 MARKS=1 SPR=1 PACE=1 BG=1 SEC=2 CDR=1 RT_LEAVE_ASM=0 ${RTX:+RTX="$RTX"} X32=${X32:-1} \
    GAME=saeng DISC_NAME=SAPENG CART=16 M1PAGE=1 EDCD=1 FBCART=1 CDRING=1 GENPLANE=1 VSPLIT=1 FBVDP=1 STREAM=1 CARTW=1 CDFADE=1 \
    $([ "${VSS:-1}" = 1 ] && echo VSSWAP=1 HWIN=1) $SV $PV $MDPV \
    ROOTDIR=/opt/toolchains/sega bash build.sh > "$B/build.log" 2>&1 || { tail -20 "$B/build.log"; exit 1; }
python3 "$REPO/tools/sap_pack.py" "$B/edboot/EDCD.32X" "$B/stack/subcpu/ROMS/GAME.32X" "$W/track02.pak" "$B/saeng/cd/SAPFWTAB.BIN" \
    "$W/sys/syscard3.pce" -o "$B/edboot/SAPENG_PK.32X"
# docs/114 (NOSUB=0 without; needs MDP=1): Dracula X's MD+ launcher (its docs/257, tools/mdplus/): MD+ answers -> the
# listener runs on its own (no Sub-CPU: it answers the SH2s' commands itself), the Sega CD is never started
if [ "${MDP:-1}" = 1 ] && [ "${NOSUB:-1}" = 1 ]; then
  bash "$REPO/tools/mdplus/build_nosub.sh" "$B" "$B/edboot/SAPENG_PK.32X" "$B/edboot/SAPENG_NS.32X" 15 || exit 1
  mv "$B/edboot/SAPENG_NS.32X" "$B/edboot/SAPENG_PK.32X"
fi
echo "the disc: $B/disc/SAPENG.cue; the packed launcher: $B/edboot/SAPENG_PK.32X (the program $(stat -c %s "$B/stack/subcpu/ROMS/GAME.32X") bytes)"
