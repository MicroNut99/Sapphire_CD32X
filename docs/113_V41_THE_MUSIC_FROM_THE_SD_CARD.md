# 113. v41: the music from the SD card - MD+ (28 Nov 2026)

**State: untested on the console.** The owner: "Convert this game to MD+ ... go back to bootcamp to learn more"
(krikzz's mega-ed-pub), then Dracula X's plan for the same (a 68000 program in place of the Sega CD's side), then "Go".

## Read first
BootCamp docs/14 and ledger section 40 (MD+ from a 32X: OutRun CD32X V33-V38 on the console), `mdplus/merge_mdp.py`,
`mdplus/merge_nocd.py`; Mega Man X CD32X docs/15; krikzz's `mapper/lib_base/mdp.sv`. What this game has:
- **The core has MD+**: fit 1's Quartus log elaborates `everdrive:everdrive_inst|mdp:mdp_inst` (Gate of Thunder's
  `topcfg.sv`, `MDP_ON`); every fit since is that tree. No FPGA build.
- **Window 0 under the overlay is free**: MD+ answers at cart 0x03F7F6-0x03FFFF while open; window 0 is bank 15 (the
  program, 0x000000-0x0213D0; the ADPCM mirror 0x050000-): 0x03F7F6-0x03FFFF zero in the pack, nothing written there.
- **Nothing in play needs the Sega CD's drive** (the data from the pack, the PSG / ADPCM on the 32X's PWM): the music is
  all it gives. Without the Sega CD at all needs the 68000 program for commands 48, 52, 57/58, 68, 76/77, 78, 79, 101,
  104, 105 and the pad at every blank - **Dracula X is writing it** (the same command set); Sapphire takes it then.

## Found: v38-v40 had no CD music
`GOT_AUDIO` (the engine's CD-DA followed: commands 45 / 54) was set only with `MUSIC=` (the music disc's build). v37 was
built with it; v38, v39, v40 were not - no music on the console with any disc. Now on in every build (`AUDIO=1`;
`AUDIO=0` for ares comparisons with docs/103-112, measured without it).

## v41 (`MDP=1`, default; `tools/saeng_disc.sh`)
1. The build's copy of the stack: `mdplus/merge_mdp.py` (command 105, the listener's route to 0x03F7FA), `MDP=1
   M1MDP=1`. **Its copy changed to words** (`SAFE_CART_XFER_W` for `CHILLY_RV_MEMCPY`): mdp.sv takes a write only with
   both byte strobes, and the cartridge-boot listener copies bytes unless built `M1WORDS=1` (BootCamp docs/14 step 2),
   which would also put the SD save's copies in words. Found in ares: with the bytes MD+ saw no command.
2. The launcher (`edboot/edcd_md.s`, the copy): MD+ opened and closed once from work RAM, RV = 1, before it starts the
   Sega CD - krikzz's `mdp_mode` then stays in MD+'s mode whatever the Sega CD writes at 0xA12000 (Mega Man X docs/15).
3. The program (`eng.c SAP_MDP`): the first music change sends 105 with a stop (0x1300) and reads "RATE" at 0x03F7F6
   (`eng_mdp` 1); then play = 0x12tt (repeated) / 0x11tt (once), stop = 0x1300, after waiting (3 blanks at most) for
   0x03F7FE to read 0. No "RATE": the drive's 45 / 54 as before. STATUS: `MUSIC FROM MD+ / DRIVE / ?` and the count.
4. `tools/sap_mdp_cue.py`: `Sapphire_EDCD.cue` / `.bin` (372 MB) from `Sapphire\Session 1`, the music disc's numbers.
Not done: fades and MUSIC VOLUME with MD+ (no volume command known: BootCamp docs/14 "Not known").

## ares (the owner's ares_android main v1.14 merged into the local branch: its MD+ model, `mdp.hpp`)
- A test cue beside the launcher: `[MD+] track 15 once`, `track 12 once`, `track 13 repeated` (title), `stop`,
  `track 3 repeated` (stage 1); `eng_mdp` 1. Rates as v40 (49.0 / 37.8 / 22.2; within docs/112's spread).
- No cue, v37's music disc: `eng_mdp` 0, the drive's music plays (audio level 0.137 at 9,490).

## The kit: `console_sd_v41` - all four in one folder on the SD card
`Sapphire_EDCD.32X` (md5 93b6b72f), `Sapphire_EDCD.cue`, `Sapphire_EDCD.bin`, `mega-pro.rbf` (fit 4). The Sega CD still
attached; no disc needed. Not known until the console: the OS's MD+ with this .cue (a zero data track); the mode.
