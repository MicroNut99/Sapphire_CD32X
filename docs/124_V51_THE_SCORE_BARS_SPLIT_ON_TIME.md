# docs/124 - v51: the score bar's split on time; the PC Engine manuals applied (8 Dec 2026)

The owner: read every document in `PCECD_ROM\PCEDev`, apply what was learned; then "Go on all" (the three changes
proposed). **Kit `console_sd_v51` (md5 `b3e3959a...`), UNTESTED on the console.** One change: the 68000's wait for
the score bar's split.

## 1. The workspace rebuilt, and checked against v50 byte for byte
The container was new. Rebuilt: the owner's sh-elf GCC 12.1 (`sh-elf-stripped.tar.zst`; every file under `bin/`
and `libexec/` - also `sh-elf/sh-elf/bin` - made executable, or gcc falls back to the system `as`), the m68k stand-in
(Dracula X's `setup_m68k.sh` with GCC 12.1's `lb1sf68.S`), ares main `9a70100` headless, the work folder
(`make_disc.py`, `m3_trackpack.py`, the System Card), the English lines (`subs_en.txt`, `subs_dlg.txt` - taken back
out of v50's ROM: its two pointer tables, 15 and 224 entries; the build makes the same tables from them), the recording
playL (`m0b_play1.py`'s inputs with LIVES, written straight to `inp_playL.u16` / `pokes_playL.u32`; ares shows the
same timeline: title at 7,000, briefing 8,000, stage 1 9,000-15,480).
- **Gate of Thunder's two patches are now taken at `GOTREV` (default `4a438c6`)** in `tools/saeng_disc.sh`: no patch
  after 19 Nov applies to Dracula X `8dd9b47` any more, and the versions of 13-15 Nov put 240 bytes more code in SDRAM
  (the bss then passes 0x0603E800 by 256). With `4a438c6` the script at `d222960` makes **v50's ROM exactly (md5
  `be586cb6`)**; so does this commit with `SPLITWAIT=0 VER=50`.
- ares run: `work/sxrun.sh <tag> <rom> <frames> [args]` (the ROM, fit 4's rbf and a silent MD+ cue in a folder,
  `--machine 32x --ramcart-type everdrive`, `ARES_32X_TIMING=everdrive`, the recording).

## 2. Measured: the disc while playing (the first proposal - not built)
The proposal was that v49's limit (at most 15 pictures a second while sectors are fed) would also slow a stage whose
voices stream from the disc. **ares, v50, playL, `--watch` on `eng_fed_n`:** 1,052 sectors by frame 1,500 (power-on,
NOW LOADING), 733 more at 7,900-8,500 (the briefing and the stage's load), **none at all in stage 1 (9,000-15,480)**.
The stage is in the Arcade Card's memory whole; its voices are in ADPCM RAM. v49's limit never acts in play: nothing to
change.

## 3. Not built: the second and third proposals
- **Pictures skipped while the game's screen is off** (CR bits 6-7 clear: the border colour only). Such pictures come
  while the game loads, where v49 already draws at most 15 a second; the loads in ares take 1,500 and 600 frames with
  the feed done between pictures. No gain to measure in play; not built.
- **The score bar drawn by the 32X** (no V split at all). The bar's palettes would need 32X colour slots, and in a
  stage the sprites' palettes take them (`bgx_slots`): its colours would not be exact. Not built; this kit fixes the
  split's timing instead.

## 4. The change: the split waited for (SPLITWAIT, default on; `SPLITWAIT=0` without)
docs/119 (the owner's v45 video): the score bar's top edge jumps a line in 496 of 14,232 frames; the bands sent are the
same every picture (line 203, V 31), so it is the 68000's H interrupt (`hint_vs`) writing VSRAM late or early.
In the build's copy of `hw_md.s`, HWIN (docs/104's HWINDUE) lets the interrupt in only at a list's control runs, and only
when a split is due: the line about to be drawn (V counter + 1) at or past the split's line. When it is *the* split's
line, the split belongs to the end of the line being drawn - its interrupt is not pending yet, the window opened and
closed empty, and the next control run could come after the next line had begun: the split one line late. Now the list
waits there with the interrupts in until `hint_vs` has taken that split (`vs_pos` moves), 48 turns at most (about three
lines); once or twice a picture. A split already past its line is let in at once, as before.

| ares, playL | v50 | v51 |
|---|---|---|
| intro | 39.3 | 39.2 |
| title | 23.3 | 23.2 |
| stage 1 | 21.1 | 22.1 |

The SH2 program is the same (only the 68000's listener changed): the rates are the same within ares' noise. The run's
pictures every 1,000 frames are like v50's (the score bar in place). **ares models no late split - the console decides.**
A split a line *early* (the interrupt taken just after the V counter moved on) is not addressed by this.

## 5. What the manuals confirmed (no change needed)
- The PSG (snd.c): 1.5 dB steps for a channel's level, 3 dB for balance and main volume, silent past ~45 dB; the noise
  frequency's formula - as the PSG manual has them.
- Sprites 32 wide or 32 / 64 tall ignore their pattern code's low bits (`cell0`); the border is colour 0x100; the SATB
  is the copy made at the blank's start (DVSSR / DSR) - the core's model.
- The blinking: the VDC shows 16 sprites on a line at most (fewer with a short H blank); the game shows its sprites in
  two sets on alternate frames. STEADY BLINK's merge of the two frames is what the 32X can do with no such limit.
