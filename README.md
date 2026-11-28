# Sapphire_CD32X

*Ginga Fukei Densetsu Sapphire* (PC Engine Super CD-ROM² + Arcade Card, Hudson 1995) on the Sega CD + 32X,
as an **EDCD** game (the disc started from the Mega EverDrive PRO, on the
[CD32X-BootCamp](https://github.com/MicroNut99/CD32X-BootCamp) stack), built the way
[DraculaX_32X](https://github.com/MicroNut99/DraculaX_32X) is built: the background on the Genesis' tile plane,
the 32X drawing the sprites, the HuC6280 program recompiled for the SH2, Mednafen as the reference.
**The plan: [docs/01_PLAN.md](docs/01_PLAN.md). What has been measured: [docs/02_M0_MEASURED.md](docs/02_M0_MEASURED.md).**

**Where it stands (28 Nov 2026, [docs/112](docs/112_THE_AUDIT.md)):** the newest kit is `console_sd_v40` (untested on
the console; v39 withdrawn). Since the play-through below: kits v7-v27, a fault from the owner's videos a kit
(`tools/CHANGES.txt` has a line each, docs/72-97) - two-player play, the ADPCM, the status bar's split, the colours'
32X cover, STEADY BLINK, the hit flash, the English lines; v28-v33 withdrawn (docs/99: back to v27 at the owner's
word); v34-v36 the specks before the intro's city, lost tiles, fewer colour flashes (docs/100-102); **v37-v38 the
frame rate** (docs/103-104: stage 1 in ares 18 -> 23 pictures a second - the status bar's splits in the picture's
list, the 68000 no longer taking the line interrupt at every step of it); docs/105-111 what was tried after and not
kept (code in SDRAM, a ring of map lines, an even pace) and why; v40 the colours' quick path. **Open:** stage 1's
rate on the console (the owner: still too low at v38) - no software change found that moves it; ares cannot resolve
under ~2 pictures a second (docs/112); what still flashes (the owner's list awaited).

**The console, played through (14 Nov 2026, [docs/71](docs/71_THE_CONSOLE_PLAYED_THROUGH.md)):** with fit 6 the owner played
the game from the title to the ending on the console. Music added to the attract demos (the stage's own track). His 36
videos gone through: the biggest fault is wrong colours for whole areas in scenes with more colours than the Genesis
has (in ares too); a few console-only faults at the status bar's split. Kit `console_sd_v6`.

**The console, first run (14 Nov 2026, [docs/70](docs/70_INSERT_THE_ARCADE_CARD.md)):** stopped at "insert the Arcade Card" -
the lean card read its port registers back as $FF; fit 6 reads them as the $00 the game wrote. Kit `console_sd_v5`.

**Each line's sprites (14 Nov 2026, [docs/69](docs/69_EACH_LINES_SPRITES.md)):** the cart core's fit 5 (ID 5A02, timing met)
tells the program on which lines the game has sprites off - the curtain before stage 4 now as the game draws it. Kit
`console_sd_v4`.

**The missing parts (14 Nov 2026, [docs/68](docs/68_THE_MISSING_PARTS.md)):** the owner's "list everything missing and
then rebuild and or add it" - **the ADPCM** (the voices and effects: ADPCM RAM mirrored in the cart, 0.959 of Mednafen's
loudness, heard in the same seconds), **stage play at ~25 pictures a second in ares** (was ~15), the status bar's bands in
step, the pad read at every blank (no tap lost), STAGE SELECT in ~26 s; and two found on the way: **the title's hangar
missing** in some runs (entries past a smaller map never sent: fixed) and the title's colours (the biggest palettes placed
first, the 32X drawing the small ones - 0.6 % of the pixels off). New menu item **COLOURS** (AUTO / EXACT / FAST). The kit
is `console_sd_v3`. Still not on a console.

**The program on the cart core (14 Nov 2026, [docs/67](docs/67_THE_PROGRAM_ON_THE_CART_CORE.md)):** Gate of Thunder's engine
program runs Sapphire on fit 4's core in ares (`sapx`): the data track fed from the cart's pack through the core's sector
port, the options menu, the PSG on the 32X. This round: the status bar's split no longer missed (the stack's VSSWAP /
HWIN), sprites cut at the status bar, **the settings and the HIGH SCORE saved on the EverDrive's SD card** (the BootCamp
`sdcard/` kit's commands 76 / 77, read back by a second launch), **MUSIC VOLUME** and the game's own CD fades (command
104). From power-on with the recording: 36 of 45 screenshots within 5 % of Mednafen's pictures, the status bar right in
all. The SD-card kit is `console_sd_v2` (`Sapphire_EDCD.32X`, fit 4's `mega-pro.rbf`, the music disc). Not yet on a
console; ares gives ~14 pictures a second in stage play.

**Saves (13 Nov 2026, [docs/63](docs/63_THE_SETTINGS_AND_THE_HIGH_SCORE_ON_THE_SD_CARD.md)):** the options menu's
settings and a HIGH SCORE (the game has none of its own) kept in the EverDrive's battery RAM, which its OS keeps on the
SD card. ares only; the cart core's ports are still to write.

**Route to the console (13 Nov 2026, [docs/62](docs/62_GATE_OF_THUNDERS_CORE_AND_THE_ARCADE_CARD.md)):** the owner's choice -
Gate of Thunder's console-proven cart core with the Arcade Card added. The card is written and equal to Mednafen's
(`fpga/gotcore/sap_ac.sv`); the combined core runs in Gate of Thunder's bench equal to the host
([docs/64](docs/64_THE_COMBINED_CORE_IN_GATE_OF_THUNDERS_BENCH.md)) and **fits the EverDrive PRO's FPGA and meets timing at 50 MHz** (99 %, +0.961 ns:
[docs/65](docs/65_THE_FIRST_FIT_KIT.md)). ares has the core as its EverDrive PRO
`sapx` model ([docs/66](docs/66_THE_ARES_MODEL_OF_THE_CART_CORE.md): 30,000 frames from power-on equal to the PC machine);
the program on the core is next. The save will go into the EverDrive's battery RAM by the stack's SD-save commands; the game
does not save on the console yet.

**Latest (13 Nov 2026, [docs/60](docs/60_THE_NEW_ARES_AND_ITS_TRAPS.md)):** on the owner's new ares (v1.9, with the
error traps Dracula X and Gate of Thunder built from their console runs). The live build from power-on, through the
options menu, a stage select and the whole recording, with `ARES_32X_TRAP=1`: no access the console would stop on.
Sapphire's stand-in has its own row in the trap table; SELECT is never given (as both cores); the two SH2s share the
background by a line that moves and count its colours together - **28.4-30.0 pictures a second by stretch (29.9 the
median), 99.1 % of the pictures two frames after the one before**. ares's picture rate is not the console's (Gate of
Thunder: 55 there, about 15 on the console), and **the cart core this build needs is not built: whether it fits the
EverDrive's FPGA is the next thing to measure** (docs/60 section 8). **[docs/59](docs/59_THE_WHOLE_GAME_AGAINST_MEDNAFEN.md)
(12 Nov):** the whole recording played in ares
(74,277 game frames, into stage 5) and its screenshots compared with Mednafen's pictures. Eight faults found and
mended - the pictures stopped after game frame 65,535; the plane came back as it was left; frames whose lines scroll
one by one (662 of them); the backdrop's colour; the boss's fire; lines with the background off - and the background
now drawn on the 32X layer throughout, by both SH2s. From power-on in ares: 59.9 game frames a second, **27.0-30.0
pictures a second by stretch (29.7 the median; before: 20.2-29.6), 97 % of the pictures two frames after the one
before**, 248 of 265 screenshots within 5 % of Mednafen's picture and none more than 13 % apart (effects the game
alternates frame by frame, seen at one phase). Nothing has run on a console. **[docs/58](docs/58_OPTIONS_MENU_STAGE_SELECT_AND_SPEED.md):** an options menu on START - a stage
select (a new game from stage 1-5), lives, infinite lives, autofire, music and effects volume, credits -
tried with the pad in ares; the crash at the game's start mended (a 64-entry array overrun in the plane's colour pack);
and stage 1 at the game's speed: from power-on in ares 59.9 game frames a second throughout and 25-28 pictures a
second (stage 1's start: 27.0, from 2.2), the sound effects 0.977 against Mednafen's PSG. The cart's ports for the menu
exist in ares's model only; nothing has run on a console. **[docs/57](docs/57_STAGE_1_AT_THE_GAMES_SPEED.md):** the pad
from COMM4, the picture's rule, and a speed measure that was wrong (a test start's colours are not the game's).
**[docs/56](docs/56_THE_RING_FETCHED_AT_ONCE.md):** the sound effects no longer drop out: the Sub-CPU
fetches the PSG ring's new writes in one copy (an existing 68000 routine, no listener change). In ares over 15,464
game frames the PCM chip follows Mednafen's PSG at 0.95. **[docs/55](docs/55_THE_MACHINE_AS_THE_STAND_IN_AND_THE_EFFECTS_IN_TIME.md):** the cart's stand-in in ares
is now the machine itself (no translated code): its PSG writes equal Mednafen's one for one, and the sound effects on
the PCM chip follow the game (0.96 against the exact PSG into stage 1; a 3 s silence later is open). Command 103 is in
the BootCamp's stack. **[docs/54](docs/54_THE_PSG_ON_THE_SEGA_CDS_PCM_CHIP.md):** the sound effects - the PC Engine's PSG played
by the Sega CD's PCM chip, a channel for a channel; the cart only logs the PSG's writes and the SH2s do nothing for it
(ares; the stack's command 103 is on a branch). [docs/53](docs/53_THE_PACK_FOR_THE_CARTS_CPU_AND_THE_MACHINE.md): the pack read by the
cart's own CPU side (RTL), and the machine from power-on as a library, 74,656 of 75,000 frames equal to Mednafen.
**11 Nov 2026, [docs/52](docs/52_THE_GAME_IN_THE_CART.md):** the game in the cart: one 14 MB `.32X` (the
BootCamp's packed launcher) holds the program, the data track and the blocks; the disc keeps only the music. In ares the
stage 1 to 2 window ends equal to the PC's with nothing read from the disc. Not yet on a console.
[docs/51](docs/51_THE_CONSOLE_LOG.md): a log for the console, read over USB after the run, never on the screen
([docs/50](docs/50_THE_SOUND_AGAINST_THE_REFERENCE.md): the stand-in's sound against the reference, part by part).
[docs/49](docs/49_THE_DATA_TRACK_IN_THE_CART.md): the data track packed for the cart, 14.8 MB to
6.72 MB (each different sector once, compressed), read back equal; stage 1 plays the same from it as from the disc.
[docs/47](docs/47_THE_HARDWARE_PAGE_IN_RTL.md): the CPU's memory, the hardware page, the PSG and the
ADPCM in RTL, each equal to Mednafen's behaviour over the game's windows. [docs/46](docs/46_THE_TITLE_CLEAN.md): the title and the intro draw as the reference in the
live ares run (the first picture's VRAM and colours reach the player). [docs/40](docs/40_THE_GAME_LIVE_IN_ARES.md): the game plays live in ares from power-on, with
the pad: the title, the briefings and the stages, through the fast build's FIFO player, with the cart CPU's stand-in
running the game. [docs/39](docs/39_THE_WHOLE_GAME_IN_THE_CART.md): the whole game's code fits the cart (the card in
page 6, the blocks in combinations loaded from the CD).

Status: **M0 (the reference and the measurements) done 7 Nov 2026** ([docs/02](docs/02_M0_MEASURED.md)). Mednafen runs
the game headless with the Arcade Card's reads and writes tracked. The boot fills the Arcade Card's 2 MB from
LBA 7220. With no input, the attract demo plays stages 1-4 whole. RAM `$0E15` is the stage index, and writing
4 there plays stage 5. Each stage reloads 1,128 KB of the Arcade Card (`0x0A0000-0x1B9FFF`) from a 724-sector
grid at LBA 3600. **The Arcade Card is never written in play**, so on the 32X it is the cart. The game's own
writable RAM is ~40 KB. The code runs from Super RAM and is busy about 40 % of a frame. The background fits
the Genesis' 4 palettes × 15 exactly on stages 3 and 4, at 96 / 88 % on stages 2 and 5, and at 63 % on
stage 1. **D1, both carts** (the owner, 7 Nov 2026; [docs/03](docs/03_D1_TWO_CARTS.md)): the Arcade Card's six
images (boot, stages 1-5) come to 113 regions of 64 KB, 17 of them shared. They are laid out for the 14 MB
EverDrive (pages 0-6, a page a stage) and the 4 MB RAM cart (shared regions resident, a stage pack loaded at
each stage). Every image rebuilt from either cart equals the game's own. Each stage has 832-1,216 KB left for
its program. **M0b done** ([docs/04](docs/04_M0B_RASTER_CODE_SOUND_REPLAY.md)): one raster split at line 203
(playfield / HUD) and no line scroll. The code is a kernel in Super RAM banks 68-74 plus a per-stage overlay in
banks 75-77, with the wait loop at `$68:045A` (busy 37-42 %). Stage music is CD audio, plus ADPCM voices and
PSG effects; the demo's music is the PSG's. The demo cycle (560 s) and stage 5 replay from a fresh core with
every frame's hash and the sound log equal: M2's reference recordings.
**M1 done** ([docs/05](docs/05_M1_TEST1.md)): each stage's frame drawn the REV way is exact in ares, 0 of 71,680 pixels
off on all five stages, on the 4 MB RAM cart and as an EDCD boot from the EverDrive PRO. The background is on the
Genesis plane, the sprites on the 32X, and the status bar is Genesis sprites (D3: the Sega CD's 68000 builds them in
the port). On the PC the conversion is exact over 1,864 frames; only stage 1 needs its colours merged. Found on
the way: the stack's command 78 had no H interrupt in a cartridge boot (fixed: CD32X-BootCamp PR #1, merged as `1eaff00`; ledger §21b).
**M2 done** ([docs/06](docs/06_M2_TRANSLATION_AND_THE_ARCADE_CARD.md), [docs/07](docs/07_M2_EVERY_RECORDING_ALONE.md)): the game's
code is recompiled to C, with an Arcade Card model, and checked against Mednafen's instruction trace. In six windows,
10.2 million instructions and 321,416 card reads are all equal, at Mednafen's clock to the master cycle. Then the
host build runs alone, with no trace, on the recorded inputs. The whole demo from power-on is 33,599 frames and 990
million instructions: the boot's Arcade Card load, the intro, stages 1-4 and every load. Every frame's RAM, VRAM
and Arcade Card is equal to Mednafen's.
**M3 step 1** ([docs/08](docs/08_M3_THE_RUNTIME_ON_THE_PC.md)): DraculaX's 32X runtime, with the Arcade Card added, runs the game
on the PC. Over 600 frames of stage 3 it stops at the same 777 waits as the exact host, with equal state at 767. At
the other 10, one byte differs, because an interrupt lands on another instruction (the data port's wait states,
which the runtime doesn't model, as in DraculaX).
**M3 step 2** ([docs/09](docs/09_M3_THE_SH2_EQUAL_TO_THE_PC.md)): the same runtime on the master SH2 in ares (console timing)
ends stage 3's 600 frames with rt_pc's hash. To get there, the six RAM banks the game writes (68, 69, 6B, 74, 75, 85)
had to be in SDRAM. It takes 3.95 32X refreshes a PC Engine frame (about 15 fps). Next: room in SDRAM for more hot
code, then DraculaX's speed rounds.
**The Arcade Card in the EverDrive's FPGA** ([docs/10](docs/10_THE_ARCADE_CARD_ON_THE_EVERDRIVE.md)): the carts are the 14 MB
EverDrive PRO with Sapphire's FPGA core (krikzz's SSF mapper plus the card as hardware, `fpga/`), the 4 MB plain
EverDrive and the 4 MB RAM cart (card in software); bank 31 is never used. The engine matches the PC model on
every read (the game's 501,783 and 300,064 random ones). In ares the speed test is exact with it, in 1,625
refreshes against 1,947 (2.71 a frame). Next: the Quartus build on the owner's PC, then the console.
**The engine writes the cart; the hot set from 600 frames** ([docs/11](docs/11_THE_POKE_AND_THE_HOT_SET_FROM_600_FRAMES.md)):
on the 14 MB cart the game's writes to four of its RAM banks go to the cart through the engine (the poke), which
frees 32 KB of SDRAM. The hot code is now chosen over the whole 600 frames, not the 60-frame check window. Stage
3: **1,062 refreshes on the 14 MB EverDrive + core (1.77 a frame)**, 1,846 on the 4 MB carts, both exact.
**Every stage** ([docs/12](docs/12_EVERY_STAGE_ON_BOTH_EVERDRIVES.md)): stages 1-5, each with its own regions, banks
and hot set from its 600 frames, exact against rt_pc on both carts. With the core 0.91-1.77 refreshes a frame,
the 4 MB plain EverDrive 1.65-3.08 (the game and runtime only, no drawing yet).
**The instructions the game writes** ([docs/13](docs/13_INSTRUCTIONS_THE_GAME_WRITES.md)): three `JMP`s the game rewrites
into other instructions each frame were interpreted 11,500-14,700 times a stage; now translated (1-3 % faster).
With the core 532-1,055 refreshes for 600 frames, the 4 MB plain EverDrive 985-1,829.
**The card streamed to VRAM** ([docs/14](docs/14_THE_CARD_STREAMED_TO_VRAM.md)): the game's `TIA` from the card to the VDC
(its graphics, 316-492 KB a stage in 600 frames) in one loop of the runtime's. With the core **528-883 refreshes
(0.88-1.47 a frame)**, the 4 MB plain EverDrive 953-1,407, every hash exact.
**The hot code reads what the game writes** ([docs/15](docs/15_THE_HOT_CODE_READS_WHAT_THE_GAME_WRITES.md)): written operands and
rewritten instructions in the hot assembly, the card's stream in one go. With the core **443-725 refreshes (0.74-1.21
a frame; stages 2-5 under one)**, the 4 MB plain EverDrive 912-1,246, every hash exact.
**The picture** ([docs/16](docs/16_THE_PICTURE.md)): **the game on screen in ares**, the background on the Genesis plane, the
sprites on the 32X, the status bar in its own band (the line-203 raster split by per-line H scroll and command 78).
Stage 3's screenshots equal the PC's pictures, which equal Mednafen's screen but for the 16-cells-a-line sprite limit.
Next: speed (22-27 frames a second with drawing; [docs/17](docs/17_SPEED_FIRST_LOOK.md): the background's job must stop holding the game; [docs/18](docs/18_WHERE_THE_FRAME_GOES.md): half the master's time is the sprites' 32-cell cache, which on the 14 MB cart should keep all 512 cells; [docs/19](docs/19_KEPT_CELLS_AND_THE_SPLITS_IN_STEP.md): kept in the cart by the engine's poke, and the status bar's split kept in step by sending the list at the blank), stages 1-2's colours.
**The CPU in the cart** ([docs/20](docs/20_THE_CPU_IN_THE_CART.md)): for a solid 30 frames a second at the game's speed, the HuC6280 goes into
the 14 MB cart's FPGA and the 32X only draws. MiSTer's HuC6280 core (GPL, fetched, not copied) runs Sapphire's
600-frame windows of stages 1, 3 and 5 (52.9 million instructions) with no difference from Mednafen in any register
or access. With the VDC's timing in RTL (docs/21-23) the core runs each 600-frame window from models alone and ends where Mednafen ends
(stage 5 every byte; stages 1 and 3 but a few stack bytes). Next: the FIFO to the SH2 and the hardware page in RTL.

No game data is in this repository: no disc tracks, BIOS, save states, captures or anything converted from
the game (`.gitignore`). You supply the disc and the System Card; everything made from them stays in a work
folder.

## Steps

```
W=work                                                    # anything; ignored by git
mkdir -p $W/sys && cp <your>/syscard3.pce $W/sys/
bash core/build_core.sh $W                                # Mednafen PCE core + DraculaX's exports + the Arcade Card's
python3 tools/make_disc.py "<disc>.cue" "<Track 02.iso>" "<Track 17.iso>" $W/disc
python3 tools/setup_states.py $W 560                      # power-on through the demo, a state every 5 s
```

Then docs/02's "How to make it all again". Python 3 with numpy and Pillow; Linux (the core is a `.so` driven
through ctypes).

## Tools

| | |
|---|---|
| `core/build_core.sh`, `core/dumpvid.*` | DraculaX_32X's core: beetle-pce `b96c11e` and its nineteen exports |
| `core/sapphire.cpp`, `core/sapphire_patch.py` | the Arcade Card: `actrack_get()` (per byte: BIOS wrote, game wrote, game read), `acstat_get()` (port accesses), `acram_copy()` (the 2 MB) |
| `tools/pcehost.py` | DraculaX's libretro host, plus `ac_track()`, `ac_stat()`, `ac_ram()` |
| `tools/make_disc.py` | a Mednafen cue from the IsoBuster cue's TOC; audio as silent sparse files |
| `tools/setup_states.py` | power-on, RUN, the demo: `states/idle_NNN.st` and the CD READ log |
| `tools/m0_stage.py` | one stage from a demo state: captures, RAM / Arcade Card trackers, CD reads |
| `tools/m0_discmatch.py` | which CD RAM / Super RAM / Arcade Card blocks are disc sectors verbatim |
| `tools/m0_cpu.py` | where the code runs, interrupts, the hottest spans |
| `tools/make_packs.py` | D1: the Arcade Card's images from the game, cut into 64 KB regions, laid out for the 14 MB and 4 MB carts, each image rebuilt and checked |
| `tools/m0b_run.py` | M0b: a recording (the demo from power-on, or a state + pokes) with every frame's hash, line log, stage, Arcade Card reads and the sound log; `verify` replays it from a fresh core |
| `tools/m0_code.py`, `tools/huc6280.py` | M0b: the code map per stage (banks, disc sources, written code, the hottest spans disassembled; the disassembler is DraculaX's) |
| `tools/m0_sound.py` | M0b: DraculaX's sound analyser on a recording or a stretch of it |
| `tools/m1_capture.py`, `tools/m1_testframe.py`, `tools/colorize.py` | M1: a frame (tables as at the display's start, the line log) → the CD32X test frame (DraculaX's converter: any Genesis map size, each line's CR, the 16-cells-a-line sprite limit, `--hudspr` / `--hud32x`) |
| `tools/m1_checkall.py` | M1: every 10th frame of every stage through the converter, each HUD way |
| `tools/m1_aresdiff.py` | M1: ares's screenshot against `expected.png` |
| `satest/`, `cd32x/apply.sh` | M1's test ROM (DraculaX's `dxtest`: the map by command 63, any size) and the build tree from a BootCamp checkout |
| `tools/m2_code.py`, `m2_recomp.py`, `m2_trace.py`, `m2_tracedump.py`, `m2host/` | M2 (DraculaX's, for Sapphire's recordings and slots): the code blocks, HuC6280 → C, the trace checker; `m2host/ac_model.c`: the Arcade Card |
| `tools/m2_run.py` | M2: the host build alone from a window, frame by frame against the recording (`--long` to its end) |
| `tools/m3rt/`, `tools/m3_speedtest.py`, `tools/m3_build_rtpc.sh`, `tools/m3_cmp.py` | M3 (DraculaX's runtime, with the Arcade Card): `rt_pc`, the state file, the comparison with the exact host |
| `tools/m0_replay.py`, `tools/m2_runs.py` | DraculaX's tools opening Sapphire's recordings |
| `tools/genesis_fit.py` | DraculaX's: does each screen's background fit the Genesis' 4 palettes of 15 |

## The Arcade Card, as the game uses it

- Port-addressed RAM: 4 ports (`$1A00-$1A3F`), each a 24-bit base, offset, increment and control; data read and
  written a byte at a time through the port's data register (banks 40-43 map it into the CPU's space).
- Sapphire: 2 MB filled at boot; `0x000000-0x09FFFF` and `0x1BA000-0x1FFFFF` stay; `0x0A0000-0x1B9FFF` is
  each stage's; nothing written in play. 84-548 port reads a frame on average, up to ~10,800 in a frame.
