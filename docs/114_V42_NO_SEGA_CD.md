# 114. v42: no Sega CD with MD+, and MD+'s volume (28 Nov 2026)

**State: untested on the console.** The owner: Dracula X's MD+ work is done (MicroNut99/DraculaX_32X `f458cd7`, its
docs/257); then krikzz's msu-md Readme: 0x15vv volume (0-255), 0x13nn pause with a fade of nn 75ths of a second, 0x1400
resume. "finish the job".

## 1. The Sega CD not started (`NOSUB=1`, default with `MDP=1`; `tools/mdplus/`)
Dracula X's three files taken unchanged (`merge_nosub.py`, `splice_mdp.py`, `mdp_stub.s`, marked at their tops), and
`build_nosub.sh` (its `build_mdp.sh` for this game, run by `saeng_disc.sh` after the pack). The launcher's Sega CD check
jumps to the stub: MD+ answers "RATE" -> the stack's listener on its own (`DX_NOSUB`: it answers the SH2s' commands
itself with the listener's own routines - 48 52 57 58 68 76 77 78 79 101 104 105, music 45/54/104 as MD+ commands; never
touches 0xA12000-); no MD+ and a Sega CD -> the launcher as before; neither -> the listener on its own, no music.
Sapphire's listener has no `DX_FB79`, so `build_nosub.sh` adds `fb79_direct` (the BootCamp's `keepvb` branch's
routine, as it is) inside `DX_NOSUB`. `splice_mdp.py` refuses unless the listener assembled without the switch is the
one in bank 0 byte for byte - it was (10,572 bytes; the second listener 11,928, at 0xFF1000).

## 2. MD+'s volume and fades (`eng.c mus_level`, with `SAP_MDP`)
MUSIC VOLUME and a level after a track starts: 0x15 with level x 255 / 0x400. The game's fade-outs: 0x13nn, nn the
fade's time in 75ths (at most 255 = 3.4 s; the game's 6 s fades end sooner); a level after such a fade with no track
started since: 0x1400, then the volume.

## 3. ares (test cue beside the launcher; the owner's MD+ model)
The Sega CD not started; commands `1300`, `110f` + `15ff` (intro), `110c` + `15ff`, `120d` + `1500` + `15ff` (the title's
fade back up), `1300`, `1203` + `15ff` (stage 1). Rates 48.9 / 34.4 / 23.5 (as v40-v41). No new trap; one new ares
note, a VDP FIFO write to target 4 (not looked into: likely the listener's start of the VDP).

## 4. Kit `console_sd_v42`
`Sapphire_EDCD.32X` (md5 26451436), `Sapphire_EDCD.cue` / `.bin` (v41's), `mega-pro.rbf` (fit 4). To check on the console:
the start with the Sega CD attached and with none; the music, MUSIC VOLUME, a stage end's fade; a save.
