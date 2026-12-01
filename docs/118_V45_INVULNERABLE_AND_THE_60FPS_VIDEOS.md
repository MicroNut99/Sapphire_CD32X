# 118. v45: INVULNERABLE; v44's seven videos at 60 frames a second (1 Dec 2026)

The owner: "add invulnerability to the options menu" and "scan for missing frames, tiles and glitching. its 60fps and there
are many problems." Seven videos of v44 (1 Dec 06:38-07:02, 83,815 frames at 60 a second) and a 35-frame clip (the briefing).

## INVULNERABLE (menu, saved with the settings: bit 3 of byte 4)
Found on the PC machine (recording playL; `sapm_pc` gained `BYTE_LOG` / `RAM_LOG` and opcodes + banks in `ITRACE`): each
frame the game works out whether the ship can be hit (`$2018` per player, code at `$688D`) from CD RAM `$A000` and `$A004`;
`$A004` is `$FF` while the ship plays and 0 while it explodes; with it 0 the two hit tests (`$6BC8` enemies, `$6F41` their
shots) pass the ship over. The program holds it at 0 every 10 frames or more in a stage, and puts `$FF` back when the
option is turned off in a stage.
- PC: no ship lost in frames 8,920-20,000 (ten without), the ship drawn and moving every frame.
- ares, a test copy with it on from the start and without the recording's lives refills: the ships left stay 2 to frame
  24,000 (stage 1 and its boss, into stage 2); without it the recording loses them.
- Tried first and wrong: `$A052` (the 88 frames after a ship comes back): held, it changed nothing; the PC test that
  seemed to show otherwise had changed the play before the stage. And a write "every 30th frame" came only when a
  picture fell on such a frame: `sap_tick`'s f is a picture's frame.
- Not checked: whether items are still picked up with `$A004` at 0 (the item code was not traced).

## The briefing's green panels blinking every frame - fixed with STEADY BLINK on
The game sets background palette 1 index 4 to `$002` and `$110` on alternate frames (the five briefings, 653-703 frames
each), a see-through look on a CRT. `eng_alt60` (by palette: a hash of each, two slots that keep both phases) shows the
mean while it alternates. ares, every frame of the briefing: v44 the panel 0 / 108 / 0 / 108..., v45 65 throughout.

## The videos (every frame decoded; one-frame changes that go back; picture lengths)
- Pictures a second (60 fps capture, menus out): median 19 (with the boot, title and briefing) / 30 / 29 / 27 / 33 / 28 in the six game videos; each
  picture held 1 frame (most), 2, or 3-6 (the rest; 7+ about 2 %). The intro video (07:02) is mostly still pictures.
- One-frame faults seen (frame, video):
  - 06-38-38 9,328 (155.5 s): the HUD's score line broken for one picture (a V split missed, as docs/57).
  - 06-48-31 11,110 and 11,287 (185 s, stage 4 town): the roofs' columns drawn from the wrong place for one picture.
  - 06-48-31 13,652 (227.5 s): one picture of orange tiles on black as the stage ends (a new screen's tiles before its
    colours, as docs/115 item 3).
  - 07-02-08 4,938-5,187 (82 s, the intro): the green burst's rays every other frame - the recording does not reach the
    intro, so whether the game does this too is not known.
- The game's own one-frame effects (a bomb's flash, sparkles): 06-52-45 3,709 / 12,129, 06-44-01 6,899 - left alone.
- The briefing at the start of four videos (frames 1-217) and 06-38-38 5,233-6,066: the blinking panels above.

## Kit
`S:\KoboPort\sega-toolchain-12.1\sega\Sapphire\console_sd_v45\` - `Sapphire_EDCD.32X` md5 3ff6b687..., v44's `.cue` /
`.bin` and fit 4's `mega-pro.rbf`. UNTESTED on the console.
Stage 1 in ares (one layout): v45 22.4 pictures a second (v44 21.0).
