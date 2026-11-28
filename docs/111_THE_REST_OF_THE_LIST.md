# 111. The rest of the owner's list, measured (28 Nov 2026)

The owner: "Do everything on the list. Go." Items 1 (docs/109, not kept) and 2 (docs/110, v39) are done; these are 3-5.

## 3. Skip unchanged sprites (`SPRSTAT=1`, a counting build; ares, playL)
| | sprites a picture | unchanged since the buffer's last drawing | skipped (v38/v39) | drawn though unchanged |
|---|---|---|---|---|
| intro | 21.3 | 85 % | 75 % | 11 % |
| title | 9.4 | 88 % | 68 % | 20 % |
| stage 1 | 18.9 | **5 %** | 0 % | **4 %** |

Stage 1's sprites move: at most 4 % of its sprite drawing could be saved, and only by keeping the 32X cells under
them (docs/108's ring, which did not pay). The intro and title already skip most. **Not built.**

## 4. The sound mixing to the 68000
Sized in docs/107: the sound is ~2 % of stage 1's time (the share of the secondary's work while the master waits
for it). At best ~1-2 % back, and the sound - which the owner reports good - would be moved to another CPU. **Not
built.**

## 5. The Sega CD's graphics chip
It draws rotated / scaled stamps into the Sega CD's Word RAM, in the Genesis VDP's tile format, for the 68000 to
send to the Genesis VDP. What is slow here is the 32X frame buffer's drawing (sprites, the 32X cells), and the SH2s
cannot read Word RAM: the chip's output would have to be copied by the 68000 into the 32X frame buffer, slower than
the SH2 drawing it. The Genesis plane it could feed is already the PC Engine background. **Not a fit; not built.**
