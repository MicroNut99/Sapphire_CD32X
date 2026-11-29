| (Sapphire CD32X docs/114: taken unchanged from Dracula X CD32X tools/mdplus/mdp_stub.s, MicroNut99/DraculaX_32X f458cd7, its docs/257)
| mdp_stub.s - Dracula X CD32X docs/257: the launcher's turn-off to the listener without a Sub-CPU.
| tools/mdplus/build_mdp.sh assembles it at 0x880000 + STUB_AT and puts it into the launcher past its last byte; the
| launcher's "move.w #0xED01,0xA1512C" in front of its Sega CD check (edcd_md.s step 3) becomes a jump here.
| MD+ answers ("RATE")      -> the listener on its own (hw_md.s DX_NOSUB) from 0xFF1000; the Sega CD is never started
|                              (BootCamp docs/14: its start writes 0xA12000, which puts MD+ in its Mega-CD mode)
| no MD+, a Sega CD         -> back into the launcher: the Sega CD and the disc, as before
| no MD+ and no Sega CD     -> the listener on its own too (it was the blue screen): the game without CD music
        .text
        .global _start
_start:
        move.w  #0xED01,0xA1512C        | (the launcher's own, moved here)
        lea     blob(pc),a0
        lea     0xFF1000,a1
        move.w  #(blob_end-blob)/2-1,d0
1:
        move.w  (a0)+,(a1)+
        dbra    d0,1b
        jsr     0xFF1004                | ns_probe: d0 = 1 when MD+ answers (RV = 1 inside: it runs from work RAM)
        tst.w   d0
        bne.b   2f
        cmpi.l  #0x53454741,0x400100    | "SEGA": the Sega CD's BIOS
        bne.b   2f
        jmp     BACK                    | the launcher's Sega CD check, as it was
2:
        jmp     0xFF1000
        .align  2
blob:
        .incbin "nosub_blob.bin"
        .align  2
blob_end:
