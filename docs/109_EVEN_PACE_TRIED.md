# 109. An even pace, tried (28 Nov 2026)

**Not kept (`EVENPACE=1`, off).** The owner: "Do everything on the list. Go" (item 1: steadier pacing).

`main.c SAP_PACE`: each picture held for P frames, P the fewest that 14 of the last 16 pictures were ready in (1-4); a
picture ready sooner waits, its list sent at the start of the frame before its blank.

ares, playL (`/tmp/judder.py`: gaps between pictures; "changes" = a picture whose gap differs from the one before):

| | v38 | paced |
|---|---|---|
| stage 1 pictures a second | 23.2 | 19.9 |
| stage 1 gap sd / changes | 1.44 / 28 % | 1.70 / 32 % |
| intro | 48.9 | 46.0 |
| title | 32.5 | 30.4 |

Stage 1's slow pictures come in bursts: after one, P rose to 4 and the pictures that could have gone in 2 waited; the
bursts still made 5-frame and longer gaps. Fewer pictures and less even, not more even.
