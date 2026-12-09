# docs/125 - v52: the whole game checked in ares against the reference; the status bar kept (9 Dec 2026)

The owner: "Go on item 2" - stages 2-5 tested in the emulator for slow spots and picture faults. **Kit
`console_sd_v52` (md5 `ab3de728...`), UNTESTED on the console.** One change: the status bar's band.

## 1. How it was checked (`tools/check/`, README there)
- **ares, v51, the recording playL from power-on to frame 77,000**: all five stages, their briefings and the ending
  (the lives held at 2 by the recording's pokes). A shot every 250 frames; no `32X TRAP`.
- **The reference** (Mednafen, `core/build_core.sh`, rebuilt this session) through the same recording: every frame's
  thumbnail, PNGs where wanted, every frame's bands (`dumplines`).
- Each ares shot matched to its reference frame (thumbnail distance; the offset grows from ~330 to ~850 frames with
  the loads), then ranked by difference, whole picture and status bar apart. The suspects shot again every 2 frames.

## 2. Found and fixed: the status bar gone for 2.4 s in stage 1 and 5.4 s in stage 2
| where | ares (v51) | the reference |
|---|---|---|
| stage 1, the ceiling before the boss (ref 13,865-14,008) | the bar's lines show map rows (tiles, letters) | 17-34 bands: the ceiling's lines each a V |
| stage 2, the water (ref 30,375-30,695) | the bar's lines show the water's rows | 35-45 bands |

`eng_scroll` kept the first 16 bands (command 78's list has 16) and dropped the rest - the status bar's, the last, with
them: its lines took the ceiling's or the water's last V. Now past 16 the 16th place is always the picture's last band
(the bar); the bands between the 15th and the last keep the 15th's V. These are the only two places in the game's
75,000 frames with more than 16 bands and a status bar (`refbands.py`). ares, v52: the bar is there through both
(`strip.py`). Rates (ares, pictures a second) the same within noise:

| | stage 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| v51 | 20.1 | 18.8 | 18.1 | 23.4 | 19.2 |
| v52 | 20.5 | 20.0 | 18.3 | 22.8 | 19.4 |

The slowest half-minute parts (ares): stage 1's boss (11-12), stage 2 at its start and 26,000-28,000 (12-13), stage 3's
end (10-11), stage 4 at 56,500 (12), stage 5 at 69,500 (11).

## 3. Found, not changed (told the owner)
- **Stage 5's start: the cloud background missing ~2 s** (ares 66,950-67,070: a flat orange-brown, the sprites on it;
  the reference has the clouds from its first frame). Most likely docs/115's hold (the plane covered until one
  picture's list is the whole of it) lasting while the clouds' tiles keep coming. A cap on the hold would show a part
  made picture instead.
- **A briefing's end** (stage 3's, ares 38,246-38,250): 2-3 frames of the old picture over the new stage's tiles, in
  stripes; the reference goes straight to black. The read caught the game loading the new stage with the old CR.
- **The status bar's grey is tinted** in several stages (beige, lilac, green): its colours share the Genesis palettes
  with the stage's. The same colour limit makes stage 4's sand two-toned where the reference has a gradient.
- By design, and as the reference shows it otherwise: the hit flash (bosses tinted, not a solid colour); background
  palettes that alternate each frame are shown as their mean (STEADY BLINK; stage 3's boss death: grey flames).
- One frame of a black status bar at ares 59,900 (a swap), the next frames right.
