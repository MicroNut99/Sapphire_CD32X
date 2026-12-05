# docs/123 - v50: where a picture's time goes (5 Dec 2026)

The owner: "look for more FPS". **Kit `console_sd_v50` (md5 `be586cb6...`), UNTESTED on the console.**
Measured in ares (stage 1 of the recording, frames 11,000-15,400 unless said), console timing. ares' rate moves
±1.5 pictures a second with the program's layout alone (the same source, a diagnostic added: 19.2-22.0): small gains
are shown by the timers below, not by the rate.

## 1. The console's own numbers (v48's videos, DIAGNOSTICS, stages 1-4, 13 readings)
PIC 16-30 (6.6 and 10.0 in two spots); RD 17-26 %, DR 64-77 %, CL 4-11 %, WL 0-18 % (32 and 56 in the two spots), SW
0-12 %. So of the master's time ~50 % is DR less CL, WL and SW - the sprites' part - where ares has ~23 %.

## 2. A picture in ares, by timers (`RTX=-DSEC_TIMES`, `--watch` on `sec_t`, `work/sect.py`)
New slots: [16] the sprites' cells converted ahead, [17] the wait for the swap, [18] the read ahead, [19] the wait for
the secondary, [20] the picture applied or read, [21] the verify; [22]/[23] the secondary's list and its copy, in
blanks (its own count); [10]/[13]/[14] read-ahead calls with nothing to read / filled / thrown away.
v49, ms a picture (49.5 in all): read + verify 8.4, wait for the swap 8.8-9.5, clear 2.4, cells 7.2, sprites 4.3,
convert ahead 1.7, **wait for the secondary 10.6**; the secondary's list **28.9**, its copy 4.2.
- **The slow pictures are the secondary's**: pictures 6-8 blanks apart are 20 % of the time and wait 42 ms for the list;
  9-30 apart, 6 % of the time, 95 ms. The console's WL 32 / 56 at PIC 6.6 / 10.0 is the same thing.
- The cells' time moves 4.2-13.3 ms a picture with the layout (the same source).
- STEADY BLINK off: 22.7 pictures a second against 21.3 (a picture is made of even frames only with it on).

## 3. What v50 changes
- **SCANFAST** (`tools/saeng_disc.sh`, the build's copy of `rt_bg2.c`): `bg2_frame` walked every map entry for the tiles
  that changed - most pictures of a stage, its tile animation - with two table reads an entry: 10 % of the secondary's
  time, 28 % of its list work. Now an entry outside the changed tiles' range passes on one compare.
  **The list 28.9 -> 24.7 ms a picture.** (On top, no further gain and a slower `recount`: each 16 entries' tile range.)
- **The read ahead asked again** (`main.c draw_hook`, `eng_prefetch` returns 1 / 0 / -1): v49 asked once; an odd frame
  (STEADY BLINK) left the whole wait unused. It still fills only 23 % of pictures: when a picture takes two blanks the
  newest frame during the wait is the odd one.
- **DIAGNOSTICS**: its letters were drawn into every picture - 2,650 word writes for three lines, 3-4 ms: the intro
  40 -> 30 pictures a second, stage 1 22.9 -> 16.9. v47-v49's two lines cost the console the same way, and where the
  game reads its disc (docs/122) a slower picture is a slower game. Now one line a picture: the six after new values,
  then one every other picture; a sprite's box or a cell cleared over a line leaves a hole until its turn (at the
  bottom, over the score bar: holes there too). A third line: `CR` the old boxes cleared, `SP` the sprites drawn, `PW`
  their cells converted ahead (parts of DR; `sap_spr.patch`'s sums, built with `SAP_TIMES` too), `S2` the secondary's
  busy time in % (49-84 in ares, 79-84 where PIC is 10-13). Their sums are in `rt_cdpos` (the recompiled game's disc
  table: 1 KB the engine build never touches - the bss is full, 0 bytes left).
- ares: stage 1 22.0 pictures a second (v49 21.3), with DIAGNOSTICS on 20.9; the intro 40.7, the title 22.8.

## 4. Tried and taken out: pictures of either frame
Each blank took the newest frame's sprite table into its parity's copy, so a picture could be made of an odd frame
with the even one before it in front. Three faults on the way, each found in ares: the even copy put in the 960 bytes
above the master's stack; a loop reading the window with nothing to take (the window's reads take the engine's bus:
the game stopped at the stage's start); a staging kept for good when its even frame's copy had become another's.
Working, it was no faster (20.1-22.0 by layout) and merged the two frames in every picture (sprites drawn 4.3 -> 5.8
ms). Not kept.

## 5. Next, by what the console's third line says
- S2 near 100 with WL high: the list - `recount` (a second walk of the map, 3-5 % of the secondary), the palette work
  (`colours`, `sap_stable`, `pal_order`: ~9 %), the sound's interrupt (19.5 %).
- CR + SP + PW near 50 with S2 low: the sprites - the secondary can take a band of them (`SPR_SPLIT`, Dracula X docs/67;
  not built here: its list waits on a flag the early job never sets).
