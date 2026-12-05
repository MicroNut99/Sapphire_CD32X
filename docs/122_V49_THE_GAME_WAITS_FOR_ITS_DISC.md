# docs/122 - v49: the game waited for its disc (5 Dec 2026)

The owner's v48 videos (`2026-12-05_11-36-02`, `11-39-37`, `11-41-31`, `11-44-17`, DIAGNOSTICS on). **Kit `console_sd_v49`
(md5 `b184d038...`), UNTESTED on the console.**

## What the console showed
- v48 did not cure the slow start: FPS (the game's frames a second) 43-49 at NOW LOADING, 42 at the title, 32 in a
  briefing, 60 in stages 1-4. **At NOW LOADING and in the briefings PIC = FPS** (48.0 / 48, 49.1 / 49, 43.0 / 43).
  RD 23-26 %, DR 40-45 % at NOW LOADING.
- Seconds from the System Card to the city: v42 22, v44 22, v48 27 (NOW LOADING 19 / 18 / 23 s).
- The game overs after stages 1 and 2 say INVULNERABLE was off: docs/121's pokes were not this.

## The cause, measured in ares
The machine stands still while it wants a sector (`eng_feed`'s note; the core's CD unit), and `eng_feed` runs only in
`eng_main`'s loop, between two pictures. ares with a master slowed to the console's pace (`-DSAP_PICSPIN=40000`, test
builds only; stage 1 8.5 pictures a second): **NOW LOADING and the briefing FPS = PIC = 21**, the city and stage 1 60 -
the console's pattern. Anything that makes a picture longer (DIAGNOSTICS' letters; the code v45-v48 added: ares counts
12 % more SH2 reads from the cart's ROM in v48 than v44 at NOW LOADING, 24 % with DIAGNOSTICS) makes the game slower
where it reads its disc. Not the window's reads: ares' new local counter (`ARES_WINCNT=1`) gives v44 and v48 the same
~245,000 a second there.

## v49
`eng.c`: `eng_feed` notes when it gave a sector (`eng_fed_t`); while one was given in the last 3 sixtieths, `eng_main`
draws a picture at most every `ENG_FEED_PIC` (4) sixtieths and goes round feeding meanwhile. In a stage nothing is read
from the disc (FPS 60 there already); a stage that reads (a voice, a boss) draws 15 pictures a second while it does.
ares, slowed master: NOW LOADING FPS 21 -> 40-41, PIC 15.8; the city reached ~1,200 frames sooner; the briefing 21 -> 60.
ares, normal: the recording's stage 1 21.3 pictures a second (v48 21.0).
