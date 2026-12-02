# docs/121 - v48: the slow start (2 Dec 2026)

The owner, with v47 and DIAGNOSTICS on (videos `2026-12-01_23-53-09`, `23-58-06`, `2026-12-02_00-04-00`): "something
bad happened to the first intro. its extremely slow to start now. so you broke something". **Kit `console_sd_v48`
(md5 `98d51b8d...`), UNTESTED on the console.**

## What the videos show
Seconds from the System Card's first picture (the owner's videos, one picture a second read by eye):

| | PUSH RUN | NOW LOADING | the city | to the title |
|---|---|---|---|---|
| v44 (`2026-12-01_06-38-38`) | 3 s | 18 s | 6 s | 34 s |
| v47 (`2026-12-01_23-58-06`) | 10 s | 24 s | 11 s | 51 s |

DIAGNOSTICS: **FPS (the game's own frames a second) 42-46 from the System Card on, 13-46 in a briefing**, PIC equal
to it (the 32X kept up: the game itself was slow); 60 in stage 1 (STATUS), 58 in stage 2. The briefing before
stage 1 lasted 52 s.

## The cause
v46's INVULNERABLE cleared CD RAM $A006 through the core's poke port from the secondary SH2 - from its sound
interrupt (86 a second) and from its idle loop (every 80 passes: thousands a second when it has nothing to draw).
Its "in a stage" test was CR $8C / $CC and 1-9 ships in CD RAM: CD RAM keeps the last game's ships through a reset and
CR $8C is common, so with INVULNERABLE on (the owner's save) it poked from the System Card on. docs/72 had already
found the poke port in play slows the game on the console where ares shows nothing; the more the secondary idled,
the slower the game (briefing 13, stage 58).
ares shows none of it (both builds 59-60 FPS everywhere): the console's numbers are the evidence.

## v48
- `eng.c sap_tick`: INVULNERABLE also needs the score bar's split (`eng_hud`: a band at line 184 or below).
- `main.c`: no pokes from the idle loop; the sound interrupt's remain, with the lost ships given back.
- ares, the stage 1 recording with INVULNERABLE on: v47 and v48 play identically (same score at frames 12,000 and
  15,000).
