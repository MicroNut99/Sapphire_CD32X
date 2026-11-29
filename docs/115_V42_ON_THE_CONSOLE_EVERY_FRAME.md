# 115. v42 on the console: every frame of five videos (29 Nov 2026)

The owner's five videos of v42 (29 Nov 02:21-02:42; 43,329 frames at 30 a second, one power-on: STATUS's counters
carry across them), and his 20 STATUS pages in them. No build this round.

## How it was looked at
- Every frame decoded (the game area, 128 x 112 grey and 64 x 56 colour); a new picture = more than 0.2 % of pixels
  changed by more than 16 of 255.
- Three scans over every frame: (1) a region that changes for one frame and goes back (A-B-A, 8 x 8 blocks);
  (2) a frame whose upper and lower parts belong to different pictures (a tear); (3) every pause between pictures.
- One picture every 2 s on contact sheets; every event the scans flagged looked at full size, with 12-frame strips
  where needed. Not every frame was looked at by eye: the scans looked at every frame.

## Faults seen
1. **Video 5, 248.97 s to its end (12 s): the picture stops; the sound goes on.** "PRESS RUN!", which blinks about once
   a second, stays lit throughout. Either the player paused (RUN) or the picture side stopped. Asked the owner.
2. **Bosses still flash with HIT FLASH off.** The stage 5 boss (video 5, about 130-148 s) is a white silhouette in two
   pictures of three; the stage 3 boss (video 3, about 259.8 s) red in every other picture. They are background
   tiles: docs/78's sprite palettes do not cover them.
3. **A screen of garbage colours at the change to the briefing**: video 1 338.2 s (the briefing's grid orange on black for
   one picture), video 4 280.6 s (orange and yellow tiles and the POLICE panel, one picture). The new screen's tiles
   before its colours.
4. **The background removed in patches at a boss's death**: video 2 256.1 s (stage 2), video 4 273.7 s (stage 4) - over
   2-3 pictures. LONG LISTS rose at these points (a screen's list sent over several pictures).
5. **Video 4 175.33 s: the whole background black for one picture** as a bomb goes off (stage 4). The six other bombs
   in the videos show no such picture. Not yet checked against Mednafen.
6. No tears in play (five candidates, all at the boss deaths of item 4); no whole-picture jumps; no pause between
   pictures of 8 frames or more in play except at the menu's opening and closing and at screen changes.

## The frame rate (console, measured)
- ENGINE FRAMES A SECOND 58-61 on every page: the PC Engine side never limits.
- Pictures each second of play (menus out): median 16 / 24 / 22 / 18 / 15 in the five videos; under 15 a second
  for 43 / 19 / 23 / 44 / 49 % of the seconds. Slowest stretches: stage 4's start (the desert, 8-11 a second for
  46 s), stage 5's start (9-12), stage 2 at 66-71 s (10), stage 3 at 50-68 s (12).
- **The STATUS pages split by the 32X's background cells** (the window's MOST): eight pages with 380-960 cells give
  12.2 pictures a second on average (9.4-18.1); ten with 0-100 give 22.8 (8.8-28.8; the two low ones in stage 3's last
  boss, sprites). Pages at 228 and 304 cells: 19.2 and 25.6.
- **COLOURS AUTO is meant to hold the 32X's palettes to 256 map entries** (`bg2_x32_budget`, docs/68), yet the console
  drew up to 960 cells a picture (stage 2: CELLS NOW 928 with 10 palettes; stage 5: 736 / 960). Either the count is
  not of the same thing or the budget does not hold (the over-budget check runs every BG2_MTRY pictures; the
  no-sprite path gives all 16 palettes). To be found in ares.
- **Half the pictures are read twice or more**: BLOCKS READ AGAIN's upper digits (`eng_mix`, docs/75-76: a stamp moved
  while the picture was read) rose by 50 % of the pictures counted in the video between pages (32-85 %). Each retry is
  another `eng_picture` and `eng_still` (1,024 stamp reads over the cart and the changed blocks again). Its time is not
  measured.
- LATE rose by 71 % of the pictures: the master read the secondary's palette choice before it was made (colours one
  picture behind; the secondary's job runs past the master's read).
- SLOWEST PICTURE up to 20/60.

## Leads, in order
1. The 32X background cells (`bgx_draw`, `spr_clear`): why AUTO draws past its budget; then their cost (redraw only
   what changed, or a lower budget). COLOURS FAST in the menu is the same build without them.
2. The re-reads: time `eng_picture`'s retries on the console (STATUS), then read only the blocks whose stamps moved.
3. The bosses' flash on background tiles (item 2), the briefing's colours (item 3), the patches (item 4).
