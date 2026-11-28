# Pick-up notes for the next Claude session (7 Nov 2026, after docs/08)

Read `CLAUDE.md` first.

## 1. Where it stands

- **M0 done** (docs/02). Mednafen boots the disc with the Arcade Card, deterministic from power-on; the attract
  demo is the recording source (stages 1-4); `$0E15` = stage index (4 = stage 5).
- **Open, in this order:**
  1. **D1 decided: both carts** (docs/03). `tools/make_packs.py` lays out the Arcade Card for each; every later
     build makes both (the 14 MB one `CART=ED`, pages switched; the 4 MB one loading `STGn.PAK`).
  2. **M0b done** (docs/04). Left from it: stage 5 recorded with real inputs to its end, and where LBA 8244-8819 /
     8956-11003 go (the later scenes, the ending). The reference recordings are `inp/demo.npz` and `inp/st5.npz`.
  3. **M1 done** (docs/05). D3: the HUD as Genesis sprites, built by the Sub-CPU in Word RAM in the port (a
     stack command at M3). The VSPLIT / MODE1 fix: CD32X-BootCamp PR #1, merged as `1eaff00` (clone at
     `/home/claude/cd32x-bootcamp`); ledger §21b written (MicroNut99/docs `009a13a`, clone `/home/claude/docs`).
  4. **M2 done** (docs/06-07): the translation, our clock, and the host alone: the whole demo from power-on equal
     to Mednafen every frame (`work/tr/<window>`, `work/m2check`, `work/m2gen`, `work/m2`). 
  5. **M3 step 1 done** (docs/08): `rt_pc` (`work/rtobj`, C from `work/m3gen`, state `work/sp/st3.bin`).
  6. **M3 step 2 done** (docs/09): `saspeed/` in ares equal to `rt_pc` (hash `66AC699E`). Build tree `work/bc3`
     (`cd32x/apply.sh`), state `work/sp/st3r.bin` (`AC_REGIONS`, 13 regions), code sets `work/sel_st3c` (all C) and
     `work/sel_h200` (hot asm, `SPLIT_MIN=200`), `SDRAM_BANKS=0x68,0x69,0x6B,0x74,0x75,0x85`. Check a bank set on the
     PC first with `RUN_RW=` (rt_pc rebuilt with `-I work/m3gen`). 3.95 refreshes a frame. **Next:** room in SDRAM
     for more hot code (docs/09 §4; DraculaX's pool needs a stack change, so not without the owner), then
     DraculaX's speed rounds (its docs/19 on).
  7. **The EverDrive's FPGA** (docs/10): `fpga/` (the engine, krikzz's mapper with it, the Quartus kit, sims, the
     ares patch). ares with the engine: `/home/claude/ares_android` branch `sapphire-ac-engine` (local, not pushed;
     `fpga/ares/*.patch`), `ARES_ACE=1`. **Waiting on the owner:** `Sapphire\fpga\quartus\build_sapphire.bat`
     (fit / timing / `mega-pro.rbf` into `fpga\quartus\out`). Carts: 14 MB EverDrive PRO + core (`EDCD=1 ACE=1`),
     4 MB plain EverDrive (`EDCD=1`), 4 MB RAM cart; bank 31 never. Then: the HuC6280 core on the cart (step 2).
  8. **docs/11:** the poke (engine registers `$1AC2-$1AC5`), the hot set from `work/tr/st3_600` (the whole 600
     frames). Best: 14 MB + core `SDRAM_BANKS=0x69,0x85 ACE=1` with `work/sel_f300` (1,062 refreshes); 4 MB
     6 banks with `work/sel_f700` (1,846). `/tmp/runf.sh` was the run script (in docs/11's how-to).
     **Waiting on the owner:** the console runs of `Sapphire\console_test\ace` (14 MB + core) and `plain\`
     (4 MB plain EverDrive): a photo of each end screen. Quartus done (docs/10 §2b: 3,677 LEs, timing met).
  9. **docs/12:** every stage: `work/sp/st{1,2,4,5}.bin`, `work/tr/st*_600`, `work/sel_st*`, `work/stage_run.sh`
     (= `tools/m3_stagerun.sh`). Next: the 14 MB build's profile, the VRAM in the FPGA, the console results.
  10. **docs/13:** `work/m2/patch_alts.json`, the translation `work/m3gen2` (rt_pc `work/rtobj2`); `sel_st*` reselected
     from it. Next: the alternatives in the hot asm, the VRAM port (17 %), rd/wr_slow, the console results.
  11. **docs/14:** `rt_tia_card_vram` (rt.c) from `block_move` (m2_recomp RUNTIME_C). After a regeneration copy
     `m3gen2/huc_rt.c` into every `sel_st*` folder (select / split keep the old one).
  12. **docs/15:** m3_sh2 `SPLIT_DYN_LOADS`, PATCH_ALTS inline; `ac_stream`; `work/prof_run.sh` (ares profile by part:
     `PSTART`/`PEND` frames inside the test, which starts near frame 3300 now). Next: VRAM in the cart on the 14 MB
     (docs/15 §4), measured first.
     **Waiting on the owner:** `Sapphire\console_test` now holds docs/15's stage 3 builds (ares: core 552
     refreshes, plain 1,140, HASH `66AC699E`); a photo of each end screen before more is built on the engine.
  13. **docs/16, the picture:** `work/rtbg` (rt_pc with marks + bg2), `work/rip/` (the empty rip files),
     `work/pic_run.sh` / `pic_check.sh` (= tools/m3_picrun.sh, m3_piccheck_ares.sh), `work/pic_<st>_all.bin` (every PC
     picture), the split `work/sel_st3_600m` (SPLIT_MARKS=1). Build: docs/16's how-to with `SEC=2`. The owner said
     not to burn a CD until the game is ready. Next: speed, colours (stages 1-2), sprite line limit, then play.
  14. **docs/17, speed:** SPLIT / LATE / command-78 shadowing tried, none faster: the background's job reads the live
     VDC model, so the master waits for it. Next: a copy for that job (map window, colours, tags; the tiles are the
     hard part, SDRAM has no room for VRAM), then `LATE=1 SPR_CMDS=64` pays.
  15. **docs/18:** the owner chose the FPGA's way (the 4 MB cart may stay slower). Measured: VRAM traffic small; the
     write log (`VLOG=1`) exact on the PC but slower in ares; the sprites are half the master (convert 21 %, the cache's
     search 19 %), 83 % of conversions being cells the 32-slot cache lost. Next: the test build on docs/03's 14 MB
     layout, then all 512 converted cells kept in the cart (engine pokes), found by number.
  16. **docs/19:** `KEEP=1` (cells at cart 0x170000) and `VS_SEC=1` (list sent by pace_vbi at the blank; command 78 by
     the secondary after it). Best build: `SEC=2 KEEP=1 VS_SEC=1`, about 24 game fps, screenshots exact but for
     line 203 now and then. Next: spr_clear, drawing on the secondary, the waits.
  17. **docs/20, the CPU in the cart** (owner: a solid 30 fps at the game's speed, via the FPGA's HuC6280). `fpga/huc/`
     (GHDL `ghdl-llvm`; `apt install ghdl ghdl-llvm`, and link libLLVM-18.so.18.1): the core exact on three whole
     windows. ares is v1.7 now (the owner: "use the new ares"): the engine branch rebased, ares-headless rebuilt.
     Next: the VDC's timing in RTL, the hardware page, the FIFO, rom1, the SH2's side.
  18. **docs/21-23:** `fpga/huc/vdc_timing.sv` (= the C model: run_eq.sh), the core in Verilator (run_vtb.sh: GHDL synth
     to `/tmp/vhuc/huc_cpu_dbg.v` first), the two together (run_vsys.sh; `RUN=1`: from models, the end against
     Mednafen's). Next: the FIFO and the SH2's side, the hardware page in RTL, Quartus.
  19. **docs/24, the FIFO:** `TB_FIFO=` on `RUN=1 run_vsys.sh` writes it; `fpga/huc/fifo_v32.c` rebuilds each picture's
     state from it; rt_pc `RUN_V32HASH=1` (`work/rtvh`) gives the runtime's. Next: the FPGA in ares (ares's PCE CPU as
     a stand-in), the SH2's build from the FIFO, the FPGA logic and Quartus.
  20. **docs/25:** `FIFO=work/fifo_st3.bin` in EXTRA plays the recorded FIFO in the picture build (screenshots after
     ares frame 4000: the disc loads 1.85 MB first). 24 pictures a second at the game's full speed; the waits are the
     stack's commands 79 / 78. ares's recompiler doesn't step the FRT: the watchdog gives the line.
  21. **docs/26, VSSWAP** (owner: change 79 / 78): CD32X-BootCamp branch `vsswap` (ledger 24b, docs `d696f4b`); the PR
     is the owner's to open/merge. `work/bc3` carries it. 263 pictures / 600 frames. Next: the sprites' cost.
  22. **docs/27:** 262 pictures: 198 at 2 refreshes, 54 at 3, 10 at 4 (`RTX=-DPACE_HIST`). A picture's drawing must end
     within ~1.4 refreshes for 2; the list rule (line 196) decides. Next: docs/27's list (sprite clears, tests, bg).
  23. **docs/28** (owner: FPGA cell conversion, exact): `fpga/huc/cellstore.c` (copy-on-write from a frame boundary);
     rt_pc `-DSPR_FPGA_CELLS` + `RUN_FIFO_CS=1` (EXTRA_C=fpga/huc/cellstore.c): pictures identical. Next: cellstore.sv,
     the SH2's read path, the ares board model.
  24. **docs/29, the store in ares:** board model `fpga/ares/0002-ares-sapphire-cells.patch` (`ARES_CELLS`, `ARES_CELLS_VRAM`,
     `ARES_CELLS_LEAD=0`); the store follows the SH2's count (reg 0xca) and answers only after the unlock (0xcb a5/5a).
     `pic_check.sh st3 work/sel_st3_600m <tag> ...` with `EXTRA="SEC=2 VS_SEC=1 VSSWAP=1 FPGA_CELLS=1 FIFO=work/fifo_st3.bin"`;
     `work/hist.sh <tag>` reads the pacing histogram (`RTX=-DPACE_HIST`). 264 pictures, exact, but no faster than KEEP.
     Next: docs/27's list; cellstore.sv; what reads the engine window at start-up.
  25. **docs/30, the background's list faster:** `WIN_FOR_DIRTY`, `win_count` kept, the journal in SDRAM; 311 pictures
     (70 / 205 / 25 / 11 at 1-4 refreshes), all identical on the PC. `work/prof.sh <tag>` (BG2PROF=1) times bg2's steps.
     Next: the tiles' hash and mask from the FPGA (the heavy lists' 120 lines).
  26. **docs/31, the tiles' hash and mask from the FPGA:** `cs_tile` (cellstore.c), `BG2_FPGA_TILES` / saspeed
     `FPGA_TILES=1`, ares window 0x1B8000. 320 pictures (76 / 214 / 25 / 5). PC check: rt_pc with `-DSPR_FPGA_CELLS
     [-DBG2_FPGA_TILES]` + `EXTRA_C=fpga/huc/cellstore.c`, `RUN_FIFO_CS=1 RUN_BG2_TILE_CHECK=1`. Next: the boss's sprites.
  27. **docs/32:** pic_extras' number blocks drawn only where they change (37 -> 19 lines); `SPRPROF=1` times the
     master's sprites (1,800 clocks a cell: the frame buffer shared with bg2's tables). Next: VRAM read from the FPGA,
     the 64 KB freed, rt_bg2's tables to SDRAM (no journal).
  28. **docs/33, 30 fps:** tiles' tags/hashes in SDRAM (`bg2_ttag`, `bg2_thash`); fifo_play draws at most every 2nd
     frame. 292 pictures, 282 at 2 refreshes (10 slow: the stage's first pictures, one boss). PC reference remade
     (`work/pic_st3_all.bin`; old `.docs32.bin`, `work/rtbg.docs32`). Open: line 0's V scroll late in 3 of 21
     screenshots (the commit vs the raster).
  29. **docs/34, cellstore.sv:** the store in RTL on a 16-bit memory port (cells, tiles, count-following cursor, unlock,
     held register writes, the SH2's reads first); `RUN_LAT=<n>` the memory's latency; `fpga/huc/run_eqcells.sh work/fifo_st3.bin work/tr/st3_600/vdc_start.bin 600 2`: equal to cellstore.c
     at every lock (every 1, 2, 3). Next: the PSRAM mapping, the engine window decode, the VDC feeding the cursor.
  30. **docs/35, the top line:** BootCamp `vsswap` 5403e34 (ops 2 / 3 wait for the 32X's blank too; ledger 24b, docs
     f81fc3f): VSRAM's top never at line 0 now. ares `ARES_VSRAM_LOG=<frame>` (fpga/ares/0003). Open: the status bar's
     split late ~1 picture in 10 (command 79 masks the H interrupt). HWIN (ledger 31) tried from its text: worse.
  31. **docs/36, playing it:** `inp/play1.npz` (tools/m0b_play1.py: a 1P run from power-on), window `tr/p1_8600`,
     `sp/p1_8600.bin` (= `p1`), selections `sel_p1`, `sel_p1_600m`. `SPLAY=1`: pad 1 to the game, endless; ares presses
     via `PRESS="--press f:BC ..." pic_run.sh`. DIAG areas moved into `diag_area[]` (they were in the master's stack).
  32. **docs/37, every stage:** `LIVES=1 tools/m0b_play1.py 75000 playL` (lives CD RAM $A00C held; core `rampoke`).
     Windows `tr/ps<k>_600`, `sp/ps<k>.bin` (stages 1-5 at 8150 / 21650 / 37750 / 52450 / 66400). Translation `m3gen3`
     (m2 merged with playL's code, `m2_excluded/F8_85f9b51329` left out), rt_pc `rtobj3`, picture runtime `rtbg3`.
     Selections `sel_ps<k>_600m` (stage 1: `sel_ps1_1500m`). All five play in ares (SPLAY=1).
  33. **docs/38, a stage change on the PC:** the engine writes the card's RAM (ac_engine_model.c); pack
     `AC_REGION_BASE=<printed offset>` keeps regions out of 0x1C0000-0x1FFFFF; a poked bank's code marked changed (rt.c).
     Window `tr/t12`, `sp/t12.bin` (stage 1 -> 2, 1,700 frames): rt_pc `-DRT_AC_FPGA` (/tmp/rtace3) with RUN_RW=0x69,0x85
     equal to all-writable. ac_engine.sv writes too (tb: 1,586,486 reads, 0 differ); ares fpga/ares/0004. rt_pc's cart:
     state at 0x080000. Next (docs/38 end): card in an unmapped page, stage blocks per page, CDR=1, power-on.
  34. **docs/39, the whole game in the cart:** the card in page 6 (`CARD=1`, stack `CART=16 M1PAGE=1`; pack
     `AC_CARD_AT=0xC00000 AC_CARD_N=32 AC_CARD_OUT=`, `PACK_CUE=`; rt_pc `RUN_CARD=`); `saspeed/game_files.h` (102 DXTRACK,
     103 + IMAGE24 the card, 104+ the combinations); `tools/m3_pagemap.py` (`m3gen3/pagemap_playL.txt`); the blocks in 11
     combinations (`tools/m3_combo.py`, `COMBO=1`, `saspeed_combo.blk`: `work/comboh`, built and put on one disc by
     `tools/m3_combo_build.sh`). Split: `COMBO_SPLIT=work:<12 windows> COMBO_OWN=... SPLIT_ASM=1 SPLIT_MIN=7000
     SPLIT_MIN_FOR="75,76,77:200"` (docs/39 §4). New windows `tr/c00 c02 c04 c06 c08 c10_600`. ares `ar_cbh`: c02 then c03
     loaded, boss -> briefing -> stage 2, hash b2fc64ab = rt_pc's (with the stack page: differs). Power-on state
     `sp/pon.bin` (CARD=2, CD ring at 0x160000 in COMBO builds). Next: ares's PCE CPU as the FPGA's stand-in (speed).
  35. **docs/40, the game live in ares:** `tools/m3rt/fifo_synth.c` (rt_pc `RUN_FIFO_OUT=`), `tools/m3rt/huchost.c` built by
     `tools/m3_huchost.sh work/m3gen3 work/huchost.so` (blocks' objects in `huchost.so.d`); ares patch
     `fpga/ares/0005-ares-huchost.patch` (`ARES_HUCHOST`, `ARES_HUC_STATE`, `ARES_HUC_TRACK`, `ARES_HUC_LEAD`, `ARES_HUC_LOG`);
     saspeed `FIFO_LIVE=1`; `tools/m3_live_run.sh work/sp/pon.bin work/tr/pon <tag> <frames>` (`PRESS="--press f:A ..."`).
     From power-on: title, briefing, stages. Open: sound, the interpreter != blocks.
  36. **docs/41, the music:** huchost's CD audio as FIFO type B; `tools/m3_music.py` (`work/music_cd32x.off`); saspeed
     `FIFO_CDDA=1` (off: no sound in ares yet, and a disc with the 14 music tracks leaves the title's background on the
     loading screen's tiles - with the stack's test track it is clean). Next: why.
  37. **docs/42, the title:** `tools/m3rt/rt_bg32.c`, saspeed `BG32=1` (in EXTRA for `m3_live_run.sh`): a background with
     more than 4 palettes drawn on the 32X layer in the sprite palettes' free entries. The title as the reference's.
  38. **docs/43, the music:** the owner's `Session 1/Track NN.wav` (uploads), linked as `work/music_cd32x/TrackNN.wav`
     (n - 1) and in `work/bc3/saspeed/music`; `EXTRA="BG32=1 FIFO_CDDA=1"`: the music in ares through the title and
     stage 1. Title presses: hold RUN ~30 frames.
  39. **docs/44, PSG and ADPCM:** `tools/m3rt/pce_sound.c` (in huchost.so; `io_psg_hook`, `rt_io_until`), ares patch
     `fpga/ares/0006` (ring at cart 0x3F0000, reg 0xcc), saspeed `PWM_SOUND=1` (crt0.s `sec_pwm_irq`). Effects heard in
     ares in stage 1; ADPCM at 0.87 against the reference; all together (`BG32=1 PWM_SOUND=1 FIFO_CDDA=1`) plays.
  40. **docs/45, the pad for real:** docs/40-44's "played" was RUN held (pad never sent; a start-up scan wrote reg
     0xcd; ares `--press` holds until the next). Fixed: fifo_play sends the pad, ares patch 0007 gates it; release
     presses with `--press f:`. Stage 1 played in ares.
  41. **docs/46, the title clean:** ares patch 0008 (pictures only after the unlock; DIAG `ARES_HUC_VCHECK=1`, the
     store's VRAM against the stand-in's), huchost's first picture sends everything, saspeed's picture number off in
     `SPLAY=1` (`PICNUM=1` keeps it). The System Card screen and the intro as the reference in ares.
  42. **docs/47, the hardware page in RTL:** `fpga/huc/huc_sys.sv` (memory decode, VCE, pad, IRQ controller, bus,
     timer), `psg.sv`, `adpcm.sv`. `HWRTL=1 fpga/huc/run_vsys.sh work/tr/st5_600 600` (stages 1/3/5 as docs/23, 0
     reads differ, ADPCM 0 differ, decoder vs Mednafen's 0); `fpga/huc/run_eqpsg.sh <log>` (vrtl `TB_PSGLOG=`, or
     `tools/m3_psgsyn.py`) vs Mednafen's PCE_PSG: 0. Next: the CD unit, the ares board on the RTL, Quartus.
  43. **docs/48 (under way), a whole stage against the reference:** `tools/m3_stageref.py` (reference pictures and
     sound from `playL`), huchost `HUC_MASKS`/`HUC_POKES` (the recording in ares), ares 0009 `ARES_HUC_WAV`,
     `tools/m3_stagecmp.py`. Found: the live build shows ~20-29 pictures a second (game slowed). Paused with
     `work/ar_s1L` (40,000 frames) and `work/stage1fx` not yet compared.
  44. **docs/49, the data track in the cart:** `tools/m3_trackpack.py disc/t02.iso track02.pak` (14.8 -> 6.72 MB:
     sectors once, LZ4 each), `tools/m3rt/trackpak.c` (all 7,599 equal), `SCSI_PAK=<pak>` for the drive model and the
     stand-in; stage 1 from the pack equal to the disc (`tools/m3_hucrun.py`, 710 sectors). `tools/m3_tiles.py`: 121,628
     tiles shown (3.7 MB). States need `PACK_CUE` (the drive) and the card in a file (`sp/ps1d.bin` + `.card`,
     `HUC_CARD`). The owner: the CD for music only; diagnostics that never touch the screen (DraculaX docs/172-173).
  45. **docs/50, the sound apart:** `REF_ONLY=psg|adpcm` (m3_stageref), `PSND_ONLY=` (stand-in), `tools/m3_sndcmp.py`;
     ADPCM from the playback's own nibbles (`io_adpcm_hook`, io_run at each frame's end): 0.47; the PSG clock for clock
     (`tools/m3rt/psg_c.c`, = Mednafen, `PSGC=1 run_eqpsg.sh`); the reference's writes through it: 0.91
     (`m3_psglog.py`, `psg_render.c`). Open: the stand-in's PSG writes differ from frame 8,500 (the driver reads something).
  46. **docs/51, the console log:** saspeed `SA_LOG=1` (with `FBCART=1`): 4 KB at cart 0x3EF000 by command 101 at the
     ring fills and combination loads; `tools/sa_log.py`, `tools/usb/sa_after.sh` (edlink memrd once, after the run: never during play, DraculaX docs/177); ares patch 0010
     `ARES_CART_DUMP=0x3EF000:4096:<file>`. Harmless in ares against a control run. Build: `EXTRA="SA_LOG=1 FBCART=1"
     tools/m3_combo_build.sh /abs/comboh /abs/sp/pon.bin - <tag> <frames>` (the combination root must be absolute).
  47. **docs/52, the game in the cart:** the BootCamp's PACKED-1 (`e283d48`, ledger §35 + 35b; build tree `work/bc4`).
     `CARDF=/abs/sp/t12k.card EXTRA="FRAMES=1700" tools/m3_sapk_build.sh /abs/comboh /abs/sp/t12k.bin <tag> <frames...>`
     builds `work/Sapphire_<tag>.32X` (`tools/sa_pack.py`) and runs ares from it; `tools/sa_sdram.py <elf> <dump> <n>`.
     saspeed `SAPK=1`. The engine is armed by three reads (RTL, C model, ares patch 0011, `ace_load`); interrupts are
     masked around commands 68/101; the frame buffer takes no 0x00 byte. ares only: end hash `b2fc64ab` at frame 1,700
     (10,000 ares frames take about 3.5 minutes; that run needs 60,000). Next: the live FPGA build reads the pack.
  48. **docs/53:** `tools/m3rt/sapk.c` + `fpga/huc/pak_read.sv` (`fpga/huc/run_eqpak.sh <.32X> <track>`): the pack by the
     cart's physical addresses; stand-in `HUC_SAPK=<.32X>`. `tools/sa_pack.py --live`, `tools/m3_live_pack.sh` (tree `work/bc5`).
     **The machine with no translated code:** `tools/m2_machine.py <gen> <m2mach> <sapm_pc>`; `work/sapm_pc sys/syscard3.pce -
     disc/sap_tab.bin inp/playL_masks.u16 [frames]` with `RUN_POKES=work/pokes_playL.u32` prints each frame's md5
     (`inp/playL_hashes.txt`): 74,656 of 75,000 equal. Gate-of-Thunder_CD32X and DraculaX_32X are the examples to follow.
  49. **docs/54, THE SOUND EFFECTS (the owner's #1):** the PSG on the Sega CD's PCM chip. `tools/tower/` (PC: `tower_render
     <psg log> <frames> <out> [updates]`, `tower_cmp.py`); the BootCamp's `TPSG=1` command 103 (branch `tpsg` at
     `/home/claude/cd32x-bootcamp`, ledger §36 on docs branch `tpsg-36`: the owner's to merge). Run: `TPSG_BC=/home/claude/cd32x-bootcamp
     EXTRA="BG32=1 PWM_SOUND=1 TPSG=1" PSND_ONLY=adpcm ARES_HUC_PSGRING=1 ARES_PCM_RAW=<file> WAV=<file> tools/m3_live_pack.sh
     /abs/sp/pon.bin /abs/tr/pon <tag> <frames>` with `HUC_MASKS` / `HUC_POKES`. Next: the ADPCM's nibbles the same way; the
     0.68 in ares; `sapm` in ares (docs/53) so the game's time is its own.
  50. **docs/55:** command 103 is on the BootCamp's main (`36a227d`; ledger §36 on docs main). **The stand-in is now the machine:**
     `tools/m3_sapmhost.sh work/m2mach_gen work/sapmhost.so`; run with `HOSTSO=/abs/sapmhost.so SAPM_SYSCARD=work/sys/syscard3.pce
     SAPM_TAB=work/disc/sap_tab.bin` + item 49's line (state and window arguments are not used). ares DIAG: `ARES_PCM_REGLOG=<file>`,
     `ARES_PSGRING_LOG=1`; `tools/tower/tower_ares_cmp.py <pcm raw> /tmp/psg_exact.s16 <window>` (`psg_render` of `psg_ref.log`).
     **Open, next:** the chip silent ~3 s from game frame 11,500: the reader falls over 1,024 writes behind while it keeps reading the
     count (each read a round trip through a busy 68000). Needs a listener change (a bulk copy of the ring to Word RAM, or a push at the
     vertical blank): **asked of the owner, not done.** Then the pictures with `ARES_HUC_PACE=1`.
  51. **docs/56:** done without a listener change - TPSG-2 fetches the ring's new writes in one go with the 68000's existing routine
     25 `copy_words` into Word RAM (BootCamp main `a5f9743`, ledger §36). ares, 15,464 game frames: 0.95 against Mednafen's PSG, no
     drop-outs. `m3_live_pack.sh` copies `hw_md.s` and `build.sh` from `TPSG_BC` too. **Next:** the game's speed in stage 1 in the live
     build (13-33 game frames a second in ares; 60 through the title), starting from the pictures with `ARES_HUC_PACE=1`.
  52. **docs/57 (read its first paragraph: its first headline was wrong):** `PADVB=1` (the pad from COMM4), `FIFO_LAG`; the
     32X-layer background only where the plane's pack fails. (A `SAPM_SKIP` start's pictures were black and white then:
     mended in docs/59, item 54.) `work/spd.sh <tag> <skip> <frames> [env]`.
  53. **docs/58:** the options menu (`SP_MENU=1`: START; STAGE 1-5, LIVES, INFINITE LIVES, AUTOFIRE, MUSIC / EFFECTS VOLUME,
     CREDITS), the stack's TPSG-3 (BootCamp main `f1ccdd8`, ledger §36), the cart's poke port (0xcf-0xd1) and
     stage select (0xd3 lives, 0xd2 stage) - **in ares's stand-in only (`fpga/ares/0014`, ares branch `sapphire-ac-engine`
     `10815be`); the FPGA's RTL for them is not written.** The secondary SH2's crash at the game's
     start: `rt_bg2.c colours()` (the template's bug: DraculaX's and Gate of Thunder's copies have it). The 32X-layer
     background ~20 times faster (`rt_bg32.c`: `bg32_prep` / `bg32_rows`, kept tiles, both SH2s, the SH2's own swap).
     **From power-on in ares: 59.9 game frames a second throughout, 25-28 pictures a second, stage 1's start 27.0 (was 2.2);
     the effects 0.977 against Mednafen's PSG.** Work folder scripts: `bld.sh [make vars]` (the live build into `bc5`),
     `full.sh <tag> <frames> [env]` (from power-on: screenshots, SDRAM dumps, the PCM chip) + `speed.py <tag>`,
     `warp.sh <tag> "<frame:buttons ...>" "<shot frames>"` (the pad alone, no recording), `spd.sh` with
     `RTX=-DBG32_FORCE` builds, `prof2.py <run dir> [t0 t1]`, `vars.py <dump> <dump> <names>`, `packfit.py <dumps>`,
     `warp_try.py` (the PC machine with pokes / `SEC_REMAP`). PC test of `rt_bg32.c` against the old `bg32_draw`:
     `tools/m3_bg32test.sh work/m2mach_gen <dumps in order>` (dumps: `sapm_pc` with `RUN_DUMP_EVERY` / `RUN_DUMP_FILE`).
     ares DIAG: `ARES_WATCH=<lo>,<hi>` (+ `ARES_PC=1`), `--stats`.
     **Next:** the console; the RTL for the menu's ports and the stage select (docs/58 §1-2); the plane pictures' two-or-three
     refreshes (the 68000's list) for a steady 30; a `SAPM_SKIP` start's colours; the pictures against the PC's, frame for frame.
  54. **docs/59:** the whole recording played in ares and compared with Mednafen's pictures (`work/full.sh` / `full2.sh`,
     `tools/m3_stageref.py` with `REF_AT=`, `tools/m3_sparsecmp.py`; the place's constant: ares frame - 721 = game frame, from
     power-on only). Eight faults mended: no picture after game frame 65,535 (the cell store's 15-bit count: `cellstore.sv`,
     ares `fpga/ares/0015`, `main.c`); the plane shown as it was left; more raster matches than four places; the backdrop
     (32X entry 0 = colour 0); the plane's traffic; **a `SAPM_SKIP` start is now the game's state** (item 52's warning is
     over: the skip runs at the first frame asked for; a skipped run's game frame is printed by `spd.sh`, it is not
     "ares - 721"); lines scrolled one by one (`V32` `xs` / `xsl`: every match; `rt_bg32.c` `b32_first` / `b32_next`);
     lines with the background off (colour 256 / colour 0 / burst, Mednafen's rule). **The background is on the 32X layer
     throughout** (`RTX=-DBG32_NOPREFER`: docs/57-58's rules with the plane). **From power-on in ares (G5, `8896fa7`): 59.9
     game frames a second, 27.0-30.0 pictures a second by stretch (29.7 the median), 97 % of the pictures two frames after
     the one before; 248 of 265 screenshots within 5 % of Mednafen's picture, the worst 13 % - effects the game alternates
     frame by frame, seen at one phase.** Work folder: `bench.sh <tag> <tree> <pack> "<game frames ...>"` (a build at places
     of the game, from skipped starts), `spd.sh` (`SHOTS="<frames>"`, `STATS=--stats`), `full2.sh` (a screenshot every 250),
     `pichist.py`, `stat.py` (`RTX=-DBG32_STAT`), `cmpsheet.py <ref> <run> <png> <ares frames>` (`F0=`), `sparsecmp.py`;
     `BCT=<tree> PK=<pack tag>` choose the build (`bc5` / `lpk` the default; `bc6` / `lp6` a second tree), `HOSTSO=` /
     `ARES_HUCHOST=` the stand-in (`work/sapmhost.so`, built by `tools/m3_sapmhost.sh work/m2mach_gen <out.so>`: **never
     rebuild it in place while a run has it loaded** - build under another name). References: `work/ref_250` (265 places),
     `ref_intro`, `ref_all`, `ref_s1b`. PC tests: `LINES=<line>` / `SPLIT=<line> tools/m3_bg32test.sh work/m2mach_gen
     <dumps>`; the stand-in's entries through a plain player: `tools/m3_synthtest.py <sapmhost.so> <skip> <frames>`.
     `RTX=-DSEC_TIMES` + `work/sect.py` / `stat.py`: where a picture's time goes (docs/59 §4: the background is 0.74 of a
     refresh for the master's half; a table kept in SDRAM for the FPGA's tile info was slower and is out).
     **Next:** the console; the RTL for the menu's ports and the stage select; the layer as a kept, scrolled surface
     (the 32X's line table: docs/59 §4 has what it takes) for a steady 30; a bigger kept-tile table (36 KB of SDRAM are
     free); `fifo_v32.c` and `rt_pc.c`'s players do not keep `xs` yet.
  55. **docs/60 (13 Nov, the owner: "Make sure to use the new ARES. It has PCE CD errors traps that could help"):**
     **ares_android v1.9, `a2e14e8`** - Sapphire's branch `sapphire-ac-engine` merged onto it (local, never pushed);
     `fpga/ares/sapphire-on-ares-v1.9-a2e14e8.patch` applies to it as it is (`fpga/ares/README.md`). The AI's build:
     `/home/claude/ares_build2/ares-headless` (the work scripts take `ARESBIN=`). **Run every test with
     `ARES_32X_TRAP=1`** (an `[32X TRAP] ... SH2 ...` line is a stop on the console) - the live build from power-on, the
     menu, a stage select and the whole recording print one line (the 68000's FM at the start) and no `[sapphire TRAP]`
     but the backup RAM's note. Sapphire's stand-in has its row in the cores' trap table (`everdrive-pro.cpp` `spTrap`:
     chip 1 after the start, SELECT, the CPU below $2000 via `huchost_pc`; `SAPM_BRAM_GARBAGE=1` / `SAPM_BRAM=<file>` in
     `sapmhost.c`: the game boots the same with the cart's unwritten backup RAM). **SELECT is never given** (X / Y / Z /
     MODE are nothing: Dracula X docs/132). The split line between the SH2s' parts of the background moves (`bg32_m`) and
     both count the colours: **the whole game in ares v1.9 (G7, `3f712a0`): 28.4-30.0 pictures a second by stretch (29.9
     the median), 99.1 % of the pictures two frames after the one before, 246 of 265 screenshots within 5 % of Mednafen's.**
     Read before any console work: ares_android `README-FPGA-FINDINGS.md` section 6, Gate of Thunder's
     `CONSOLE_FINDINGS.md`, Dracula X docs/175 and 177-178 - **ares's picture rate is not the console's** (Gate of Thunder:
     55 in ares, ~15 there). **The first thing to measure next: whether the cart core fits** (docs/60 section 8:
     `fpga/huc/yosys_count.sh`; `huc_sys.sv`'s colours are in a block RAM now - 244 LUTs for 4,676, the bench equal;
     `vdc_timing.sv` is written as the C runs - 32-bit counters, 3,328 flip-flops of sprite table, 64 sprites compared in
     a clock - and must be made small, as the cell store; the parts with a Quartus figure are already 8,857 of 15,408
     logic elements). The other way, the owner's to choose: Gate of Thunder's console-proven core + the Arcade Card
     engine.
  56. **docs/61 (the owner: "Add an options menu like the one in MetalSlug"):** the menu opens on START held half a
     second, a short START is RUN (A too); Metal Slug's title line, `>` cursor and foot. The game's own credits count
     was not found in RAM (no row for it).
  57. **docs/62 (the owner, 13 Nov: "switch to Gate of Thunder's console-proven core and add the Arcade Card engine to
     it"; saves: "directly to the MEDPro SDCard ... straight wiring job thru the MEDPros OS"):** the route to the
     console is now GoT's core (its checkout `/home/claude/gate-of-thunder_cd32x`, `4a438c6`, core step 20) + the card.
     Done: `fpga/gotcore/sap_ac.sv` (the card on the HuC6280's bus; `run_eqac.sh`: 3 M accesses = Mednafen's card, full
     and lean), the card's use measured over the whole game (control 00/03/11/13, left shifts only), GoT's bench built
     here unchanged (`work/gc/tg16` = the MiSTer core at `827d45f`, `work/gc/b0/cart`). **Next (docs/62's table): step 2 -
     the card in `got_cart_sram.sv` (2 MB in PSRAM chip 1, a write path; `got_cart.sv`'s `io_c` letting $1A00-$1AFF
     through), the sector port in place of the feed (the track is 10.26 MB: it stays packed in chip 0), the backup RAM
     on the battery RAM chip (`mout.bram`, offset 0: the OS writes it to `bram.srm`; the launcher needs `EDCD_SAVE=1`);
     as a patch against GoT's files applied to a copy in the work folder; then the bench with `sapm` as the host, the
     fit's `.bat`, the ares model, the program.** The game does not save yet.

  58. **docs/63 (the owner: keep the settings and the high score; "Best Score to High Score"):** the game saves nothing
     and shows no high score; its score is CD RAM $A070/$A072/$A074 ÷ 10 (poke $C070...). One record (`SPS1`, the
     sdcard kit's form) at bank 31 + 0x1000: the menu's settings and the HIGH SCORE (shown in the menu), loaded at the
     start, written at the menu's close and 10 s after a new high score; a score counts only with the pad in use (the
     attract demo scores). Stand-in ports 0xd4-0xd8 (ares `a39c246`, `fpga/ares` patch; `huchost_peek`); tests
     `work/save.sh`, `work/warp.sh`. The same ports in GoT's core: `make_core.py` (docs/63 §3b; lints clean, not simulated).
     **Next: docs/62 step 3 - GoT's bench with `sapm` as the host, then the fit, the ares model, the program on the core.**
  59. **docs/64:** the combined core in GoT's bench: `fpga/gotcore/run_bench.sh <GoT> <DraculaX_32X> <tg16> <build>`
     (`make_bench.py`: `scart.cpp` from GoT's `cart.cpp`; the card's 2 MB in the PSRAM model, its registers from
     `ac_start.bin`, sectors through the sector port, a battery RAM model), then `scart tr/<window> --run N` with
     `RUN_DISC=work/disc/sapphire.cue RUN_NOSTACK=1`; reference `work/m2check_ns` (the host with `md5ns`, `RUN_ACDUMP`);
     `cmp_frames.py`. st3/st1/ps2/p1_8100/t12: every window ends equal, card reads and writes (1.15 M in t12) and
     1,425 sectors. Found and fixed: the card's write timing (its own count). Builds `work/gc/b2`, outputs
     `work/gc/out`, the MiSTer core `work/gc/tg16`. **Next: the fit (.bat for the owner), then the ares model and the
     program on GoT's core.**
  60. **docs/65, the fit kits** (`fpga/gotcore/make_fit_kit.sh <GoT> <DX> <top.v> <kit>`; the owner's PC runs
     `Sapphire\fpga\gotcore_fitN\build_sap_coreN.bat` - copies GoT's step-20 project `fpga_work\...\fpga_pro\map_got_cart`
     into `map_sap_<v>`, results in the kit's `out\`). Fit 1/2 did not fit; fit 3 (no battery-chip route, no save port:
     `SAP_SAVE_DIRECT=1` keeps them; the save goes by the stack's SD-save commands) **fits, 15,314 LEs (99 %)**, every seed
     -0.75 to -3.1 ns, all worst paths inside the MiSTer CPU core (T through the ALU into T[7]). Fit 4: `sap_cpu.sdc` (two
     clocks core to core: `prove_core_hold.sh` proves with yosys every core register holds unless tick & CPU_CE & CPU_RDY;
     CPU_CE 6+ ticks apart; the bench's `scart` prints the fewest clocks between steps) + the card's index registered;
     `sap_check.tcl` writes `out\check_g_*`. **Fit 4 met timing, seed 11: 15,329 LEs (99 %), +0.961 ns** (`out\mega-pro_g.rbf`, md5 `10d6bdf7`). **The owner lets Claude start the .bat files through computer use** (File
     Explorer, click tier: Quick access -> Gate_of_Thunder -> breadcrumb sega -> Sapphire -> fpga -> gotcore_fitN; do not
     poll the PC while Quartus builds - read `out\RESULT.txt` when he says so or when asked). **Next: the ares model of this core (GoT's docs/37 `gotx` + the card),
     the program on GoT's core, the save by the SD-save commands.**
  61. **docs/66, the ares model of the cart core** (`sapx`: ares_android local `sapphire-ac-engine` `9064d50`, the patch
     `fpga/ares/sapphire-on-ares-v1.9-a2e14e8.patch`): Sapphire's machine (`tools/m2host/sapm.c` + the sound log, PC ring,
     restart, the lean card's flag) in `ares/md/cartridge/board/sapx/` by `tools/ares_sapx_sync.sh <ares tree>` (namespace
     `ares::MegaDrive::sapx`); a `mega-pro.rbf` + `mega-pro.rbf.ares` naming `sapx` beside the launcher. Traps `[sapx TRAP]`
     0/1 chip 1 after the start, 2 the CPU in the I/O page, 4 the card's banks not zero, 5 the lean card's flag, 6 a short
     sector. Test: `tools/sap_files.py` (SAPFWTAB.BIN), `tools/sapx_launcher.py <work> <out> <sapm_pc SEC_LOG>` (a 68000
     launcher feeding the sector port): **30,000 of 30,000 frames = `sapm_pc`** (`SAPX_MASKS/POKES/HASHES`, `work/sx`).
     Rebuild ares after a sync: `ninja -C /home/claude/ares_build2 ares-headless`.
  62. **docs/67, the program on the cart core** (`saeng/`: Gate of Thunder's `goteng` at `4a438c6` + the feed from the
     pack through the core's sector port, page sessions, Sapphire's menu, the PSG on the PWM without ADPCM). Build:
     `tools/saeng_disc.sh <BootCamp> <DraculaX_32X> <GoT> <work> <out>` (`MUSIC="<Session 1>"` for the music disc;
     Dracula X's tools at `DXREV=8dd9b47`; the stack's `VSSWAP=1 HWIN=1` by default - without them the status bar's V
     split is missed behind a long list; `CDFADE=1`; the `sdcard/` kit merged, `SDSAVE=1 SDSAVE_OUT=76 SDSAVE_IN=77
     EDCD_SAVE=1`). Run: `work/sxrun.sh <tag> <build dir> <frames> [ares args]` (`SAPX_MASKS=inp/playL_masks.u16
     SAPX_POKES=pokes_playL.u32` for the recording; `KEEP=1` keeps the cart RAM = the SD card's bank 31). Against
     Mednafen: `tools/m3_stageref.py playL <from> <to> <out>` with `REF_AT=` the shots' engine frames (the log's
     `comm6`), then the per-shot comparison (docs/67 section 2). The plane on the PC: `sapm_pc RUN_DUMP_VIDEO=1
     RUN_DUMP_EVERY=1 LINES_FROM=` + GoT's `tools/bg2/build.sh` (with Dracula X at `8dd9b47`), `TRUEV=1`. **The sprites
     cut at the status bar** (`SPR_YLIM`, `tools/sap_spr.patch`); **saves on the SD card** (docs/63's record at bank 31 +
     0x1000, by 58 / 76 / 77 via `ed_cmd`; at the menu's close and 10 s after play); **MUSIC VOLUME** and the game's own
     CD fades by command 104 (`snd_fader` from the sound log's $180F). In ares: the status bar right in 45 of 45 shots,
     the save read back by a second launch, MUSIC VOLUME 4 = 0.500 of the level. **The kit:** `tools/sap_kit.sh` ->
     the owner's `Sapphire\console_sd_v2\` (`Sapphire_EDCD.32X` - keep this name: it is the save's folder - fit 4's
     `mega-pro.rbf`, `disc\SAPENG.cue`). **Next:** the stage's picture rate (ares ~14 a second in play, 40-45 at the
     title: `DX_PROF`), the console's word on the kit, the ADPCM.
  63. **docs/68, the missing parts** (the owner, 14 Nov: "List everything missing and then rebuild and or add it"). The
     ADPCM (`SAP_ADPCM`: the loads followed from the sound log by the secondary, the pages made again from the pack and
     copied by command 101 into a mirror at bank 15 + 0x50000; `sapm_pc ADW_LOG=1`); the stage's picture rate
     (`RTX=-DSEC_TIMES`, `sec_t[]` in SDRAM dumps); the bands sent after the swap (`eng_bands_send`); `PADVB=1`
     (`SAP_PADVB`); STAGE SELECT from the title without the restart; **the title's hangar** (`tools/sap_bg2.patch`: the
     entries past a smaller map dropped and their slots let go) and **colours** (`pal_order`; `BG2_X32` on by default with
     `bg2_x32_budget`; the menu's COLOURS AUTO 256 / EXACT / FAST, saved in the record's byte 7). **Build with the BootCamp
     at `/home/claude/repos/CD32X-BootCamp` (`main`, has command 104)** - `/home/claude/cd32x-bootcamp` is on branch
     `tpsg` without it, and a build from it hangs at the first fade. Tests: `work/shots20.sh <tag> <build>` (the
     recording, shots every 500 frames, SDRAM at 12,000 / 16,000), `work/refcmp.sh <run dir>` (Mednafen at each shot's
     engine frame - the harness's `eng` field, ares local - and the comparison), `/tmp/e4c/vdpview.py` (the planes from a
     `--dump-vdp`, whose last 16 words are now the VDP's state). The kit: the owner's `Sapphire\console_sd_v3\`
     (launcher `d82c565e`, fit 4's rbf, v2's disc). **Next:** the console's word; the curtain before stage 4.
  64. **docs/69, each line's sprites**: core fit 5 (`fpga/gotcore/make_core.py`: `lny` + `!w_cr[6]`, Y bit 15; ID 5A02, busy
     A2; the owner's `Sapphire\fpga\gotcore_fit5\out\mega-pro_g.rbf`, timing met), `vdc_timing.c` the same bit; the
     program's sprite ranges (`eng_scroll_bands`, `tools/sap_spr.patch`). ares `SAPX_STEP=1` = fit 4. Kit `console_sd_v4`.
  65. **docs/70-71, the console**: fit 6 (`sap_ac.sv`: the ports' registers read back $00 - the game's boot check) - the owner
     played the game through on the console. Demo music (`sap_demo_lba`, base RAM $069E). His videos: frames at 1 fps in
     contact sheets (ffmpeg crop + PIL). A full ares run with a shot every 60 frames + `refcmp.sh` + `/tmp/e4c/rowprof.py`
     finds the faults; `tools/bg2` (GoT's harness: `/tmp/bgh/build.sh` = its build.sh + `sap_bg2.patch`, DX at 8dd9b47)
     shows the colours' merge at frames 30,500-30,716 (16 palettes, 232 colours: 10.8 % off). **Next: the merge's choice
     of colours; the white lines (ares frame 48,060); the console's late split.**
  66. **docs/72-112, the console rounds (kits v7-v40)** - read `tools/CHANGES.txt` (a line a kit), then docs/99 (why v27
     is the base), docs/103-104 (the frame rate), docs/106 (what holds a slow picture), docs/112 (the audit). **How it
     is done now:** build `bash tools/saeng_disc.sh /home/claude/repos/CD32X-BootCamp /home/claude/draculax_32x
     /home/claude/gate-of-thunder_cd32x /home/claude/work /home/claude/work/<tag>` (switches at the top of the script,
     each naming its doc; `tools/VERSION` is the kit's number, shown in the menu); run `work/sxrun.sh <tag> <build>
     15500 --swaps` with `SAPX_MASKS=work/inp_playL.u16 SAPX_POKES=work/pokes_playL.u32`; rates `tools/sap_gaps.py
     work/sx/<tag>/out.txt` - **the median of three layouts (`RTX=-DSAP_LAYPAD=0/208/464`), never one run**
     (docs/112). Counters: a global in SDRAM read from `--dump-sdram <frame>:<file>` at its `nm` address. Local ares
     diagnostics (never pushed): `ARES_PCHIST`, `ARES_PCTRACE`, `ARES_PRWIN`, `ARES_VRAMRATE`, `ARES_GENLOG`. The kit:
     `Sapphire_EDCD.32X` (= `<build>/edboot/SAPENG_PK.32X`) + fit 4's `mega-pro.rbf` (md5 8ac45e06) + `VERSION.txt` to
     the owner's `Sapphire\console_sd_vNN\`. **The owner's rules:** one change a kit; "untested" until he has run it;
     one exact path, the newest kit only; the subtitles and the menu as v27 has them - never widen `gm_wipe`; look at
     his videos, do not answer from notes; SDRAM is full (bss below 0x0603E800), the core is full (99 %).
## 2. Where things live

| What | Where | In git? |
|---|---|---|
| This port | `/home/claude/sapphire_cd32x` (MicroNut99/Sapphire_CD32X, `main`) | yes |
| The template | `/home/claude/draculax_32x` (MicroNut99/DraculaX_32X) | yes |
| BootCamp | `/home/claude/repos/CD32X-BootCamp` | yes |
| The SH2 toolchain | `/opt/toolchains/sega/sh-elf` (GCC 12.1, from the owner's `sh-elf-toolchain.zip`, stripped and re-packed on his PC as `sh-elf-toolchain/sh-elf-stripped.tar.zst`, 84 MB; untar, then `chmod +x` `bin/` and `libexec/`). The m68k-elf toolchain is not set up yet (DraculaX's `tools/toolchain/setup_m68k.sh`) | no |
| m68k-elf (stand-in), ldscripts, boot blocks | `/opt/toolchains/sega` (docs/05 §5) | no |
| ares | `/home/claude/ares_build/ares-headless`; source `/home/claude/ares_android` | no |
| The build tree | `/home/claude/work/bc1` (`cd32x/apply.sh`) | no |
| US CD BIOS | `/mnt/user-data/uploads/Sapphire/bios/bios_CD_U.bin` (staged from the owner's folder) | never |
| **Game data**, the work folder | `/home/claude/work`: `core/`, `disc/` (cue + symlinks), `sys/`, `states/` (`idle_NNN.st` 0-1380 s, `st1_play.st`), `rec/st1-5`, `inp/` (demo, st5: docs/04), `m0/`, `packs/` (docs/03), `m1/` (docs/05), `ar_*` (ares runs), `shots/` | never |
| The owner's originals | his PC, `S:\KoboPort\sega-toolchain-12.1\sega\Sapphire`: the cue / bin, `Track 02.iso`, `Track 17.iso`, `syscard3.pce`, `bios/`, `bootblocks/`, `ldscripts/`, `Session 1/` (the audio as WAV), `sh-elf-toolchain/` and the `m68k-elf-gcc` files (put there 7 Nov 2026 for M1 on: the BootCamp's `ROOTDIR`) | never |

If the session's workspace is new, stage the files again from the owner's folder (the device bridge:
`Track 02.iso`, `Track 17.iso`, the cue, `syscard3.pce`) and rebuild with README's steps. The owner offered his
PC's space and compute for the big traces (DraculaX: ~0.7 MB a frame).
