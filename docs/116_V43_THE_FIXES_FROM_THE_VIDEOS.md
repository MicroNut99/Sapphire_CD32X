# 116. v43: the faults from the v42 videos (29 Nov 2026)

The owner on docs/115: "1 MEANS NOTHING. FIX THE REST". Each fault was found first on the PC machine (`sapm_pc`,
recording playL: every frame's colours, new switch `COL_LOG`) or in ares (v42 through the whole recording, a thumbnail
every 2 frames: the local runner's `--thumbs`, never pushed), each thumbnail matched to Mednafen's nearest frame.

## Fixed
1. **The game stopped for good before stage 4 (ares; on the console a crash or worse).** v42 in ares: from ares frame
   52,892 (engine 51,357, the briefing before stage 4) the master SH2 sat in `spr_clear` and the engine never went on.
   `rt_spr.c` works out a sprite's old box again to clear it - over the lines sprites show on *now*; when those moved and
   the box is outside them, `geo()` returns 0 and leaves the box unset, and `spr_clear` ran with garbage rows (a write
   over any memory). Now (`SPRBOX`, the build's copy): the box over all lines, nothing cleared if even that finds none.
   v43 in ares: the whole recording, to engine frame 77,670 (stage 5's end).
2. **Bosses flashing (HIT FLASH off).** The bosses drawn as background tiles flash by a background palette made one
   colour - white $1FF or red $038 - for a frame (playL: stage 5's boss palette 15, 337 runs of 1-4 frames; stage 3's
   whole screen white, palette 14, 8 frames four times). `eng_bgflash`: such a palette is shown with the colours it last
   had (64 frames at most). Two or more palettes one colour at once (the title's fade to white) are left alone.
3. **A whole picture pale yellow as a bomb goes off and ends** (ares, stage 5: the backdrop). The game sets colour 0 to
   $1FC for one frame (playL: 143 times, each one frame, 160 frames apart). With HIT FLASH off the backdrop keeps its
   colour (8 frames at most).

## Measured, not in v43
- **The background in patches at a boss's death** (stage 2 at engine 36,175-36,211; stage 1's boss 20,196): the new
  screen (the flames) goes out to the plane over ~10 pictures. Tried: the 32X draws the new screen while the plane changes
  a lot with sprites on it too (`X32SPR=1`, eng.c `SAP_X32SPR`, `X32SPR_MIN` tiles, held `X32SPR_HOLD` pictures). ares:
  the flames whole after 3 pictures instead of 10, the boss deaths 16.6-17.3 pictures a second against 13.2, **but stage
  1 21.0 against 22.6** (median of three layouts each: 21.0 / 21.5 / 21.0 against 22.5 / 22.9 / 22.6) - the stage's own
  big tile changes trigger it too, and no tile count tells them apart (stage 1's 99th percentile 169 tiles a picture, the
  boss death's at most 243). Off by default.
- **The briefing's wrong picture**: ares shows one picture of grey stripes as the briefing before stage 4 ends (engine
  66,116); Mednafen goes black there. Not found yet.

## Rates (ares, playL, stage 1, median of three layouts)
v43 22.6 pictures a second (22.5 / 22.9 / 22.6); `X32SPR=1` 21.0.
The kit's own ROM (no layout pad): 21.3 against v42's 21.1, the same build way. In ares the stage 5 differences left
against Mednafen are the held boss palettes (Mednafen white there) and the briefing's one picture.

## The kit
`S:\KoboPort\sega-toolchain-12.1\sega\Sapphire\console_sd_v43\` - `Sapphire_EDCD.32X` md5 49ba4167..., v42's
`.cue` / `.bin` and fit 4's `mega-pro.rbf`. UNTESTED on the console.
