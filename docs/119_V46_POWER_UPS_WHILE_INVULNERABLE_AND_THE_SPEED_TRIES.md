# docs/119 - v46: power-ups while INVULNERABLE, and four speed tries (1 Dec 2026)

The owner, of v45 and the video `2026-12-01_09-58-14.mp4`: "cannot pick power ups while invulnerable", then of four
proposals: "1 probably wont work but try it anyway. Make the FPGA do it if you can, Go on everything".
**Kit `console_sd_v46` (Sapphire_EDCD.32X md5 `442a042c...`), UNTESTED on the console.**

## 1. INVULNERABLE with power-ups (fixed in ares)
v45 held CD RAM $A004 at 0. Traced on the PC machine (`ITRACE` now prints opcodes and MPRs): $A004 gates $2018
(made at $688D), and $2018 gates **both** of the game's touch routines - $6BC8 (enemies and items, through CC20 bit 6)
and $6F41 (shots). So the ship could not touch an item either. ($A052, an 88-frame countdown after a respawn, is not
invulnerability - an earlier PC test had misled.)
v46 leaves $A004 alone and clears the hit flag **$A006** (set to $FF at $6D01, read at $424C, where the ship
explodes) from the secondary SH2: in its sound interrupt (every 11.6 ms) and in its idle loop (every ~80 passes),
through the poke port (`snd.c snd_inv`). The master's peeks and pokes and the secondary's share the port: `PK_M` /
`PK_S` (`eng.c pk_lock`). A ship lost all the same is written back (`sap_tick`, every 16 frames).
ares, the stage 1 recording to frame 24,000 with INVULNERABLE on: ships stay at 2, 44,305 pokes, the weapon changes
as items are taken.

## 2. The four tries (ares, stage 1, frames 9,000-15,480, console timing; ares is deterministic: v45 twice 22.4)
| build | pictures a second |
|---|---|
| v45 | 22.4 |
| v46, cells split between the SH2s (`SAP_SPLIT`) | 20.8 |
| v46, packed mixer (`SND_PACKMIX`) | 20.2 |
| v46, old mixer, no timing | 21.3 |
| **v46 as shipped** (old mixer, `SAP_TIMES`) | **20.9** |

- **The 32X cells on both SH2s** (`SAP_SPLIT`, `bgx_draw` lines y0-y1, adaptive middle): slower. The secondary is
  free when the cells start in only 26-47 % of pictures; off by default. The bounds as arguments also cost (fixed
  0-224 again unless `SAP_SPLIT`).
- **Cheaper sound mixing** (`SND_PACKMIX`: left and right in one word, unrolled): the secondary's handler fell from
  20.4 % to 19.1 % of its time, but the picture rate fell (more writes to SDRAM through the cache); off.
- **The score-bar wobble**: the bands sent are constant (line 203, V 31). The jump is the 68000's H interrupt
  (`hint_vs`, command 78 VSPLIT, `stack/subcpu/hw_md.s`) writing VSRAM a line early or late. Not changed; a build-copy
  switch for an A/B kit is the next step.
- **The FPGA**: the core is at 99 % of its logic and has no path to the 32X frame buffer; it cannot take the
  cells or the sprites. Not done.
- v46 is ~1.5 pictures a second below v45 in ares; the master's profile is near the same (bgx_draw 14 -> 15 %, the
  rest within 1 %). Part is code placement (ares moves ±2 a second with layout alone). The console decides.

## 3. Where the console's time goes (new on STATUS)
The console ran v45's stage 1 at 14.3 pictures a second (the video), ares 22.4: ares under-predicts. STATUS now has
`READ` (the picture's VRAM read), `DRAW` (sprites and cells), `CELLS` (the 32X cells among DRAW), `WAIT LIST` (the
secondary's plane list), `SWAP` (waiting for the frame buffer swap), each in % of the master's time (the watchdog
timer, `SAP_TIMES`; `TIMES=0` builds without). A photograph of STATUS in stage 1 tells which to cut next.
Profile in ares (v45, frames 11,000-15,400): master `main` 27 % (17 % waiting for the secondary), `pal_wait` 17 %,
`bgx_draw` 14 %, `spr_clear` 6 %; secondary idle 34 %, sound 20 %, `bg2_frame` 19 %.

## 4. The video 2026-12-01_09-58-14 (v45, stage 1)
14.3 pictures a second; stretches of 8-10 at 50-60, 80-95 and 130-160 s. The score bar's top edge jumps a line in
496 frames (section 2). 2,610 of 14,232 frames move 2+ pixels: some are the game's own scene changes.
