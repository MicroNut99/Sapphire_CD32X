# docs/120 - v47: DIAGNOSTICS on the screen (2 Dec 2026)

The owner: "Put the diags on the screen so I dont have to hit pause and show you anything ... Make it toggled in
the options." **Kit `console_sd_v47` (Sapphire_EDCD.32X md5 `3e172d8d...`), UNTESTED on the console.**

- A sixteenth menu item, **DIAGNOSTICS < ON/OFF >** (after STEADY BLINK, before STATUS; kept in the SD save, byte 4
  bit 4; old saves read it OFF). The rows are 8 lines apart now (were 8.5) so sixteen fit above HIGH SCORE.
- ON: `menu.c gm_diag_draw`, called last in each picture (after the subtitles), two lines at the top left over the
  game - `PIC` pictures a second (one decimal), `FPS` the game's frames a second, `SLOW` the slowest picture in 60ths;
  `RD DR CL WL SW` the master SH2's time in % (docs/119, `SAP_TIMES`). `gm_stats` refreshes them every second while ON
  (every 4 s otherwise). Each letter's square carries its own background: no box fill. Zeros are drawn as O (the font).
- ares (test build `-DSAP_DIAG0=1`, stage 1 frame 12,000): `PIC 22.2 FPS 60 SLOW 4 / RD 27 DR 68 CL 5 WL 5 SW 1`.
  Stage 1 with it ON 20.2 pictures a second (v46, OFF: 20.9 - part layout); OFF costs nothing.
