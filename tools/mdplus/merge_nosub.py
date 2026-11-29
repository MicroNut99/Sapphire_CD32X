#!/usr/bin/env python3
# (Sapphire CD32X docs/114: taken unchanged from Dracula X CD32X tools/mdplus/merge_nosub.py, MicroNut99/DraculaX_32X f458cd7, its docs/257)
"""merge_nosub.py <the build's COPY of the BootCamp> - Dracula X CD32X without a Sub-CPU: the listener on its own (docs/257)

    python3 tools/mdplus/merge_nosub.py /home/claude/work/bcm2

Patches the COPY's stack/subcpu/hw_md.s (the BootCamp itself is never edited; the owner's terms, docs/232). Every
change is inside `.ifdef DX_NOSUB`: without `--defsym DX_NOSUB=1` the file assembles byte for byte as before
(tools/mdplus/build_nosub.sh checks it against the listener in the launcher).

With DX_NOSUB the listener (the 68000 program the stack runs at 0xFF1000) needs no Sega CD: it starts at ns_start,
does what the Sub-CPU's main.c does at its start (md_init_hw, init_32x, COMM4 = 0x1234, COMM10 0x0AAA -> 0x0BBB) and
then answers the SH2s' commands from COMM0 itself, with the listener's own routines - the ones the Sub-CPU calls:

  79          fb79_direct (as FB79: the Genesis VDP from the frame buffer)
  78          set_vs_line (the V splits)
  101         safe_cart_xfer_w, 4 KB at a time (the frame buffer into the cart)
  68          safe_cart_xfer's page byte (m1_page: the EverDrive's banks)
  76 77       the 4 KB buffer <-> a piece of the EverDrive's save bank (m1_cart's M1SAVE route; a read is m1_cart's
              own blocks, ns_rd4k: m1_xfer knows no read into work RAM); 0x201 / 0
  57 58       a word of the 4 KB buffer (work RAM 0xFFA000)
  48          COMM8 = pad 1, COMM10 = the blanks counted (the effect number is dropped: no PCM chip)
  52          the Genesis display on / off
  45 54 104   the music, as MD+ commands: 45 -> 0x12tt (0x11tt once), 54 -> 0x1300, 104 to nothing -> 0x13nn (pause,
              faded over nn 75ths of a second); after such a fade, 104 to full -> 0x15FF (the volume) and 0x1400 (on
              again) if the play is still on, and the next 45 -> 0x15FF first
  105         COMM2 = an MD+ command as it is; COMM12 = 0x4D50 (the BootCamp's, ledger section 40)
              (no MD+ - a console with no Sega CD and no .cue: none of the four writes anything, 105 answers 0)
  38          COMM8L = 0 (no file); 53 56 59: COMM12 = 0; 91: COMM12 = 1 (no disc)
  anything else: COMM0 cleared
The vertical blank's handler keeps the pad and the blank count in the listener's own words, and nothing here reads or
writes the Sega CD's registers (0xA12000-: a write to 0xA12000 puts MD+ in its Mega-CD mode, BootCamp docs/14).
The MD+ commands are sent as OutRun CD32X's no-Sega-CD program sends them (BootCamp mdplus/merge_nocd.py, run on the
console 24 Nov 2026): RV = 1 and no interrupt, wait while 0x03F7FE reads non-zero (here up to about 30 ms, not 1),
then CD54, 0000 and the command at 0x03F7FA. The game parks the SH2s for them (its ed_cmd), as for every command that sets RV.
"""
import os, sys

def die(m): sys.exit("*** merge_nosub: " + m)

def sub(t, old, new):
    if t.count(old) != 1: die("not in the file exactly once (%d):\n%s" % (t.count(old), old))
    return t.replace(old, new)

EDITS = [
("""md_start:
        move.l  #0,0xA12010
""", """md_start:
.ifdef DX_NOSUB                             | DX-NOSUB begin
        bra.w   ns_start                | (no Sub-CPU: the listener on its own, at this file's end)
        bra.w   ns_probe                | + 4: is MD+ there? (called by the launcher)
.endif                                      | DX-NOSUB end
        move.l  #0,0xA12010
"""),
("""        move.w  a1,0xA12006             | the H-INT vector's low word -> hint_vs
""", """.ifndef DX_NOSUB                            | DX-NOSUB begin (nothing of the Sega CD's is written)
        move.w  a1,0xA12006             | the H-INT vector's low word -> hint_vs
.endif                                      | DX-NOSUB end
"""),
("""        pea     0.w
        bsr.w   get_pad
        addq.l  #4,sp
        move.w  d0,0xA12018
.ifdef DX_PADVB                             | DX-PADVB begin
""", """        pea     0.w
        bsr.w   get_pad
        addq.l  #4,sp
.ifdef DX_NOSUB                             | DX-NOSUB begin
        lea     ns_pad(pc),a0
        move.w  d0,(a0)
.else                                       | DX-NOSUB else
        move.w  d0,0xA12018
.endif                                      | DX-NOSUB end
.ifdef DX_PADVB                             | DX-PADVB begin
"""),
("""        pea     1.w
        bsr.w   get_pad
        addq.l  #4,sp
        move.w  d0,0xA1201A

        move.l  0xA1201C,d0
        addq.l  #1,d0
        move.l  d0,0xA1201C
        btst    #0,0xA15101             /* HW7: only once the 32X is on (ADEN bit) */
""", """.ifdef DX_NOSUB                             | DX-NOSUB begin
        lea     ns_ticks(pc),a0
        addq.l  #1,(a0)
.else                                       | DX-NOSUB else
        pea     1.w
        bsr.w   get_pad
        addq.l  #4,sp
        move.w  d0,0xA1201A

        move.l  0xA1201C,d0
        addq.l  #1,d0
        move.l  d0,0xA1201C
.endif                                      | DX-NOSUB end
        btst    #0,0xA15101             /* HW7: only once the 32X is on (ADEN bit) */
"""),
("""        move.w  0xA12000,d0
        ori.w   #0x0100,d0
        move.w  d0,0xA12000
vb_out:
""", """.ifndef DX_NOSUB                            | DX-NOSUB begin (no Sub-CPU to interrupt; 0xA12000 is never written)
        move.w  0xA12000,d0
        ori.w   #0x0100,d0
        move.w  d0,0xA12000
.endif                                      | DX-NOSUB end
vb_out:
"""),
("""        .align  4
md_init_end:
""", r""".ifdef DX_NOSUB                             | DX-NOSUB begin
| ---------------------------------------------------------------------------------------------------------------
| DX-NOSUB (Dracula X CD32X docs/257): the listener without a Sub-CPU. The launcher copies this program to 0xFF1000
| and jumps to it when MD+ answers (or no Sega CD is there); position independent, as the rest.
        .equ    NS_BUF, 0xFFA000        | the 4 KB buffer of commands 57 / 58 (the Sub-CPU's bram_buf)
        .equ    NS_CHK, 0xFFB000        | 4 KB: a save piece read back
        .align  2
ns_start:
        move.w  #0x2700,sr
        lea     0xFFFD00,sp
        move.w  #0xED10,0xA1512C        | STATE: on without the Sub-CPU
        move.b  #1,0xA15107             | window 0 = the program's bank, as EDCD's w0_move leaves a packed launcher:
        move.w  #1,0xA130F2             | RV = 1 for the registers, W off
        move.w  #OL_M1CTRL0_W0,0xA130F0
        move.b  #0,0xA15107
        lea     NS_BUF,a0
        move.w  #2047,d0
1:
        clr.w   (a0)+
        dbra    d0,1b
        bsr.w   ns_probe                | MD+ there? (the launcher's probe opened it) - without it no command
        lea     ns_on(pc),a0            | here ever sets RV for the music: the game sends those unparked then
        move.b  d0,(a0)
        bsr.w   md_init_hw              | (the VDP, the font, the vertical blank's handler; interrupts on)
        | init_32x's cartridge-boot steps (the 32X is on already), without its texts and without its two waits for
        | "M_OK" / "S_OK" (the SH2 loader has cleared them long before: the waits only ran out, about 10 s)
        move.w  #0x2700,sr
        lea     0xA15000,a0
        moveq   #0,d0
3:
        bclr    #7,0x0100(a0)
        bne.b   3b
        move.w  d0,0x0102(a0)
        move.w  d0,0x0104(a0)
        move.w  d0,0x0106(a0)
        move.l  d0,0x0108(a0)
        move.l  d0,0x010C(a0)
        move.w  d0,0x0110(a0)
        move.w  d0,0x0130(a0)
        move.w  d0,0x0132(a0)
        move.w  d0,0x0138(a0)
        move.w  d0,0x0180(a0)
        move.w  d0,0x0182(a0)
4:
        bclr    #0,0x018B(a0)
        bne.b   4b
        bsr.w   ns_fbclr
5:
        bset    #0,0x018B(a0)
        beq.b   5b
        bsr.w   ns_fbclr
6:
        bclr    #0,0x018B(a0)
        bne.b   6b
        moveq   #0x7F,d1
        lea     0xA15200,a1
7:
        move.l  d0,(a1)+
        dbra    d1,7b
8:
        bset    #7,0x0100(a0)
        beq.b   8b
        moveq   #0,d7
        move.l  d0,0x0120(a0)
        move.l  d0,0x0124(a0)
        move.w  #0x2000,sr
        move.w  #0x1234,0xA15124        | as main.c: COMM4, then the SH2 loader's 0x0AAA answered
2:
        cmpi.w  #0x0AAA,0xA1512A
        bne.b   2b
        move.w  #0x0BBB,0xA1512A
ns_loop:
        move.w  #0x2000,sr
        move.w  0xA15120,d0
        beq.b   ns_loop
        cmp.w   0xA15120,d0             | (twice the same: HW10)
        bne.b   ns_loop
        cmpi.w  #79,d0
        bne.b   1f
        bsr.w   fb79_direct             | (it clears COMM0 itself)
        bra.b   ns_loop
1:
        move.w  0xA15122,d6             | COMM2
        andi.w  #0x00FF,d0              | (48's high byte: an effect number - no PCM chip)
        lea     ns_tab(pc),a0
2:
        move.w  (a0)+,d1
        beq.b   ns_done                 | not known: COMM0 cleared
        move.w  (a0)+,d2
        cmp.w   d1,d0
        bne.b   2b
        lea     ns_tab(pc),a0
        jsr     0(a0,d2.w)
ns_done:
        move.w  #0,0xA15120
        bra.b   ns_loop
ns_fbclr:
        moveq   #-1,d1
        lea     0x840000,a1
1:
        move.w  d0,(a1)+
        dbra    d1,1b
        rts
| is MD+ there? d0 = 1 when it answers "RATE" (BootCamp mdplus/merge_nocd.py nocd_probe, as it is)
ns_probe:
        move.w  sr,-(sp)
        move.w  #0x2700,sr
        move.b  #1,0xA15107             | RV: the cart at 0x000000 (this runs from work RAM)
        move.w  #0xCD54,0x03F7FA
        move.w  0x03F7F6,d1
        swap    d1
        move.w  0x03F7F8,d1
        move.b  #0,0xA15107
        moveq   #0,d0
        cmpi.l  #0x52415445,d1          | "RATE"
        bne.b   1f
        moveq   #1,d0
1:
        move.w  (sp)+,sr
        rts
ns_tab:
        .word   48, ns_48 - ns_tab,  52, ns_52 - ns_tab,  57, ns_57 - ns_tab,  58, ns_58 - ns_tab
        .word   78, ns_78 - ns_tab,  101, ns_101 - ns_tab,  68, ns_68 - ns_tab
        .word   76, ns_76 - ns_tab,  77, ns_77 - ns_tab
        .word   45, ns_45 - ns_tab,  54, ns_54 - ns_tab,  104, ns_104 - ns_tab,  105, ns_105 - ns_tab
        .word   38, ns_38 - ns_tab,  53, ns_zero - ns_tab,  56, ns_zero - ns_tab,  59, ns_zero - ns_tab
        .word   91, ns_91 - ns_tab
        .word   0

ns_48:                                  | COMM8 = pad 1 (the vertical blank's copy), COMM10 = the blanks counted
        move.w  ns_pad(pc),d0
        swap    d0
        move.w  ns_ticks+2(pc),d0
        move.l  d0,0xA15128
        rts
ns_52:                                  | the Genesis display on / off
        move.w  #0x8134,d0
        btst    #0,d6
        beq.b   1f
        move.w  #0x8174,d0
1:
        move.w  d0,0xC00004
        rts
ns_57:
        andi.w  #0x07FF,d6
        add.w   d6,d6
        lea     NS_BUF,a0
        move.w  0(a0,d6.w),0xA15128
        rts
ns_58:
        andi.w  #0x07FF,d6
        add.w   d6,d6
        lea     NS_BUF,a0
        move.w  0xA15128,0(a0,d6.w)
        rts
ns_78:                                  | set_vs_line(COMM2, COMM8L), the H interrupt masked as the dispatcher has it
        move.l  0xA15128,-(sp)
        moveq   #0,d0
        move.w  d6,d0
        move.l  d0,-(sp)
        move.w  #0x2400,sr
        bsr.w   set_vs_line
        move.w  #0x2000,sr
        addq.l  #8,sp
        rts
ns_101:                                 | the frame buffer into the cart (main.c FBCART-1): 4 KB at a time, in words
        movem.l d2-d5,-(sp)
        moveq   #0,d2
        move.w  d6,d2
        lsl.l   #4,d2                   | d2 = the frame buffer offset
        move.l  0xA15128,d0
        move.l  d0,d3
        andi.l  #0x00FFFFFF,d3          | d3 = the cart offset
        swap    d0
        lsr.w   #8,d0
        andi.l  #15,d0
        addq.l  #1,d0
        moveq   #11,d1
        lsl.l   d1,d0
        move.l  d0,d4                   | d4 = the length
        moveq   #1,d5                   | (refused)
        btst    #0,d3
        bne.b   9f
        move.l  d3,d0
        add.l   d4,d0
        cmpi.l  #0x3F0000,d0
        bhi.b   9f
        move.l  d2,d0
        add.l   d4,d0
        cmpi.l  #0x20000,d0
        bhi.b   9f
        addi.l  #0x840000,d2
        move.w  #0x2400,sr
1:
        move.l  d4,d0
        cmpi.l  #0x1000,d0
        bls.b   2f
        move.l  #0x1000,d0
2:
        move.l  d0,d5
        move.l  d5,-(sp)                | (src, dst, len)
        move.l  d3,-(sp)
        move.l  d2,-(sp)
        bsr.w   safe_cart_xfer_w
        lea     12(sp),sp
        add.l   d5,d2
        add.l   d5,d3
        sub.l   d5,d4
        bhi.b   1b
        move.w  #0x2000,sr
        moveq   #0,d5
9:
        move.w  d5,0xA1512C
        movem.l (sp)+,d2-d5
        rts
ns_68:                                  | window 1's page (main.c CART-1): one byte to 0xA130F2 through m1_page
        moveq   #0,d5
        cmpi.w  #1,d6
        blo.b   9f
        cmpi.w  #7,d6
        bhi.b   9f
        lea     ns_tmp(pc),a0
        move.b  d6,(a0)
        pea     1.w
        pea     0xA130F2
        move.l  a0,-(sp)
        move.w  #0x2400,sr
        bsr.w   safe_cart_xfer
        move.w  #0x2000,sr
        lea     12(sp),sp
        moveq   #1,d5
9:
        move.w  d5,0xA1512C
        rts
ns_76:                                  | the 4 KB buffer -> piece COMM2 of the save bank, read back and compared
        moveq   #0,d5
        cmpi.w  #64,d6
        bhs.b   9f
        bsr.w   ns_piece
        move.w  #0x2400,sr
        pea     0x1000.w                | chilly_rv_memcpy(dst, src, len)
        pea     NS_BUF
        move.l  d4,-(sp)
        bsr.w   chilly_rv_memcpy
        lea     12(sp),sp
        movea.l d4,a0
        lea     NS_CHK,a1
        bsr.w   ns_rd4k
        move.w  #0x2000,sr
        lea     NS_BUF,a0
        lea     NS_CHK,a1
        move.w  #2047,d0
1:
        cmpm.w  (a0)+,(a1)+
        dbne    d0,1b
        bne.b   9f
        move.w  #0x0201,d5
9:
        move.w  d5,0xA1512C
        rts
ns_77:                                  | piece COMM2 -> the 4 KB buffer; COMM2 = 0x8000 only asks
        move.w  #0x0201,d5
        cmpi.w  #0x8000,d6
        beq.b   9f
        moveq   #0,d5
        cmpi.w  #64,d6
        bhs.b   9f
        bsr.w   ns_piece
        move.w  #0x2400,sr
        movea.l d4,a0
        lea     NS_BUF,a1
        bsr.w   ns_rd4k
        move.w  #0x2000,sr
        move.w  #0x0201,d5
9:
        move.w  d5,0xA1512C
        rts
| 4 KB from the cart's side (a0, as m1_cart takes it) to work RAM (a1). m1_xfer takes a copy that has no Sega CD side
| as one INTO the cart (the Sub-CPU reads the cart into Word RAM, never into work RAM), so a read is m1_cart's own
| blocks with d4 = 1: 1 KB each, RV = 1 and no interrupt inside, W off.
ns_rd4k:
        movem.l d2-d5/a3,-(sp)
        moveq   #0,d3                   | (bytes, as chilly_rv_memcpy)
        moveq   #1,d4                   | (the cart is the source)
        moveq   #3,d5
1:
        move.l  #1024,d2
        bsr.w   m1_cart
        dbra    d5,1b
        movem.l (sp)+,d2-d5/a3
        rts
ns_piece:                               | d4 = the piece's address as m1_cart's M1SAVE route takes it
        moveq   #0,d4
        move.w  d6,d4
        moveq   #12,d0
        lsl.l   d0,d4
        addi.l  #0x800000,d4
        rts
ns_38:
        move.l  #0,0xA15128             | no file
        rts
ns_zero:
        move.w  #0,0xA1512C
        rts
ns_91:
        move.w  #1,0xA1512C             | refused: no disc
        rts

| the music: MD+ (krikzz mdp.sv; BootCamp ledger section 40)
ns_45:                                  | COMM2 = the track, bit 15 = once
        bsr.w   ns_full                 | (a play after a fade: the volume full first, as the stack's 45 has it)
        lea     ns_mus(pc),a0
        move.b  #1,(a0)                 | a play is on
        move.w  d6,d0
        andi.w  #0x00FF,d0
        ori.w   #0x1200,d0
        tst.w   d6
        bpl.b   1f
        eori.w  #0x0300,d0              | 0x11tt: once
1:
        bra.w   ns_mdp
ns_54:
        lea     ns_mus(pc),a0
        clr.b   (a0)
        move.w  #0x1300,d0
        bra.w   ns_mdp
ns_104:                                 | COMM2 = the volume to go to (0-0x400), COMM8 = the slope (0: at once)
        lea     ns_mus(pc),a0
        tst.w   d6
        bne.b   2f
        tst.b   (a0)                    | to nothing: a pause, faded - of a play that is on and not faded yet
        beq.b   9f
        tst.b   1(a0)
        bne.b   9f
        move.b  #1,1(a0)
        moveq   #0,d0
        moveq   #0,d1
        move.w  0xA15128,d1
        beq.b   1f
        move.l  #1024,d0
        divu.w  d1,d0                   | the steps, 75 a second (docs/193)
        cmpi.w  #255,d0
        bls.b   1f
        move.w  #255,d0
1:
        andi.w  #0x00FF,d0
        ori.w   #0x1300,d0
        bra.w   ns_mdp
2:
        tst.b   1(a0)                   | full again: the volume, and the play on again if one is on
        beq.b   9f
        bsr.w   ns_full
        lea     ns_mus(pc),a0
        tst.b   (a0)
        beq.b   9f
        move.w  #0x1400,d0
        bra.w   ns_mdp
9:
        rts
ns_full:                                | the volume full (0x15FF) if a fade left it at nothing
        lea     ns_mus(pc),a0
        tst.b   1(a0)
        beq.b   1f
        clr.b   1(a0)
        move.w  #0x15FF,d0
        bsr.w   ns_mdp
1:
        rts
ns_105:
        move.w  d6,d0
        bsr.b   ns_mdp
        moveq   #0,d0
        move.b  ns_on(pc),d1
        beq.b   1f
        move.w  #0x4D50,d0
1:
        move.w  d0,0xA1512C
        rts
| d0 = the command. As OutRun CD32X's (mdplus/merge_nocd.py nc_mdp, V38): the registers are bus addresses.
ns_mdp:
        move.b  ns_on(pc),d1
        bne.b   3f
        rts                             | (no MD+: nothing is written, RV stays off)
3:
        move.w  d0,d3
        move.w  #800,d2                 | wait (up to about 30 ms) while it is on the last command: it keeps one more
0:                                      | only. Interrupts are off only while RV is set
        move.w  sr,-(sp)
        move.w  #0x2700,sr
        move.b  #1,0xA15107
        move.w  0x03F7FE,d0
        move.b  #0,0xA15107
        move.w  (sp)+,sr
        tst.w   d0
        beq.b   1f
        moveq   #20,d0
2:
        dbra    d0,2b
        dbra    d2,0b
1:
        move.w  sr,-(sp)
        move.w  #0x2700,sr
        move.b  #1,0xA15107
        move.w  #OL_M1CTRL0_W1,0xA130F0
        move.w  #0xCD54,0x03F7FA
        move.w  #0x0000,0x03F7FC
        move.w  d3,0x03F7FE
        move.w  #OL_M1CTRL0_W0,0xA130F0
        move.b  #0,0xA15107
        move.w  (sp)+,sr
        rts

        .align  2
ns_ticks:
        .long   0                       | the vertical blanks counted
ns_pad:
        .word   0xF000                  | pad 1 as get_pad gives it (the vertical blank's copy)
ns_mus:
        .byte   0, 0                    | a play is on; the volume was faded to nothing
ns_tmp:
        .word   0
ns_on:
        .byte   0, 0                    | MD+ answered at the start
.endif                                      | DX-NOSUB end

        .align  4
md_init_end:
"""),
]

def main():
    if len(sys.argv) != 2: sys.exit(__doc__)
    root = os.path.realpath(sys.argv[1])
    if os.path.exists(os.path.join(root, ".git")): die("that is the BootCamp itself - run it on a copy")
    p = os.path.join(root, "stack", "subcpu", "hw_md.s")
    t = open(p, newline="").read()
    if "DX-NOSUB" in t: die("already merged")
    for old, new in EDITS: t = sub(t, old, new)
    open(p, "w", newline="").write(t)
    print("    merge_nosub: DX_NOSUB in the copy's hw_md.s (nothing assembles without the switch)")

if __name__ == "__main__":
    main()
