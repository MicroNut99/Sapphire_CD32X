# 110. v39: the colours' quick path (28 Nov 2026)

> **Corrected by docs/112 (28 Nov): v39 is withdrawn.** Its quick path also wrote palettes that had not changed (wrong colours in shared slots, 1,337 times in the test run); part of the title's gain below came from that. v40 has the corrected path: title ~+2 a second, stage 1 unchanged.

**State: untested on the console.** Item 2 of the owner's list ("Do everything on the list. Go").

## Measured first (`COLSTAT=1 SND=0`, a counting build; stage 1, playL 9,000-15,480)
The colours were placed again in 1,019 of 2,011 pictures. Per palette, in those runs: **palette 9's values changed
539 times** (its colours cycle), palette 11's 65, palette 8's 8; indices in use changed only 1-8 times a palette. The
rest are the placement's own periodic looks (every BG2_MTRY pictures: an exact pack tried again, the 32X's palettes
looked at again).

## The change (`QUICK=1`, default; the build's rt_bg2.c)
Before the placement: if the indices in use are as at the last placement, nothing forces a look this picture, and every
palette whose values changed has each changed index on a Genesis slot of its own (not merged, not shared, not
approximate), the new values go into those slots and nothing else runs. The colours sent are the ones the placement
would have given those slots. Anything else: the placement as before. Its code takes SDRAM past the hot halves' 1 KB
step, so this build uses docs/105's room (`PADLESS=1`; measured neutral, docs/107).

## Results (ares, playL)
| | v38 | v39 |
|---|---|---|
| intro | 48.9 | 49.3 |
| **title / briefings** | 32.5 | **38.5** |
| stage 1 | 23.2 | 22.7 |

Quick paths taken: 203 by frame 6,600 (intro), **710 in the title / briefings**, 326 in stage 1 (of palette 9's 539
changes: the rest had a forced look the same picture, or a shared slot). Stage 1's rate is within the runs' noise:
the placement it saves is not what holds stage 1's slow pictures.

Glitch scan (`/tmp/long.sh`): the intro's portraits sliding in and the hangar, the stage 1 boss's orb (looked at:
the game's own); the status bar in place. Kit `console_sd_v39`.
