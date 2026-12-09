docs/124-125: the whole-game check in ares against the reference (paths: /home/claude/work; the work folder as docs/124 1).
sxrun.sh <tag> <rom> <frames> [ares args]   a packed ROM in ares (EverDrive PRO, fit 4's rbf, a silent MD+ cue), playL
refrun.py 75000      the reference through playL: thumbs.npy (each frame 64x56) + a PNG every 250 frames
refshots.py f...     the reference's PNG at frames f (ref/x_<f>.png)
refbands.py          each frame's band count and last band (ref/bands.npy) - where V splits pass 16
reflines.py f...     the bands (X, Y-line, CR) of frames f
match.py             each ares shot (sx/all/f_*.ppm, every 250) matched to the reference's frame (thumbs)
pairwin.py dir a b step offset out   ares frames and their reference matches side by side
strip.py dir a b step y0 y1 out      lines y0-y1 of each frame stacked (the status bar: 196 224)
rates.py out.txt     pictures a second per stage (ares frames: 9000-21000, 22500-37500, 38300-52000, 53500-66000, 67500-74800)
prof.py elf profile  ares --profile from:file, by function (M / S)
