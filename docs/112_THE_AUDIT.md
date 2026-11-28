# 112. The audit: v39 withdrawn, v40, and how far one run can be trusted (28 Nov 2026)

**State: v40 untested on the console.** The owner: "audit the project. Find problems and make improvements."

## 1. v39's quick path wrote colours it should not have (fixed: v40)
docs/110's quick path checked only the palettes whose values changed, but then wrote **every** palette in use into
its Genesis slots. An unchanged palette with a merged (approximate) index put that index's true colour into a slot it
shares with other colours: wrong colours until the next full placement. Counted in ares (playL to 15,480): **1,337
such writes**, 40 of them by the end of the title. (The other case, a palette not on the plane, `g < 0` - a write
outside the table - did not occur.) Part of docs/110's "title 32.5 -> 38.5" came from this fault.
**v40:** only the palettes whose values changed, only the indices that differ. v39 is withdrawn
(`console_sd_v39\WITHDRAWN_DO_NOT_USE.txt`).

## 2. One run a build does not resolve small differences
The same program at another place in memory gives another rate (the SH2's 4 KB cache; which frames become pictures).
`RTX=-DSAP_LAYPAD=<bytes>` (main.c) moves the bss; `tools/sap_gaps.py <out.txt>` (was `/tmp/gall.py`, never in the
repository) prints the rates and gaps. ares, playL, pictures a second:

| build | layouts | title / briefings | stage 1 |
|---|---|---|---|
| v38 + `PADLESS=1` (no quick path) | 0 / 208 / 464 | 32.9 / 32.0 / 32.6 | 22.6 / 21.0 / 22.6 |
| v40's quick path | 0 / 208 / 464 | 32.8 / 34.5 / 38.8 | 23.0 / 21.9 / 23.4 |
| the same + a counter (two builds) | - | 34.8 / 34.6 | **16.3** / 21.0 |

Stage 1 moves by ~2 a second between layouts, with an outlier at 16.3; the title by up to 6. **A change's rate is the
median of three layouts; under ~2 a second in stage 1 nothing can be said from ares.**
What that does to earlier notes:
- docs/103-104 (v37, v38): stand - 18.1 -> 20.5 -> 23.2, with the cause shown in traces (2-frame pictures 730 -> 1,902).
- docs/105, 107 ("slower from SDRAM", 21.0-22.7 against 23.2): **within the spread; only "no gain seen" stands.**
- docs/109 (even pace, 19.9, more uneven gaps): stands as not better; the size of the loss is not known.
- docs/110: the title's gain is ~2 a second (median 34.5 against 32.6), not 6; stage 1 unchanged.

## 3. The status files were 33 kits behind (rule 5)
README's status stopped at docs/71 (v6), `CLAUDE_PICKUP.md` at docs/71, `docs/01_PLAN.md` at v27,
`CONSOLE_FINDINGS.md` at v7. Brought up to v40 in this round.

## 4. Smaller
- `COLSTAT=1` failed with the quick path on (its patch's anchor): fixed.
- main.c: a doubled `#ifndef SAP_PADVB`: one.
- Open, not changed: the Makefile's `CARTCODE` pattern `*rt.o` also takes libgcc's `_lshiftrt.o` / `_ashiftrt.o` to the
  cart (docs/105) - the fix moved every address and measured within the spread; `tools/sap_ring_wip.patch` has a hang.
- No game data in the tracked files (392 files; none of the ignored kinds, none over 400 KB).

## v40, measured (ares, playL)
intro 49.2, title 32.8, stage 1 23.0 a second (its own layout; section 2 for the medians). Glitch scan: the intro's
blue pulse (3,080), the portraits, the hangar, stage 1's bomb flash - the game's own. Kit `console_sd_v40`.
