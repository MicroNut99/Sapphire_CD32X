/* eng.c - Sapphire CD32X docs/67: Gate of Thunder CD32X's engine program (MicroNut99/Gate-of-Thunder_CD32X goteng/,
 * 4a438c6: its docs/38-61, console-proven with its cart core step 20) for Sapphire's cart core - the same core with the
 * Arcade Card and the sector port (fpga/gotcore, docs/62-66; ares: the EverDrive PRO's 'sapx' configuration). Below,
 * GoT's notes as they were, then Sapphire's changes: the data track fed from the cart's pack (eng_feed), the start's parts.
 *
 * (GoT:) eng.c - Gate of Thunder CD32X, the engine disc (docs/38): Dracula X's eng.c (their docs/102-169, DraculaX_32X a2e10d8)
 * for GoT's cart - the Mega EverDrive PRO's 'gotx' configuration (fpga/, docs/19-37). The PC Engine CD runs on the cart;
 * the SH2 starts it and draws what it shows. Included at the end of main.c (its renderers, screen and pacing).
 *
 * GoT's contract (docs/36 §2, bank 26 since docs/38: the owner's choice, 11 Nov) is one bank - command 68's page 6 puts
 * banks 24-27 in windows 4-7, so bank 26 is window 6 (cart 0x300000, the SH2's 0x22300000 past the cache): the video
 * window at the offsets Dracula X's window 6 has, the register window, the load port and the pad at those its window 7
 * has. No sector feed: the data track is in PSRAM (banks 16-23), put there at the start.
 *
 * The start: page 4 + GOTTRKA.BIN (file 101: track 2's sectors 0-991 into banks 16-19, below the save area's 64 KB
 * that commands never write), page 5 + GOTTRKB.BIN (102: sectors 992-1881, banks 20-23), page 6 + IMAGE28.RAW (file 28:
 * the System Card at cart 0x380000 = bank 27) - page 6 stays; GOTFWTAB.BIN (file 203, resident) through the frame
 * buffer and command 101 into bank 26 + 0x41000 (the load port; its last word the key 'GTON'); the start read.
 * Then on and on, as Dracula X's: the pad, and at each new frame of the engine the picture. Not here yet: the CD
 * audio (GOT_AUDIO), the backup RAM (the cart has no port for it yet). */
#ifndef BG2_LIST
#define BG2_LIST 0x11A00                                      /* (v05, BG=0: the frame buffer's spare area, as main.c's validation build) */
#endif
#define ENG_W7 0x22300000u                                    /* (GoT: one bank - bank 26, window 6 with page 6: cart 0x300000) */
#define ENG_W6 0x22300000u
#define ENG_W7_CART 0x300000u                                 /* (its cart offset, for command 101) */
#define ENG_R(base, off) (*(volatile uint16_t *)((base) + (off)))
#ifndef GOT_RUN_MAX
#define GOT_RUN_MAX 8                                         /* (docs/57: a list's longest run in a picture with V splits) */
#endif
#define ENG_FB_TABLE 0x1D000u                                 /* (the frame buffer's spare part, for command 101) */

/* docs/52: the frame-end snapshot's CR. Gate of Thunder's stages run CR $8C (background on, sprites OFF) over the HUD and
   $CC below it by a raster interrupt (docs/07), and the snapshot has the HUD's: every sprite of a stage was dropped (no
   ship, no enemies). Sprites are drawn when either the sprites or the background are on; all off = a blank screen */
#define ENG_SPR_ON(cr) ((cr) & 0xC0)
static V32 eng_v __attribute__((aligned(16)));
static uint16_t eng_stamp[512];                               /* (the stamps the copy in eng_v has, VRAM's first 32 K words) */
static uint32_t eng_fed, eng_feed_fail, eng_frames, eng_last = 0xFFFFFFFFu;
#ifdef DX_PROF
/* docs/168: the profile, a line at the bottom each second (the owner films it): in that second - P pictures drawn,
   E engine frames gone by, then vertical blanks (60 = the whole second) spent: W waiting for a new engine frame,
   F in the feed, K in the pad's command, A in the audio, I making the picture (the cart's window read, the lists),
   D drawing and showing it; X pictures whose pad read was skipped (the 68000 still on a list) */
static uint32_t pf_t[5], pf_pics, pf_skip, pf_e0, pf_last;
#define PF(i, stmt) do { const uint32_t pf_a = gTicks; stmt; pf_t[i] += gTicks - pf_a; } while (0)
#else
#define PF(i, stmt) do { stmt; } while (0)
#endif
static uint32_t eng_want, eng_wants;                          /* (DX_NOFEED: the last sector the engine asked for, how often) */

static int eng_page(int p)                                    /* command 68: page p in window 1 (banks 4p..4p+3) */
{
    MARS_SYS_COMM2 = (uint16_t)p; COMM12_16 = 0;
    const int ok = ed_cmd(68) && COMM12_16 == 1;            /* (docs/121: RV = 1 - parked) */
    CacheControl(0x11);
    return ok;
}
/* the CD unit's next sector, fed if the spare doesn't hold it. The track's sectors come 16 at a time (32 KB, one CD
   command: a sector at a time costs the Sega CD a seek each, docs/102) into a ring of ENG_RN chunks in the cart, as the
   play build's (docs/69); the sector then goes to the feed's 2 KB through the frame buffer's spare part and command 101
   (the SH2 cannot write the cart), as the play build's bank write-back (pool_wb, docs/72). First the label: its high
   part, then its low; the 2 KB's last byte fills the spare */
static uint32_t eng_chunks;
static uint32_t eng_aud;                                      /* (docs/103: the play the Sega CD has: playing, mode, start) */
static uint32_t eng_cdfail; static uint16_t eng_cdlast;      /* (docs/169: commands that did not answer or refused; the last: 91xx / 4500 / 5400) */
static int eng_tlast;                                         /* (docs/50: the game's last CD-DA track asked, 0 none) */
static uint32_t eng_mix;                                      /* (docs/76: pictures read again - the game wrote meanwhile) */
#ifdef SAP_V10PIC
static int eng_sync;                                          /* (docs/81: v10's picture reading back - docs/75) */
#endif
static uint32_t eng_rd2;                                      /* (docs/74: VRAM blocks whose two readings differed) */
static uint32_t eng_fixn;                                     /* (docs/50: VRAM blocks the verify found wrong in the copy) */
static int eng_playing;                                       /* (docs/169: the Sega CD is playing, as far as this program has told it) */
static uint32_t eng_plays, eng_audio_seen;                    /* (the plays sent; the engine's audio words seen changing) */
#ifdef DX_PADDIAG
static uint16_t pd_raw, pd_sent, pd_reads, pd_skip, pd_tick;           /* (docs/130: the pad's way to the engine, on screen) */
#endif
static uint16_t got_padw, got_padw_or, got_tick; static uint32_t got_padskip;
static uint32_t sv_act = 0x80000000u, sv_run = 0x80000000u; static int sv_dirty;   /* (Sapphire docs/63, 67: the pad in use, RUN, the save to make) */         /* (docs/41: the stack's pad word last read; reads skipped) */
#ifdef GOT_MENU
/* ---- docs/56: the options menu's pad (menu.c has its picture and what each item is) ----
   The engine's buttons: I 1, II 2, SELECT 4, RUN 8, UP 16, RIGHT 32, DOWN 64, LEFT 128. */
/* (Sapphire docs/67) in a stage: the frame-end CR the game keeps in one (0x8C over the status bar, 0xCC above it; the
   intro and the title have 0xCC / 0xC8 too) and its ships left (CD RAM $A00C: 0 until a game's stage block is in - the
   attract demo's as well) - the lives read every 30th engine frame through the core's CD RAM peek (sap_tick) */
static uint8_t sap_lives, sap_in;
#define GM_IN_STAGE() (sap_in)
static uint16_t gm_was; static uint32_t gm_run_until, gm_st_t0; static uint8_t gm_st, gm_frozen;
static uint32_t gm_h_last, gm_h_f;
static uint16_t eng_lines[224 * 2];                           /* (below: each line's scroll) */
static uint8_t gm_mac, gm_rs_req, gm_bset; static uint16_t gm_mf;
/* the core's poke port (GoT docs/58, its step 20): two reads; the byte at the address reads back at + 0x40002's high byte.
   Sapphire's core (fpga/gotcore, docs/63): h first - a read of + 0x43000 + (h << 1): bit 3 CD RAM, bits 2-0 its 8 KB
   bank - then the poke and the peek go to CD RAM, through the CPU's write path (+ 0x40010 bit 6 while one is under way)
   and its read (+ 0x42000 + (a << 1) for the address's bits 1-0; the byte at + 0x40010's high byte, bit 7 when there) */
static void gm_pk(uint32_t a, uint32_t write, uint32_t v)     /* (the address's bits 12-2, then its bits 1-0 with the byte) */
{
    (void)ENG_R(ENG_W7, 0x4D000u + ((a >> 2 & 0x7FFu) << 1));
    (void)ENG_R(ENG_W7, 0x4F000u + (write ? 0x800u : 0u) + ((a & 3u) << 9) + ((v & 0xFFu) << 1));
}
#if defined(GOT_SND)
static void pk_lock(void) { PK_M = 1; while (PK_S) { } }     /* (docs/119: the secondary's INVULNERABLE pokes kept apart) */
static void pk_unlock(void) { PK_M = 0; }
#else
static void pk_lock(void) { }
static void pk_unlock(void) { }
#endif
static uint32_t gm_peek(uint32_t a) { pk_lock(); gm_pk(a, 0, 0); for (volatile int n = 0; n < 50; n++) { } const uint32_t r = ENG_R(ENG_W7, 0x40002) >> 8 & 0xFF; pk_unlock(); return r; }
static void gm_poke(uint32_t a, uint32_t v) { pk_lock(); gm_pk(a, 1, v); pk_unlock(); }
static void sp_h(uint32_t h) { (void)ENG_R(ENG_W7, 0x43000u + ((h & 15u) << 1)); }
static void sp_cdpoke(uint32_t a, uint32_t v)                 /* CD RAM's byte a (0-0xFFFF) */
{
    pk_lock();
    sp_h(8u | (a >> 13 & 7u));
    gm_pk(a & 0x1FFFu, 1, v);
    for (int n = 0; n < 4000 && (ENG_R(ENG_W7, 0x40010) & 0x40); n++) { }
    sp_h(0);
    pk_unlock();
}
static uint32_t sp_cdpeek(uint32_t a)
{
    pk_lock();
    sp_h(8u | (a >> 13 & 7u));
    (void)ENG_R(ENG_W7, 0x4D000u + ((a >> 2 & 0x7FFu) << 1));
    (void)ENG_R(ENG_W7, 0x42000u + ((a & 3u) << 1));
    for (volatile int n = 0; n < 50; n++) { }
    uint16_t w = 0;
    for (int n = 0; n < 4000; n++) { w = ENG_R(ENG_W7, 0x40010); if (w & 0x80) break; }
    sp_h(0);
    pk_unlock();
    return w >> 8 & 0xFF;
}
#define SP_CREDITS_AT 0x06BDu                                 /* (base RAM: the credits left - 4 at the title, 3 once a game
                                                                 starts; the game's CONFIGURATION sets 1-9. docs/86: found by the
                                                                 PC machine's RAM, 4 -> 3 at a game's start; poked 9, the player
                                                                 select read CREDITS 8 in ares) */
#define SP_SAFE_AT 0xA004u                                    /* (CD RAM: the ship can be hit - $FF, 0 while it explodes; docs/118) */
#define SP_LIVES_AT 0xA00Cu                                   /* (CD RAM: the ships left - the old route's poke, docs/58) */
#define SP_STAGE_AT 0x069Cu                                   /* (base RAM: the stage, less one - docs/58) */
#define SP_SCORE_AT 0xA070u                                   /* (CD RAM: the score / 10, its bytes at $A070, $A072, $A074 - docs/63) */
/* ---- docs/67: the CD music's level (MUSIC VOLUME, the stack's command 104, CDFADE=1) ----
   COMM2 = the level to go to (0-0x400), COMM8 = the slope (0: at once - the BIOS's FDRSET; else that much a drive interrupt,
   75 a second: the BIOS's FDRCHG). The menu's 0-8 is 0-0x400. Sent at once when the menu changes it, after each track's
   command 45 (a new track starts at full volume, BootCamp ledger section 38), and as the game's fader asks (eng_fade). */
#ifdef SAP_CDFADE
static uint8_t mus_off;                                       /* (104 not answered once: a stack without it - not sent again) */
static uint32_t mus_sent = 0xFFFFFFFFu, mus_n;
#ifdef SAP_MDP
extern int eng_mdp; static void eng_mdp_send(uint16_t c);
static uint8_t mus_mdp_paused;                                /* (docs/114: a fade-out made MD+'s pause with its fade) */
#endif
static void mus_level(uint32_t level, uint32_t slope)
{
#ifdef SAP_MDP
    /* docs/114 (the owner, from krikzz's msu-md Readme): MD+'s 0x15vv sets the music's volume (0-255), 0x13ff pauses with a
       fade of ff 75ths of a second, 0x1400 resumes. A level at once: 0x15 with level * 255 / 0x400. A fade to 0: the pause
       with the fade in the time the slope gives (the drive's 75 a second: level / slope; at most 255 = 3.4 s - the game's
       6 s fades end sooner); a level after such a fade, with no track started since: resume, then the volume */
    if (eng_mdp == 1) {
        if (slope == 0 && level == mus_sent) return;
        if (slope && level == 0) {
            const uint32_t from = mus_sent <= 0x400u ? mus_sent : 0x400u, t = (from + slope - 1) / slope;
            eng_mdp_send((uint16_t)(0x1300 | (t > 255 ? 255 : t))); mus_mdp_paused = 1;
        } else {
            if (mus_mdp_paused) { eng_mdp_send(0x1400); mus_mdp_paused = 0; }
            const uint32_t v = level >= 0x400u ? 255u : level * 255u / 0x400u;
            eng_mdp_send((uint16_t)(0x1500 | v));
        }
        mus_sent = slope ? 0xFFFFFFFEu : level; mus_n++;
        return;
    }
#endif
    if (mus_off || (slope == 0 && level == mus_sent)) return;
    cdr_busy = 1;                                             /* (before the wait: the blank's commit must not come between, Dracula X docs/194) */
    for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { LT_POLL(); }
    MARS_SYS_COMM2 = (uint16_t)level; MARS_SYS_COMM8 = (short)slope;
    if (!cd_cmd(104)) { cd_answer_reset(); mus_off = 1; }
    cdr_busy = 0;
    mus_sent = slope ? 0xFFFFFFFEu : level; mus_n++;
}
#define MUS_FULL() ((uint32_t)gm_mus * 0x80u)
static uint8_t eng_fade_sent; static uint16_t eng_fades;
#ifdef GOT_SND
/* the game's own fades of its CD music: its fader $180F, which the core's sound log carries (code 0x1F; snd.c keeps the
   last value) - 0x0C / 0x08 the CD audio fading out (bit 2: in 2.5 s, else 6 s), 0x00 full again; 0x0E (bit 1) is the
   ADPCM's, not the music's. The recording: a fade at most stages' ends and before the briefings (sapm_pc SND_LOG=1F:
   20 in 21 minutes). As Dracula X's eng_fade (its docs/193): 104 to 0 with a slope that takes the menu's level there in
   that time (the drive's 75 interrupts a second), or back to the menu's level at once */
static void eng_fade(void)
{
    const uint32_t fc = SND_FADER;
    const int want = (fc & 0x0A) == 0x08;
    if (want == eng_fade_sent) return;
    eng_fade_sent = (uint8_t)want;
    if (want) { const uint32_t lv = MUS_FULL(), sl = (fc & 4) ? (lv + 186u) / 187u : (lv + 449u) / 450u; mus_level(0, sl ? sl : 1); eng_fades++; }
    else mus_level(MUS_FULL(), 0);
}
#endif
#endif
#ifdef SAP_SDSAVE
/* ---- docs/67: the settings and the high score on the EverDrive's SD card ----
   docs/63's record, where docs/63 had it (the EverDrive's bank 31 + 0x1000 = the sdcard/ kit's piece 1; the EverDrive's OS
   keeps the bank on the SD card as MEGA/gamedata/<the launcher's file name>/bram.srm): 'SPS1', the length (12), the
   data's FNV-1a sum and its complement, then version 1, lives, lives set by the menu, infinite lives, autofire, music
   volume, effects volume, a spare byte, the high score / 10 (32 bits; all big-endian). The BootCamp sdcard/ kit's two
   commands, merged into the build's copy of the stack as Dracula X's v37 has them (SDSAVE=1 SDSAVE_OUT=76 SDSAVE_IN=77,
   EDCD_SAVE=1): 58 puts a word into the Sub-CPU's 4 KB buffer, 76 copies the buffer into the piece and reads it back,
   77 copies the piece into the buffer (COMM2 = 0x8000: only asks whether the bank is there), 57 reads a word; 76 / 77
   answer COMM12 = 0x201. They copy with RV = 1: sent by ed_cmd (the secondary parked, the master in SDRAM with its
   interrupts masked), as 68 and 101. Saved when the menu closes (the game is paused then) and when play ends (no longer
   in a stage: a briefing, the game's end) - never in play. */
#define SV_PIECE 1
#define SV_OUT 76
#define SV_IN 77
#define SV_MAGIC 0x53505331u                                  /* 'SPS1' */
enum { SV_VER = 1, SV_LEN = 12, SV_WORDS = (16 + SV_LEN) / 2 };
static uint32_t sv_saved_h;                                   /* (the data as last saved or read: saved again only when it differs) */
static uint32_t sv_fnv(const uint8_t *p, unsigned n) { uint32_t h = 0x811C9DC5u; while (n--) { h ^= *p++; h *= 0x01000193u; } return h; }
static void sv_put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static uint32_t sv_get32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void sv_data(uint8_t *d)
{
    d[0] = SV_VER; d[1] = gm_lives; d[2] = gm_lives_on; d[3] = gm_inf; d[4] = (uint8_t)(gm_autofire | gm_infcr << 1 | (gm_steady ^ 1) << 2 | gm_inv << 3 | gm_diag << 4);   /* (docs/91: bit 2 = STEADY BLINK off: older saves keep it on) */   /* (docs/86: INFINITE CREDIT in bit 1) */
#ifdef SAP_CDFADE
    d[5] = gm_mus;
#else
    d[5] = 8;
#endif
#ifdef BG2_X32
    d[6] = gm_fx; d[7] = gm_col; sv_put32(d + 8, gm_best);  /* (docs/68: COLOURS in the byte that was 0 - an older record is AUTO) */
#else
    d[6] = gm_fx; d[7] = 0; sv_put32(d + 8, gm_best);
#endif
}
static int sv_cmd(uint16_t cmd, uint16_t piece)               /* 76 / 77 with RV = 1: 1 done */
{
    cdr_busy = 1;
    for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { LT_POLL(); }
    COMM12_16 = 0; MARS_SYS_COMM2 = piece;
    const int ok = ed_cmd(cmd) && COMM12_16 == 0x201;
    cdr_busy = 0;
    return ok;
}
static void sv_load(void)                                     /* at the start: the bank asked for, the record read */
{
    COMM12_16 = 0; MARS_SYS_COMM2 = 0x8000;
    if (!cd_cmd(SV_IN)) { cd_answer_reset(); return; }        /* (a stack without the commands: never answered) */
    gm_sv_bank = COMM12_16 == 0x201;
    if (!gm_sv_bank) return;                                  /* (the disc's own program: no bank - not saved) */
    gm_sv_state = 4;
    if (!sv_cmd(SV_IN, SV_PIECE)) return;
    uint8_t r[16 + SV_LEN]; const uint8_t *d = r + 16;
    for (int i = 0; i < SV_WORDS; i++) {
        MARS_SYS_COMM2 = (uint16_t)i;
        if (!cd_cmd(57)) { cd_answer_reset(); return; }
        const uint16_t w = (uint16_t)MARS_SYS_COMM8; r[2 * i] = (uint8_t)(w >> 8); r[2 * i + 1] = (uint8_t)w;
    }
    if (sv_get32(r) != SV_MAGIC) { gm_sv_state = 2; return; } /* (none: the first start, a new bram.srm) */
    const uint32_t h = sv_get32(r + 8);
    if (sv_get32(r + 4) != SV_LEN || sv_get32(r + 12) != ~h || sv_fnv(d, SV_LEN) != h || d[0] != SV_VER) { gm_sv_state = 3; return; }
    if (d[1] >= 1 && d[1] <= 9) gm_lives = d[1];
    gm_lives_on = d[2] != 0; gm_inf = d[3] != 0; gm_autofire = d[4] & 1; gm_infcr = d[4] >> 1 & 1; gm_steady = !(d[4] >> 2 & 1); gm_inv = d[4] >> 3 & 1; gm_diag = d[4] >> 4 & 1;
#ifdef SAP_CDFADE
    if (d[5] <= 8) gm_mus = d[5];
#endif
    if (d[6] <= 8) gm_fx = d[6];
#ifdef BG2_X32
    if (d[7] <= 2) gm_col = d[7];
#endif
#ifdef GOT_SND
    SND_VOL = gm_fx;
#endif
    gm_best = sv_get32(d + 8); if (gm_best >= 10000000u) gm_best = 0;
    sv_saved_h = h; gm_sv_state = 1;
}
static void sv_write(void)                                    /* the record into the buffer, then the piece: when it changed */
{
    if (!gm_sv_bank) return;
    uint8_t r[16 + SV_LEN]; uint8_t *d = r + 16;
    sv_data(d);
    const uint32_t h = sv_fnv(d, SV_LEN);
    if (h == sv_saved_h && gm_sv_state != 3) { sv_dirty = 0; return; }
    sv_put32(r, SV_MAGIC); sv_put32(r + 4, SV_LEN); sv_put32(r + 8, h); sv_put32(r + 12, ~h);
    cdr_busy = 1;                                             /* (Dracula X docs/194: the blank's commit 79 must not come between a word's
                                                                 COMM2 / COMM8 and its 58 - held off before the wait) */
    for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { LT_POLL(); }
    for (int i = 0; i < SV_WORDS; i++) {
        MARS_SYS_COMM2 = (uint16_t)i; MARS_SYS_COMM8 = (short)(r[2 * i] << 8 | r[2 * i + 1]);
        if (!cd_cmd(58)) { cd_answer_reset(); cdr_busy = 0; gm_sv_bad++; gm_sv_fail = 1; sv_dirty = 0; return; }
    }
    cdr_busy = 0;
    if (!sv_cmd(SV_OUT, SV_PIECE)) { gm_sv_bad++; gm_sv_fail = 1; sv_dirty = 0; return; }   /* (refused: tried again at the next close or end) */
    sv_saved_h = h; gm_sv_ok++; gm_sv_fail = 0; gm_sv_state = 1; sv_dirty = 0;
}
#else
static void sv_write(void) { sv_dirty = 0; }
#endif
/* the stage select, docs/58's way on the cart: 20 the engine's restart asked of the main loop (eng_restart: 'GTRS', the
   start read again; it goes on to 21); 21 the CD-DA's play over (the System Card's reset of the drive) or 5 s; 30 RUN a
   tenth of a second each second - the System Card's screen, the title - until the feed is asked for the game's start
   (W_GAME: the briefing's program); 31 the new game's block (116 at W_BRIEF: 52 sectors of the game's program, 64 the
   first stage's own) - the feed sets $069C to the stage at its first sector and serves the stage's own 64 in place of
   stage 1's (eng_feed); the stage's block (596 at W_STAGE + 724 a stage) read: 32; 32 the game's own first write of its
   lives, then the menu's count if it ever set one. Each step given up after 60 s (the engine's frames) */
#define W_GAME 11004u
#define W_BRIEF 4196u
#define W_BRIEF_OWN (W_BRIEF + 52u)
#define W_BRIEF_N 4920u
#define W_STAGE 3600u
static void gm_mgo(int st, uint32_t f) { gm_mac = (uint8_t)st; gm_mf = (uint16_t)f; }
static uint32_t gm_macro(uint32_t f)                          /* the engine's buttons this picture */
{
    const uint16_t d = (uint16_t)(f - gm_mf);
    switch (gm_mac) {
    case 20: return 0;
    case 21: if (!(eng_aud >> 31) || d > 300) gm_mgo(30, f); return 0;
    case 30: if (d > 3600) break; return d % 60 < 6 ? 8u : 0u;
    case 31: if (d > 3600) break; return 0;
    case 32:
        if (d > 3600) break;
        if ((f & 15) == 0 && sp_cdpeek(SP_LIVES_AT)) { if (gm_lives_on) sp_cdpoke(SP_LIVES_AT, gm_lives); break; }
        return 0;
    default: break;
    }
    gm_mac = 0; gm_banner = 0; gm_wipe_n = 2; return 0;
}
/* docs/60: the STATUS page's measures - once a picture; 4 s at a time (240 blanks), the last whole 4 s kept. Nothing
   counted while the menu is open or the stage select works */
extern uint32_t bg2_over;                                     /* (rt_bg2.c, docs/59: list words left out) */
#ifdef BG2_X32
extern uint32_t bgx_cells;                                    /* (below, spr_under: the cells of the last picture) */
static uint32_t bgx_early;                                    /* (below, bgx_assign) */
#endif
static void gm_stats(uint32_t f)
{
    static uint32_t t0, tl, f0; static uint16_t n, worst, most;
    const uint32_t now = gTicks;
    if (gm_open || gm_mac) { t0 = 0; return; }
    if (!t0) { t0 = tl = now; f0 = f; n = 0; worst = 0; most = 0; return; }
    n++; if (now - tl > worst) worst = (uint16_t)(now - tl); tl = now;
#ifdef BG2_X32
    if (bgx_cells > most) most = (uint16_t)bgx_cells;
    gm_stv.xcells = (uint16_t)bgx_cells; { int k = 0; for (int p = 0; p < 16; p++) k += bgx_set >> p & 1; gm_stv.xpal = (uint16_t)k; }
#endif
    if (now - t0 >= (gm_diag ? 60u : 240u)) {              /* (docs/120: each second while DIAGNOSTICS shows them) */
        gm_stv.pps10 = (uint16_t)((uint32_t)n * 600u / (now - t0)); gm_stv.worst = worst;
        gm_stv.fps = (uint16_t)(((f - f0) & 0xFFFFu) * 60u / (now - t0)); gm_stv.xmost = most;
#ifdef BG2_X32
        gm_stv.moves = *(volatile uint32_t *)((uintptr_t)&bg2_x32_moves | 0x20000000); gm_stv.early = bgx_early;
#endif
#ifdef BG2_MORE
        gm_stv.more = *(volatile uint32_t *)((uintptr_t)&got_more_n | 0x20000000);
#endif
        { const uint32_t r = eng_fixn + eng_rd2; gm_stv.fix = eng_mix * 10000u + (r > 9999u ? 9999u : r); }   /* (docs/75) */ gm_stv.over = *(volatile uint32_t *)((uintptr_t)&bg2_over | 0x20000000);
#ifdef SAP_TIMES
        {   static uint32_t w0; const uint32_t w = wdt_now(), all = w - w0; w0 = w;
            if (all) { gm_stv.tread = (uint8_t)(tm_read * 100u / all); gm_stv.tdraw = (uint8_t)(tm_draw * 100u / all);
                gm_stv.tcells = (uint8_t)(tm_cells * 100u / all); gm_stv.twlist = (uint8_t)(tm_wlist * 100u / all);
                gm_stv.twswap = (uint8_t)(tm_wswap * 100u / all); }
            {   static uint32_t c0, s0, b0; const uint32_t c = sec_t[2], sp = sec_t[15], bz = SEC_BUSY;
                if (all) { gm_stv.tclr = (uint8_t)((c - c0) * 100u / all); gm_stv.tspr = (uint8_t)((sp - s0) * 100u / all);
                    gm_stv.tprew = (uint8_t)(tm_prew * 100u / all); }
                { const uint32_t d = now - t0; gm_stv.tsec = (uint8_t)(d ? (bz - b0) * 100u / d : 0); }
                c0 = c; s0 = sp; b0 = bz; }
            tm_read = tm_draw = tm_cells = tm_wlist = tm_wswap = tm_prew = 0; }
#endif
        gm_diag_new = 1;                                      /* (docs/123: DIAGNOSTICS draws them) */
        t0 = now; f0 = f; n = 0; worst = 0; most = 0;
    }
}
/* the 32X pad's word p, the engine's buttons b as eng_pad made them: Start is RUN when let go (a tap), the menu when
   held half a second once the game runs; the menu's own keys; the stage select's; autofire. Returns the buttons */
static uint32_t gm_pad(uint16_t p, uint32_t b, uint32_t f)
{
    const uint32_t now = gTicks;
    {   /* (a paused game: two frames of the engine with the same sprite table and scroll) */
        uint32_t h = 2166136261u; const uint16_t *s = eng_v.sat;
        for (int i = 0; i < 256; i++) h = (h ^ s[i]) * 16777619u;
        for (int l = 4; l < 224; l += 8) h = (h ^ eng_lines[2 * l]) * 16777619u;
        if (f != gm_h_f) { gm_frozen = h == gm_h_last; gm_h_last = h; gm_h_f = f; }
    }
    b &= ~8u;                                                 /* (Start: below) */
    if (gm_mac) {                                             /* (the stage select at work: its keys alone; Start cancels) */
        if ((p & SEGA_CTRL_START) && !(gm_was & SEGA_CTRL_START)) { gm_mac = 0; gm_banner = 0; gm_wipe_n = 2; }
        gm_was = p; gm_st = 2;
        return gm_mac ? gm_macro(f) : 0;
    }
    if (gm_open) {
        const uint16_t k = (uint16_t)(p & ~gm_was); gm_was = p;
        const int ok = (k & (SEGA_CTRL_A | SEGA_CTRL_C | SEGA_CTRL_START)) != 0;
        int shut = 0;
        if (k) gm_msg = 0;
        if (gm_page) { if (k & (SEGA_CTRL_B | SEGA_CTRL_A | SEGA_CTRL_C | SEGA_CTRL_START)) gm_page = 0; }
        else {
            if (k & SEGA_CTRL_UP) gm_sel = (uint8_t)((gm_sel + GM_N - 1) % GM_N);
            if (k & SEGA_CTRL_DOWN) gm_sel = (uint8_t)((gm_sel + 1) % GM_N);
            const int dir = (k & SEGA_CTRL_RIGHT) ? 1 : (k & SEGA_CTRL_LEFT) ? -1 : 0;
            if (gm_sel == GM_STAGE && dir) gm_stage = (uint8_t)((gm_stage + 4 + dir) % 5 + 1);
            if (gm_sel == GM_LIVES && dir) { gm_lives = (uint8_t)((gm_lives + 8 + dir) % 9 + 1); gm_lives_on = 1; }
            if (gm_sel == GM_INF && (dir || ok)) { gm_inf ^= 1; if (gm_inf) gm_lives_on = 1; }
            if (gm_sel == GM_INFCR && (dir || ok)) gm_infcr ^= 1;   /* (docs/86) */
            if (gm_sel == GM_INV && (dir || ok)) gm_inv ^= 1;   /* (docs/118) */
            if (gm_sel == GM_DIAG && (dir || ok)) gm_diag ^= 1;   /* (docs/120) */
            if (gm_sel == GM_AUTO && (dir || ok)) gm_autofire ^= 1;
#ifdef GOT_SND
            if (gm_sel == GM_FX && dir) { const int v = gm_fx + dir; gm_fx = (uint8_t)(v < 0 ? 0 : v > 8 ? 8 : v); SND_VOL = gm_fx; }
#endif
#ifdef SAP_CDFADE
            if (gm_sel == GM_MUS && dir) { const int v = gm_mus + dir; gm_mus = (uint8_t)(v < 0 ? 0 : v > 8 ? 8 : v); mus_level(MUS_FULL(), 0); }   /* (heard at once) */
#endif
#ifdef BG2_X32
#ifdef SAP_SUBS
            if (gm_sel == GM_SUB && (dir || ok)) gm_sub_on ^= 1;
#endif
            if (gm_sel == GM_FLASH && (dir || ok)) gm_flash ^= 1;   /* (docs/78) */
            if (gm_sel == GM_STEADY && (dir || ok)) gm_steady ^= 1;   /* (docs/91) */
            if (gm_sel == GM_COL && (dir || ok)) gm_col = (uint8_t)((gm_col + 3 + (dir ? dir : 1)) % 3);   /* (docs/68: AUTO, EXACT, FAST) */
#endif
            if (k & SEGA_CTRL_B) shut = 1;
            else if (ok && gm_sel == GM_RESUME) shut = 1;
            else if (ok && gm_sel == GM_CREDITS) gm_page = 1;
            else if (ok && gm_sel == GM_STATUS) gm_page = 2;
            else if (ok && gm_sel == GM_STAGE) { if (gm_core < 0x20) gm_msg = "NEEDS THE NEW CORE"; else shut = 3; }
            else if (ok && gm_sel == GM_LIVES) {
                gm_lives_on = 1;
                if (gm_in_stage) { sp_cdpoke(SP_LIVES_AT, gm_lives); gm_msg = sp_cdpeek(SP_LIVES_AT) == gm_lives ? "SET" : "NOT TAKEN"; }
                else gm_msg = "A NEW GAME STARTS WITH THEM";
            }
        }
        if (shut) {
            gm_open = 0; gm_wipe_n = 2; gm_st = 2;            /* (Start, if it shut the menu, is not a tap) */
            sv_write();                                       /* (docs/67: the settings as the menu leaves them, saved now - the game
                                                                 still paused; nothing sent when they did not change) */
            if (shut == 3) {                                  /* (docs/67: from the intro or the title no restart - RUN until the game
                                                                 starts, then the stage's own block: 10-15 s sooner; from a stage, the
                                                                 restart first, as docs/58) */
                if (gm_in_stage) { gm_mgo(20, f); gm_rs_req = 1; } else gm_mgo(30, f);
                gm_banner = 1; gm_bset = 0;
            }
            else if (GM_IN_STAGE() && gm_frozen) gm_run_until = now + 12;   /* (the game let go again) */
        }
        return (int32_t)(gm_run_until - now) > 0 ? 8u : 0u;
    }
    gm_was = p;
    if (p & SEGA_CTRL_START) {
        if (!gm_st) { gm_st = 1; gm_st_t0 = now; }
        else if (gm_st == 1 && eng_tlast && now - gm_st_t0 >= 30) {   /* (held: the menu - in a stage the game paused) */
            gm_st = 2; gm_open = 1; gm_page = 0; gm_sel = 0; gm_msg = 0; gm_pal = 1;
            gm_in_stage = GM_IN_STAGE();
            if (gm_in_stage) { const uint32_t l = sp_cdpeek(SP_LIVES_AT); if (l >= 1 && l <= 9) gm_lives = (uint8_t)l; }
            if (GM_IN_STAGE() && !gm_frozen) gm_run_until = now + 12;
        }
    } else { if (gm_st == 1) gm_run_until = now + 12; gm_st = 0; }   /* (let go before: RUN) */
    if ((int32_t)(gm_run_until - now) > 0) b |= 8;
    if (p & 0x0FFF) sv_act = f;                                /* (docs/63: the pad in use - a score counts) */
    if (b & 8) sv_run = f;
    if (gm_autofire && GM_IN_STAGE() && (b & 1) && (f & 2)) b &= ~1u;   /* (I let go every other pair of frames: the old route's) */
    return b;
}
/* (Sapphire docs/67) once an engine frame: in a stage or not; a new game's own first write of its lives (0 -> n) followed by
   the menu's count; the infinite lives; the high score (docs/63: with the pad in use in the last 10 s and no RUN in the
   last 2 s - the attract demo plays with scores) */
static uint8_t sap_lives_was;
static uint32_t sap_demo_lba;
/* docs/77 (the owner: "play the CDDA for the upcoming mission" in the briefing, which the game leaves silent): the
   briefing's own sectors are the 128 after a stage's 596 (W_BRIEF, W_BRIEF_N + 724 a stage); the feed asked for one
   sets sap_brief_lba to that stage's track, eng_audio plays it while the game plays nothing, and the game's own start
   of the same track (same mode, same sector) then changes nothing - the music goes on into the stage. Any play of the
   game's own clears it */
static uint32_t sap_brief_lba;
static const uint32_t sap_st_lba[5] = { 11339, 29473, 47670, 65804, 83973 };   /* (the stages' tracks' starts, AUDIO_LOG) */
static uint8_t sap_stage_seen = 0xFF;                         /* (the stage whose block the game read last, less one) */
static int eng_hud(void);
static void sap_tick(uint32_t f)
{
    const unsigned cr = eng_v.t.CR & 0xFF;
    {   /* docs/118-119, INVULNERABLE: the hits undone by the secondary (snd.c snd_inv) while a stage is on; a ship lost all
           the same (a hit and its look closer together than the pokes) is given back. (docs/118's way - $A004 held at 0 -
           kept the power-ups from being picked: SAP_INV_A004=1 builds it) */
        static uint8_t inv_keep;
        /* (docs/121: and the score bar's split on - v46/v47 took the System Card, the intro and the briefings for a stage
           too: CD RAM keeps the last game's ships through a reset, and CR $8C is common. The pokes there held the game:
           the console's DIAGNOSTICS showed the game's frames at 42-46 a second from the System Card on, 13 in a briefing) */
        const int st = (cr == 0x8C || cr == 0xCC) && sap_lives >= 1 && sap_lives <= 9 && eng_hud();
#ifdef SAP_INV_A004
        static uint32_t inv_f; static uint8_t inv_was;
        if (gm_inv && st && f - inv_f >= 10) { sp_cdpoke(SP_SAFE_AT, 0); inv_f = f; }
        if (!gm_inv && inv_was && st) sp_cdpoke(SP_SAFE_AT, 0xFF);
        inv_was = gm_inv;
#elif defined(GOT_SND)
        INV_SEC = gm_inv && st;
#endif
        if (!gm_inv || !st) inv_keep = 0;
        else if (sap_lives > inv_keep) inv_keep = sap_lives;
        else if (sap_lives < inv_keep && (f & 15) == 0) { sp_cdpoke(SP_LIVES_AT, inv_keep); sap_lives = inv_keep; }
    }
    if (f % 30 == 0) {
        sap_lives = (uint8_t)sp_cdpeek(SP_LIVES_AT);
        if (!sap_lives_was && sap_lives && gm_lives_on && !gm_mac && sap_lives != gm_lives) { sp_cdpoke(SP_LIVES_AT, gm_lives); sap_lives = gm_lives; }
        sap_lives_was = sap_lives;
        if (gm_inf && sap_lives && sap_lives != gm_lives) { sp_cdpoke(SP_LIVES_AT, gm_lives); sap_lives = gm_lives; }
        /* docs/86 (the owner: 99 credits; the game's own CONFIGURATION gives 9 at most): INFINITE CREDIT - the credits
           set to 9 as a stage begins and as the last ship goes, never read (docs/72: base RAM read through the poke port
           in play slowed the game on the console; a write now and then, as LIVES and the stage select do) */
        {   static uint8_t lw = 0xFF, in_was;
            const int in_now = (cr == 0x8C || cr == 0xCC) && sap_lives >= 1 && sap_lives <= 9;
            if (gm_infcr && ((in_now && !in_was) || (sap_lives != lw && (sap_lives == 0 || sap_lives == 0xFF)))) gm_poke(SP_CREDITS_AT, 9);
            in_was = (uint8_t)in_now; lw = sap_lives; }
        /* docs/71 (the owner: "add CDDA to the attract mode demos"): the game plays its demos without music (Mednafen:
           no CD-DA from the title's jingle to the next title). Base RAM $069E is 1 in a demo and 0 in a game; in a demo's
           stage (the status bar's CR) the stage's own track is played - eng_audio takes sap_demo_lba when the game
           plays nothing */
        {   const uint32_t *st_lba = sap_st_lba;
            uint32_t l = 0;
            /* docs/72: v6 read base RAM $069E / $069C through the poke port here, every 30 frames of a stage - on the
               console the game was "terrible on almost every level" (the owner; ares showed nothing). Now nothing new is
               asked of the core: the demo is the second player's ships (CD RAM $A00D, by the read the lives have used
               on the console since v2) with no game music; the stage is the last stage block the game read (eng_feed);
               and a change counts only when two readings 30 frames apart agree */
            static uint32_t was = 0xFFFFFFFFu;
            if ((cr == 0x8C || cr == 0xCC) && sap_lives && sp_cdpeek(0xA00Du) >= 1 && sap_stage_seen < 5) l = st_lba[sap_stage_seen];
            if (l == was) sap_demo_lba = l;
            was = l; }
    }
    sap_in = (cr == 0x8C || cr == 0xCC) && sap_lives >= 1 && sap_lives <= 9;
#ifdef SAP_SUBS
    {   /* docs/77: a briefing's text is up - its sectors read (sap_brief_lba), the briefing's picture (CR $C8, the map 64
           wide, no V scroll); the order on the map's left screen (BXR 0), the pilot's answer on its right (BXR $100) */
        const char *a = 0, *b = 0;
        if (gm_sub_on && sap_brief_lba && cr == 0xC8 && ENG_R(ENG_W6, 0x20E04) == 0x10 && ENG_R(ENG_W6, 0x20E02) == 0) {
            int st = 0; while (st < 4 && sap_st_lba[st] != sap_brief_lba) st++;
            const uint16_t bx = ENG_R(ENG_W6, 0x20E00);
            if (bx == 0) { a = sap_subs_en[st][0]; b = sap_subs_en[st][1]; }
            else if (bx == 0x100) a = sap_subs_en[st][2];
        }
        int y = 84;
#ifdef SAP_DLG
        /* docs/79 (the owner: "cutscenes with missing subtitles"): after stages 1-4, one of 112 lines (the data track's
           sectors 3,663-3,665; the game reads it from the Arcade Card, its port 0 at $010E00: a table of 113 offsets,
           then the text). One player: line pilot x 4 + the stage less one - the pilot base RAM $06A7 (0-3: measured,
           one to three presses of right on the select screen). The scene: CR $CC, the map 64 x 32 (MWR $10), BXR and
           BYR 0 - read once as it begins (the poke port), the stage the one last played. Two players (CD RAM $A00D):
           two lines, the second pilot not known - nothing shown */
        {   static uint8_t was, pil, play_st = 0xFF;
            const uint16_t mw = ENG_R(ENG_W6, 0x20E04), bx = ENG_R(ENG_W6, 0x20E00), by = ENG_R(ENG_W6, 0x20E02);
            const int dlg = cr == 0xCC && mw == 0x10 && bx == 0 && by == 0;
            if (sap_in && mw == 0x20) play_st = sap_stage_seen;
            if (dlg && !was) pil = (uint8_t)(gm_sub_on && play_st < 4 && sp_cdpeek(0xA00Du) == 0 ? gm_peek(0x06A7) : 0xFF);
            was = (uint8_t)dlg;
            if (dlg && gm_sub_on && pil < 4 && play_st < 4) { a = sap_dlg_en[pil * 4 + play_st][0]; b = sap_dlg_en[pil * 4 + play_st][1]; y = 38; }
        }
#endif
        gm_sub_y = y;
        if (a != gm_sub1 || b != gm_sub2) { gm_wipe_n = 2; if (a) gm_pal = 1; gm_sub1 = a; gm_sub2 = b; }
    }
#endif
    {   /* (docs/67: play over - 10 s with no stage's frame-end CR (a briefing, the title after the game's end): a new high
           score saved then, never in play - a stage's CR stays 0x8C / 0xCC on the last ship too, when its count may read 0) */
        static uint16_t sv_stage_f; static uint8_t sv_end;
        if (cr == 0x8C || cr == 0xCC) { sv_stage_f = (uint16_t)f; sv_end = 0; }
        else if (!sv_end && (uint16_t)((uint16_t)f - sv_stage_f) >= 600) { sv_end = 1; if (sv_dirty && !gm_mac && !gm_open) sv_write(); }
    }
    if (f % 60 == 30 && f - sv_act < 600 && f - sv_run > 120) {
        uint32_t a = sp_cdpeek(SP_SCORE_AT) | sp_cdpeek(SP_SCORE_AT + 2) << 8 | sp_cdpeek(SP_SCORE_AT + 4) << 16;
        const uint32_t b = sp_cdpeek(SP_SCORE_AT) | sp_cdpeek(SP_SCORE_AT + 2) << 8 | sp_cdpeek(SP_SCORE_AT + 4) << 16;
        if (a == b && a > gm_best && a < 10000000u) { gm_best = a; sv_dirty = 1; }
    }
}
#endif
/* ---- Sapphire docs/67: the data track, fed through the core's sector port ----
   Sapphire's track 2 is 7,599 sectors (5,255 different): it does not fit PSRAM chip 1 beside the Arcade Card, so it is
   in chip 0 as the pack (tools/m3_trackpack.py, docs/49: the different sectors once each, LZ4 blocks, each sector's
   FNV-1a), the whole file from cart PK_FILE (bank 1 + 4 KB) on - its head (header, map, offsets, sums) and its first
   ~1 MB in banks 1-3, which windows 1-3 always show; the rest in banks 4-13, which command 68's pages 1-3 put in
   window 4-7 (page 6, the core's, back after). When the busy word's bit 1 says the CD unit wants a sector: its LBA, the
   sector made from the pack (the packed bytes a unit at a time: PK_BUF bytes read ahead under one page, so a run of
   sectors costs a page switch every PK_BUF bytes), then + 0x47000 (the sector's start: the core latches the LBA it wants
   then - read again first: a seek in between and the sector is not given), the 2,048 reads of + 0x46000 + (byte << 1),
   and + 0x47800 (its end: the CD unit may take it). The engine's master clock waits meanwhile (the CD firmware waits for
   a sector without limit, GoT docs/33), so a slow feed costs time, never a wrong frame. */
#define PK_FILE 0x081000u                                     /* (the pack's first byte: bank 1 + 4 KB; SAPFWTAB.BIN at bank 1) */
#define PK_LBA0 3590u                                         /* (track 2's first LBA: the disc's table) */
#ifndef PK_BUF
#ifdef SEC_TIMES
#define PK_BUF 3072                                           /* (the timed diagnostic build: room for its sums) */
#else
#define PK_BUF 4096                                           /* (SDRAM is nearly full: 4 KB of packed bytes, ~3 sectors a page switch) */
#endif
#endif
static uint32_t pk_n, pk_nu, pk_data, pk_pages, pk_busy, pk_bad;
static uint32_t pk_lo = 1, pk_hi;                             /* (the pack's bytes [pk_lo, pk_hi) in pk_buf: none) */
static uint8_t pk_buf[PK_BUF] __attribute__((aligned(4)));          /* (a fetch is PK_BUF bytes, or a unit: 4 KB at most) */
static uint8_t eng_sec[2048] __attribute__((aligned(4)));
static uint32_t eng_ready = 0xFFFFFFFFu;                      /* (the LBA eng_sec holds) */
static void eng_fail(const char *what, uint16_t code);
static int pk_page = 6;                                       /* (the page window 1 shows: 6, the core's, but while a read) */
static uint32_t pk_be32(uint32_t f)                           /* a big-endian long of the pack's head (banks 1-3: seen always) */
{
    const volatile uint16_t *w = (const volatile uint16_t *)(CART_BASE + PK_FILE + f);
    return (uint32_t)w[0] << 16 | w[1];
}
/* the page session: while window 1 shows a page of the pack, nothing may read the core's window - not pace_vbi on this
   SH2 (cdr_busy: it sends nothing, as for the feed's commands in Dracula X), not the secondary's sound or its lists
   (parked in SDRAM with its interrupts masked for the whole session, as command 68's own park). Opened only with no
   command under way and the secondary idle - else not now (-1): the main loop comes back at once. Closed with page 6 */
static int pk_sess;
static int pk_open(void)
{
    if (pk_sess) return 1;
    if (MARS_SYS_COMM0 != 0) return 0;
    cdr_busy = 1;
    if (MARS_SYS_COMM0 != 0) { cdr_busy = 0; return 0; }
    ED_PARK = 1;
    for (int n = 0; !ED_PARKED && n < 200000; n++) for (volatile int k = 0; k < 4; k++) { }
    if (!ED_PARKED) { ED_PARK = 0; cdr_busy = 0; pk_busy++; return 0; }   /* (the secondary at its job: later) */
    pk_sess = 1;
    return 1;
}
static int pk_go(int p)                                       /* window 1 to page p (command 68, in the session), the cache purged */
{
    if (pk_page == p) return 1;
    MARS_SYS_COMM2 = (uint16_t)p; COMM12_16 = 0;
    const int ok = ed_cmd_wait(68) && COMM12_16 == 1;         /* (the listener's four word writes to CTRL4-7) */
    CacheControl(0x11);
    if (!ok) return 0;
    pk_page = p; pk_pages++;
    return 1;
}
static void pk_close(void)
{
    if (!pk_sess) return;
    if (pk_page != 6 && !pk_go(6)) eng_fail("PAGE 6 (COMMAND 68) REFUSED", 0x4EE8);   /* (the core's page back) */
    ED_PARK = 0;
    for (int n = 0; ED_PARKED && n < 4000000; n++) for (volatile int k = 0; k < 4; k++) { }
    cdr_busy = 0; pk_sess = 0;
}
static int pk_fetch(uint32_t f, uint32_t n)                   /* the pack's bytes [f, f + n) into pk_buf; 0 a page refused, -1 not now */
{
    if (f >= pk_lo && f + n <= pk_hi) return 1;
    uint32_t want = f + PK_BUF;
    if (want < f + n) want = f + n;
    pk_lo = f; pk_hi = f;
    uint8_t *d = pk_buf;
    while (pk_hi < want) {
        const uint32_t c = PK_FILE + pk_hi;                   /* (the cart offset) */
        uint32_t len = want - pk_hi;
        const uint8_t *src;
        if (c < 0x200000u) { if (c + len > 0x200000u) len = 0x200000u - c; src = (const uint8_t *)(CART_BASE + c); }
        else {
            const uint32_t pe = (c & ~0x1FFFFFu) + 0x200000u;
            if (c + len > pe) len = pe - c;
            if (!pk_open()) { pk_lo = 1; pk_hi = 0; return -1; }
            if (!pk_go((int)(c >> 21))) { pk_lo = 1; pk_hi = 0; return 0; }
            src = (const uint8_t *)(CART_BASE + 0x200000u + (c & 0x1FFFFFu));
        }
        for (uint32_t i = 0; i < len; i++) d[i] = src[i];     /* (bytes: an odd start is a 16-bit bus read each) */
        d += len; pk_hi += len;
    }
    return 1;
}
static int pk_lz4(const uint8_t *s, uint32_t n, uint8_t *out)  /* (tools/m3rt/trackpak.c's) */
{
    uint32_t i = 0, o = 0;
    while (i < n) {
        const uint8_t t = s[i++]; uint32_t L = t >> 4;
        if (L == 15) { uint8_t x; do { if (i >= n) return -1; x = s[i++]; L += x; } while (x == 255); }
        if (i + L > n || o + L > 2048) return -1;
        for (uint32_t j = 0; j < L; j++) out[o++] = s[i++];
        if (i >= n) break;
        if (i + 2 > n) return -1;
        const uint32_t off = s[i] | (uint32_t)s[i + 1] << 8; i += 2;
        uint32_t m = (t & 15) + 4;
        if ((t & 15) == 15) { uint8_t x; do { if (i >= n) return -1; x = s[i++]; m += x; } while (x == 255); }
        if (off == 0 || off > o || o + m > 2048) return -1;
        for (uint32_t j = 0; j < m; j++, o++) out[o] = out[o - off];
    }
    return (int)o;
}
static int pk_sector(uint32_t s, uint8_t *out)               /* track 2's sector s from the pack; 1 checked, 0 bad, -1 not now */
{
    if (s >= pk_n) return 0;
    const uint32_t e = pk_be32(0x14 + 4 * s), u = e & 0xFFFFFFu;
    if (u >= pk_nu) return 0;
    const uint32_t ofs = 0x14 + 4 * pk_n;
    const uint32_t a = pk_be32(ofs + 4 * u), b = pk_be32(ofs + 4 * u + 4);
    if (b <= a || b - a > 4096) return 0;
    { const int r = pk_fetch(pk_data + a, b - a); if (r <= 0) return r; }
    const uint8_t *p = pk_buf + (pk_data + a - pk_lo);
    if (e & 0x80000000u) { if (b - a != 2048) return 0; for (int i = 0; i < 2048; i++) out[i] = p[i]; }
    else if (pk_lz4(p, b - a, out) != 2048) return 0;
    uint32_t h = 0x811C9DC5u;
    for (int i = 0; i < 2048; i++) h = (h ^ out[i]) * 0x01000193u;
    return h == pk_be32(0x14 + 4 * pk_n + 4 * (pk_nu + 1) + 4 * s);
}
/* docs/122 (the owner's v48 videos: the game at 42-49 frames a second at NOW LOADING, 32 in a briefing, 60 in a stage):
   the machine stands still while it wants a sector, and the sector is given only here, between two pictures. A picture
   takes the master ~20 ms on the console, a sector is wanted every ~13 ms of the game's time when it reads its disc: the
   game ran at the pictures' pace (FPS = PIC on the console's DIAGNOSTICS; ares with a master slowed to the console's
   pace: FPS = PIC = 21 at NOW LOADING and in the briefing). While sectors are wanted, eng_main now draws a picture at
   most every ENG_FEED_PIC sixtieths and feeds the rest of the time */
#ifndef ENG_FEED_PIC
#define ENG_FEED_PIC 4
#endif
static uint32_t eng_fed_t = 0x80000000u, eng_fed_n, eng_pic_t;
static void eng_feed(void)
{
    if (!(ENG_R(ENG_W7, 0x40004) & 2)) return;                 /* (no sector wanted, or the port has it) */
    const uint32_t lba = (uint32_t)(ENG_R(ENG_W7, 0x40002) & 0x1F) << 16 | ENG_R(ENG_W7, 0x40000);
    eng_want = lba; eng_wants++;
    if (lba >= W_STAGE && lba < W_STAGE + 724u * 5u) sap_stage_seen = (uint8_t)((lba - W_STAGE) / 724u);
    uint32_t src = lba;                                       /* (the sector whose bytes go: the one wanted, but the stage select's) */
#ifdef GOT_MENU
    if (gm_mac == 30 && lba == W_GAME) gm_mgo(31, eng_last);  /* (docs/58: the game's start asked - the block's turn next) */
    if (gm_mac == 31) {
        if (lba == W_BRIEF && !gm_bset) { gm_poke(SP_STAGE_AT, (uint32_t)(gm_stage - 1)); gm_bset = 1; }   /* (the block's read begun) */
        if (gm_stage >= 2 && lba >= W_BRIEF_OWN && lba < W_BRIEF_OWN + 64u) src = W_BRIEF_N + 724u * (gm_stage - 2u) + (lba - W_BRIEF_OWN);
        else if (lba >= W_STAGE + 724u * (gm_stage - 1u) + 590u && lba < W_STAGE + 724u * (gm_stage - 1u) + 596u) gm_mgo(32, eng_last);
    }
#endif
    if (src >= W_STAGE && src < W_STAGE + 724u * 5u && (src - W_STAGE) % 724u >= 596u)
        sap_brief_lba = sap_st_lba[(src - W_STAGE) / 724u];   /* (docs/77: a briefing's sectors - its stage's track) */
    if (src != eng_ready) {
        const uint32_t s = src - PK_LBA0;
        const int r = src < PK_LBA0 ? 0 : pk_sector(s, eng_sec);
        pk_close();                                           /* (page 6 again, the secondary and pace_vbi let go) */
        if (r < 0) return;                                    /* (not now: the next pass) */
        if (!r) {                                             /* (not track 2's, or the pack failed: zeros, counted) */
            for (int i = 0; i < 2048; i++) eng_sec[i] = 0;
            eng_feed_fail++; if (src >= PK_LBA0 && s < pk_n) pk_bad++;
        }
        eng_ready = src;
    }
    (void)ENG_R(ENG_W7, 0x47000);                             /* the sector's start: the core latches the LBA it wants now */
    const uint32_t again = (uint32_t)(ENG_R(ENG_W7, 0x40002) & 0x1F) << 16 | ENG_R(ENG_W7, 0x40000);
    if (again != lba) return;                                 /* (a seek in between: the next pass gives the new one) */
    const volatile uint16_t *sp = (const volatile uint16_t *)(ENG_W7 + 0x46000u);
    for (int i = 0; i < 2048; i++) (void)sp[eng_sec[i]];      /* + 0x46000 + (byte << 1): the byte, in order */
    eng_fed_t = gTicks; eng_fed_n++;                          /* (docs/122: the game reads its disc - eng_main draws less meanwhile) */
#if defined(SAP_ADPCM) && !defined(SAP_NOTAKE)
    {   /* (docs/67: the take, for the secondary's ADPCM loads - with the sound log's write pointer now: the machine stands
           still while a sector is wanted, so every log entry before the take is in, none after) */
        unsigned w = ENG_R(ENG_W7, 0x4E400) & 511;
        for (int k = 0; k < 4; k++) { const unsigned w2 = ENG_R(ENG_W7, 0x4E400) & 511; if (w2 == w) break; w = w2; }
        if (ADS.tq_w - ADS.tq_r < 64) { const unsigned q = ADS.tq_w & 63; ADS.tq_lba[q] = src; ADS.tq_pos[q] = (uint16_t)w; ADS.tq_w = ADS.tq_w + 1; }
        else ADS.drops = ADS.drops + 1;
    }
#endif
    (void)ENG_R(ENG_W7, 0x47800);                             /* the sector's end: the CD unit may take it */
    eng_fed++;
}
#ifdef SAP_ADPCM
/* docs/67: a page of ADPCM RAM's mirror a pass of the main loop, when the secondary has assigned a sector to one (snd.c
   adm_assign): the sector made from the pack again (eng_sec, then the feed's copy marked stale), through the frame
   buffer's list area (free between a picture's swap and the next draw_hook, as eng_restart uses it) and command 101
   into bank 15 + 0x50000 + 2 KB x the page; the page then played (done = seq) unless another load took it meanwhile */
static void eng_ad_copy(void)
{
    int pg = -1; uint16_t s = 0;
    for (int i = 0; i < 32; i++) { s = ADS.seq[i]; if (s != ADS.done[i]) { pg = i; break; } }
    if (pg < 0) return;
    const uint32_t lba = ADS.lba[pg];
    if (lba < PK_LBA0 || lba - PK_LBA0 >= pk_n) { ADS.done[pg] = s; eng_ad_fails++; return; }   /* (not track 2's) */
    const int r = pk_sector(lba - PK_LBA0, eng_sec);
    pk_close(); eng_ready = 0xFFFFFFFFu;                      /* (eng_sec is this sector's now) */
    if (r < 0) return;                                        /* (not now: the next pass) */
    if (!r) { ADS.done[pg] = s; eng_ad_fails++; return; }    /* (the pack failed: that page silent) */
    pal_wait(0x16);
    cdr_busy = 1;
    bg2_take();
    for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { }
    {   volatile uint32_t *d = (volatile uint32_t *)(0x24000000u + BG2_LIST); const uint32_t *q = (const uint32_t *)eng_sec;
        for (int i = 0; i < 512; i++) d[i] = q[i]; }
    volatile uint8_t *fm = (volatile uint8_t *)0x20004000;
    *fm = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }          /* (the frame buffer to the 68000) */
    MARS_SYS_COMM2 = (uint16_t)(BG2_LIST >> 4); COMM8_32 = AD_MIR_CART + 2048u * (uint32_t)pg; COMM12_16 = 0xFFFF;
    const int ok = ed_cmd(101) && COMM12_16 == 0;
    *fm = 0x80; while (!(MARS_SYS_INTMSK & 0x8000)) { }       /* (and back) */
    cdr_busy = 0;
    if (!ok) { eng_ad_fails++; cd_answer_reset(); return; }
    if (ADS.seq[pg] == s) ADS.done[pg] = s;
    eng_ad_copies++;
}
#endif
static void eng_pad(void)                                     /* the pad: Mednafen's order, a read at + 0x48000 + (b << 4) */
{
    /* docs/51: on the console the 68000 is still on the last picture's list at nearly every picture of the game, so the
       pad's command was skipped for good (docs/107 skipped it, never waited): the pad dead from the first music on.
       Now waited for, up to two vertical blanks; past that the last word read is sent again */
    static uint16_t p_last;
    /* docs/53: the wait itself with cdr_busy clear - pace_vbi returns at once while it is set, and a swap's blank that
       fell into the wait lost its colours and its commit for a frame (the title's flame band torn about once a second) */
#ifdef SEC_TIMES
    uint32_t tp = wdt_now();                                  /* (docs/67: [13] the pad's wait for COMM0, [14] its command) */
#endif
#ifdef SAP_PADVB
    uint16_t p;
    {   /* (docs/67: the blanks' word and what was pressed since the last picture - no command, no wait) */
        uint32_t sr; __asm__ volatile("stc sr,%0" : "=r"(sr));
        const uint32_t m = sr | 0xF0u; __asm__ volatile("ldc %0,sr" : : "r"(m));
        p = (uint16_t)(padvb_now_ | padvb_or_); padvb_or_ = 0;
        __asm__ volatile("ldc %0,sr" : : "r"(sr));
        if (!padvb_n_) p = 0;                                 /* (no blank's word yet) */
        got_padw = p; got_padw_or |= p;
    }
#else
    for (uint32_t t0 = gTicks; ; ) {
        while (MARS_SYS_COMM0 != 0 && gTicks - t0 < 2) { LT_POLL(); }
        cdr_busy = 1;
        if (MARS_SYS_COMM0 == 0 || gTicks - t0 >= 2) break;   /* (else the blank's commit came in between: again) */
        cdr_busy = 0;
    }
#ifdef SEC_TIMES
    SEC_T(13, tp);
#endif
    uint16_t p = p_last;
    if (MARS_SYS_COMM0 != 0) {
#ifdef DX_PROF
        pf_skip++;
#endif
#ifdef DX_PADDIAG
        pd_skip++;
#endif
        got_padskip++; CRUMB_M(0x07);
    } else {
        p = cd_pad(0, 0); p_last = p;
#ifdef SEC_TIMES
        SEC_T(14, tp);
#endif
        got_padw = p; got_padw_or |= p; got_tick = MARS_SYS_COMM10;   /* (docs/47: the word's bits ever seen; the 68000's vblank count, cmd 48's COMM10) */
#ifdef DX_PADDIAG
        pd_reads++; pd_raw |= p; pd_tick = MARS_SYS_COMM10;
#endif
    }
    cdr_busy = 0;
#endif
    uint32_t b = 0;
    if (p & SEGA_CTRL_C) b |= 1;                              /* I (jump) */
    if (p & SEGA_CTRL_B) b |= 2;                              /* II (attack) */
    /* (docs/132: on the console the stack's 6-button read reports X / Y / Z / MODE bits never pressed - they were
       SELECT, and RUN came with SELECT: the PC Engine's reset pair, which the System Card doesn't take as RUN. The
       three-button pad's buttons only: A is SELECT, Start alone is RUN) */
    if (p & SEGA_CTRL_A) b |= 4;                              /* SELECT */
    if (p & SEGA_CTRL_START) b |= 8;                          /* RUN */
    if (p & SEGA_CTRL_UP) b |= 16;
    if (p & SEGA_CTRL_RIGHT) b |= 32;
    if (p & SEGA_CTRL_DOWN) b |= 64;
    if (p & SEGA_CTRL_LEFT) b |= 128;
#ifdef GOT_AUTOSTART
    {   /* (docs/50: the console's pad gives no button (docs/46-48) - while the game's intro / title / game-over music is
           the last track asked (3-6), RUN for 12 of the 68000's vblanks (command 48's count) every 252, the first 240 after it began; off once a stage's
           or a boss's track (7-17) is asked, so never a pause in play. The pad's own buttons still pass) */
        static uint16_t t0; static int on, seen; const uint16_t now = MARS_SYS_COMM10;
        if (eng_tlast && (p & 0x0FFF)) seen = 1;               /* (docs/51: the pad works - no more RUN from here) */
        if (!seen && eng_tlast >= 4 && eng_tlast <= 6) {       /* (docs/51: not track 3, the intro) */
            if (!on) { on = 1; t0 = now; }
            const uint16_t d = (uint16_t)(now - t0);
            if (d >= 240) { if (d < 252) b |= 8u; else t0 = now; }
        } else on = 0;
    }
#endif
#ifdef DX_AUTORUN
    {   /* (docs/133: the console test without a hand on the pad - RUN alone for 10 reads every 200, from read 300 on;
           the pad itself is ignored) */
        static uint32_t ar_n; ar_n++;
        b = (ar_n >= 300 && ar_n % 200 < 10) ? 8u : 0u;
    }
#endif
#ifdef GOT_MENU
    b = gm_pad(p, b, eng_last);                               /* (docs/56: Start's tap and hold, the menu, the stage select) */
#endif
    (void)ENG_R(ENG_W7, 0x48000 + (b << 4));
#ifdef DX_PADDIAG
    pd_sent |= (uint16_t)b;
#endif
}
/* docs/114: the back sprites' palettes (main.c, spr_thr): each palette a back sprite on screen uses is shown through
   (bit 15) - in place if no front sprite on screen uses it, else in a palette none uses (the last picture's choice
   kept while it is free: the sprites' attributes unchanged, nothing redrawn); none free - drawn in front, as before */
#ifdef BG2_X32
#include "bgx.c"
#ifndef BGX_ROOM
#define BGX_ROOM 8
#endif
void spr_clear(uint8_t *row, uint32_t words, uint32_t rows);  /* (spr_rows.s: 16-bit zeros, in the normal image) */
/* docs/60: the background palettes the 32X draws this picture (bg2_x32_draw - the secondary's, read past the cache)
   each given a 32X palette no sprite uses now (bgx_taken: the sprites' and the back sprites' copies, spr_prio) - the
   one it had while that is free. None free: not drawn this picture. Called at pic_extras, after the blank */
/* docs/61: the pictures in which this read came before the secondary's choice - the choice's count (bg2_x32_seq) as
   it was before the job was given (seq0), at the read (seq1), and when the job is over (the next picture's seq0): a
   choice was made after the read if seq1 is still seq0 and the job's end is not. (A picture whose job makes no
   choice - the background off - counts nothing.) */
static uint32_t bgx_seq0, bgx_seq1, bgx_early;
static void bgx_assign(void)
{
    static uint8_t was[16];
    const uint16_t set = *(volatile uint16_t *)((uintptr_t)&bg2_x32_draw | 0x20000000);
    bgx_seq1 = *(volatile uint32_t *)((uintptr_t)&bg2_x32_seq | 0x20000000);   /* (as read; judged at the next picture, bgx_slots) */
    uint16_t got = 0, tk = bgx_taken;
    for (int q = 0; q < 16; q++) bgx_q[q] = 0;
    for (int p = 0; p < 16; p++) {
        if (!(set >> p & 1)) { was[p] = 0; continue; }
        int q = was[p] ? was[p] - 1 : -1;
        if (q < 0 || (tk >> q & 1)) { q = -1; for (int k = 0; k < 16; k++) if (!(tk >> k & 1)) { q = k; break; } }
        if (q < 0) { was[p] = 0; continue; }
        tk |= (uint16_t)(1u << q); was[p] = (uint8_t)(q + 1); bgx_base[p] = (uint8_t)(q << 4); bgx_q[q] = (uint8_t)(p + 1);
        got |= (uint16_t)(1u << p);
    }
    bgx_set = got;
}
/* the sprites' palettes this picture, and the room told to rt_bg2.c for its choice (before the picture's job is
   given): the 32X palettes free of sprites - by their most in the last pictures, falling one every 64 - less a spare,
   BGX_ROOM at most; none with the background off */
extern int bg2_x32_budget;                                    /* (docs/68: tools/sap_bg2.patch) */
#ifdef SAP_X32ALL
extern int bg2_x32_all, bg2_x32_allow;
#endif
static void bgx_slots(uint16_t taken, int bg_on)
{
    static uint8_t peak, fall;
    {   const uint32_t now = *(volatile uint32_t *)((uintptr_t)&bg2_x32_seq | 0x20000000);   /* (the job before is over) */
        if (bgx_seq1 == bgx_seq0 && now != bgx_seq0) bgx_early++;
        bgx_seq0 = bgx_seq1 = now; }                          /* (before this picture's job is given) */
    bgx_taken = bg_on ? taken : 0xFFFF;
    int n = 0; for (int q = 0; q < 16; q++) n += taken >> q & 1;
#ifdef SAP_COVER
    {   extern int bg2_x32_free;                              /* (docs/87: the cover's room - the 32X palettes the sprites take now,
                                                     not by their peak: bgx_assign gives the 32X's palettes by what they take now) */
        bg2_x32_free = bg_on ? 16 - n : 0;
#ifdef SAP_FREE_LESS
        bg2_x32_free = bg2_x32_free > SAP_FREE_LESS ? bg2_x32_free - SAP_FREE_LESS : 0;   /* (docs/97: a diagnostic build - a second player's palettes) */
#endif
        }
#endif
    if (n >= peak) { peak = (uint8_t)n; fall = 0; } else if (++fall >= 64) { fall = 0; peak--; }
#ifndef SAP_PEAK_MIN
#define SAP_PEAK_MIN 9
#endif
    /* docs/87 (v21 on the console: stage 1's city orange, spreading for 0.3 s, as the stage begins): the room fell as
       the sprites came (the briefing had none: the peak had fallen), a palette had to leave the 32X, the merge placed
       every palette again - 16,000 list words, ~16 frames of new tiles in old colours. The sprites are given at least
       SAP_PEAK_MIN palettes' room: stage 1 shows 3-7 sprite palettes, 8 at times, 10 once (the PC machine, every 20th
       frame of 11,700) - the room falls in play no more. In a stage only (sap_in): at the title and the briefings the
       floor made the engine ~600 frames late by stage 1 (ares: the 32X's fewer palettes, more merging, the CD fed later) */
    const int room = 15 - (sap_in && peak < SAP_PEAK_MIN ? SAP_PEAK_MIN : peak);   /* (in a stage only: the title's and the
                                                     briefings' palettes need the room - with it there, they ran slower) */
    bg2_x32_room = gm_col == 2 ? 0 : room > BGX_ROOM ? BGX_ROOM : room < 0 ? 0 : room;   /* (docs/68: COLOURS FAST - none) */
#ifdef SAP_X32ALL
    /* docs/82: a picture with no sprites (the intro: its ship is all background, a pose every 2 frames) - every palette
       on the map to the 32X, whose frame buffer is swapped whole: no picture seen half sent to the plane (the console's
       blocks, two poses at once). Room: all 16 then (no sprite needs a 32X palette) */
    {   int none = 1;                                         /* (no sprite on the screen: CR's sprite bit is on in the intro) */
        for (int i = 0; i < 64 && none; i++) { const int y = eng_v.sat[4 * i] & 0x3FF, x = eng_v.sat[4 * i + 1] & 0x3FF;
            if (y > 0 && y < 64 + 240 && x > 0 && x < 32 + 256 + 32) none = 0; }
#ifdef SAP_X32SPR
        /* docs/116: with sprites too - a new screen (a boss's death: the flames, 2 palettes; ares, recording playL
           36,175-36,211) was seen as the old stage for 0.3 s, then in patches as its list went out over pictures. Its
           palettes go to the 32X while the plane changes a lot (rt_bg2's x32_heavy), as many as the sprites leave room */
        extern int bg2_x32_spr;                               /* (rt_bg2: a new screen then only from X32SPR_MIN tiles) */
        bg2_x32_allow = bg_on && gm_col != 2; bg2_x32_spr = !none;
        if (bg2_x32_allow && none) bg2_x32_room = 15; }
#else
        bg2_x32_allow = bg_on && none && gm_col != 2; }
    if (bg2_x32_allow) bg2_x32_room = 15;
#endif
#endif
    bg2_x32_budget = gm_col == 1 ? 4096 : 256;                /* (docs/68: AUTO - the 32X's palettes 256 entries of the map at most:
                                                                 the title's small ones, not stage 1's large; EXACT - any) */
}
#endif
static void spr_prio(void)
{
    static uint8_t was[16];                                   /* (palette p's back copy last picture: q + 1, 0 none) */
#ifdef BG2_X32
    if (!(eng_v.t.CR & 0x80)) bgx_slots(0, 0);                /* (the background off: nothing of it drawn) */
#endif
    if (!(eng_v.t.CR & 0x80)) { spr_thr = 0; for (int p = 0; p < 16; p++) was[p] = 0; return; }   /* (docs/115: the
                                                     background off - all of it colour 0: the back sprites show) */
    uint16_t front = 0, back = 0;
    uint16_t bit[16]; { unsigned m = 1; for (int p = 0; p < 16; p++, m <<= 1) bit[p] = (uint16_t)m; }   /* (Sapphire docs/104:
                                                     a variable shift is a library call on the SH2) */
    for (int i = 0; i < 64; i++) {
        const uint16_t *s = eng_v.sat + 4 * i; const int y = (s[0] & 0x3FF) - 64, x = (s[1] & 0x3FF) - 32;
        if (y >= 240 || y <= -64 || x >= 256 || x <= -32) continue;
        if (s[3] & 0x80) front |= bit[s[3] & 15]; else back |= bit[s[3] & 15];
    }
    uint8_t to[16]; uint16_t taken = front | back, thr = 0;
    for (int p = 0; p < 16; p++) {
        to[p] = (uint8_t)p;
        if (!(back & bit[p])) { was[p] = 0; continue; }
        if (!(front & bit[p])) { to[p] = (uint8_t)p; thr |= bit[p]; spr_srcp[p] = (uint8_t)p; was[p] = (uint8_t)(p + 1); continue; }
        int q = was[p] ? was[p] - 1 : -1;
        if (q < 0 || q == p || (taken & bit[q])) { q = -1; for (int k = 15; k >= 0; k--) if (!(taken & bit[k])) { q = k; break; } }
        if (q < 0) { was[p] = 0; continue; }                  /* (no palette free: in front) */
        taken |= bit[q]; thr |= bit[q]; spr_srcp[q] = (uint8_t)p; to[p] = (uint8_t)q; was[p] = (uint8_t)(q + 1);
    }
    spr_thr = thr;
#ifdef BG2_X32
    bgx_slots(taken, 1);
#endif
    for (int i = 0; i < 64; i++) { uint16_t *s = eng_v.sat + 4 * i;
        if (!(s[3] & 0x80) && to[s[3] & 15] != (s[3] & 15)) s[3] = (uint16_t)((s[3] & ~15) | to[s[3] & 15]); }
}
/* docs/74: a block of VRAM from the cart's window, read until two readings in a row agree (four at most). The console
   reads the window wrong now and then (docs/50: eng_verify mends a block later, eight blocks a picture); where the game
   writes new patterns every frame - the intro's ship growing - a wrong block was drawn before it was mended: the ship in
   pieces on the console (v5-v8), whole in ares, whose window never reads wrong. eng_rd2: the blocks read again */
static void eng_blk_read(int k, uint16_t *d)
{
#ifdef SAP_SLOW
    for (volatile uint32_t n = SAP_SLOW; n; n--) { }
#endif
    const volatile uint16_t *src = (const volatile uint16_t *)(ENG_W6 + 128u * k);
    for (int i = 0; i < 64; i++) d[i] = src[i];
    for (int t = 0; t < 3; t++) {
        int diff = 0;
        for (int i = 0; i < 64; i++) { const uint16_t w = src[i]; if (w != d[i]) { d[i] = w; diff = 1; } }
        if (!diff) return;
        eng_rd2++;
    }
}
/* the picture the engine has now: VRAM's changed blocks (each block's stamp: the frame of its last write), the colours,
   the sprite table, the snapshot's registers; the stamps as the sprite cells' tags (VSRC_CODE | the frame) */
/* docs/75 (the console, v9: the intro's ship with every other cell stale and two poses in one picture): the game
   writes the ship's cells anew each frame; a picture read part-way through such a frame has the sprite table of the
   last whole frame and cells half of the next. A picture that found a block under way sets eng_sync: the next 60
   pictures are read right after a frame's end (the loop waits for the frame count to change), not staged ahead.
   eng_mix: pictures that still found one, read that way */
/* docs/78 (the owner: "Remove white flashes from sprites when they die"; the console, v13: enemies solid white or
   orange for a second at a time): the game keeps two sprite palettes of one colour (Mednafen, every 7th frame of
   stage 1: palette 0 all $1FF, palette 15 all $038) and gives a sprite one of them for the frames it is hit or dies -
   every other frame on the PC Engine, held for pictures on end at 25 pictures a second. gm_flash off (the default):
   a sprite in a palette of one colour is drawn in the palette its cell was last seen in (flash_pal, by the cell's
   64 words); a cell never seen in another keeps it (the shots and sparks that are white by design).
   docs/88 (the owner, v22: "Stage 1 is still fucked by the big red dudes"): palette 15's red ($038) is not a flash - a
   dying airship is drawn in it for ~130 frames (Mednafen, recording playL 8,544-8,674: 4 sprites in palette 15 on
   every even frame); put back in its old palette its dying cells showed as a black hull. Only white is a flash now */
static uint8_t flash_pal[512];
/* docs/88: the game draws a dying airship red and in its own dark palette on alternate frames (Mednafen 8,625-8,636:
   palette 15 on even frames, 8 on odd) - on a television a red airship. The 32X shows a picture every 2-3 frames, so
   it caught either phase at random (a slow red / black flicker). A cell seen in a one-colour palette other than white
   in the last two pictures keeps that palette */
static struct { uint16_t k; uint8_t age, pal; } red_t[16];
/* docs/91, STEADY BLINK: a picture from an even frame (eng_last) takes the odd frame before it's sprites too - those not
   the same in the even one, behind the even frame's (its visible ones first, in their order), up to the 64 places. What
   the game draws on alternate frames shows as both at once, as a television's eye has it: on / off blinks steady on,
   red / dark the red in front, sets of sprites shared out over two frames all there. The odd table is read while the
   engine waits for the even frame (eng_odd_grab) */
static uint16_t odd_sat[256]; static uint32_t odd_f = 0xFFFFFFFFu, eng_steady_n;
__attribute__((section(".rodata.sap_steady"), noinline)) static void eng_odd_grab(uint32_t f)
{
    if (f == odd_f) return;
    odd_f = 0xFFFFFFFFu;
    if (!ENG_SPR_ON(ENG_R(ENG_W6, 0x20E06))) return;
    for (int i = 0; i < 256; i++) odd_sat[i] = ENG_R(ENG_W6, 0x20C00 + 2 * i);
    if (ENG_R(ENG_W6, 0x20E08) == f) odd_f = f;               /* (the frame ended meanwhile: not one frame's) */
}
__attribute__((section(".rodata.sap_steady"), noinline)) static int eng_spr_seen(const uint16_t *e)
{
    const int y = (e[0] & 0x3FF) - 64, x = (e[1] & 0x3FF) - 32;
    return y > -64 && y < 224 && x > -32 && x < 256;
}
__attribute__((section(".rodata.sap_steady"), noinline)) static void eng_steady_merge(void)
{
    if (!gm_steady || !sap_in || odd_f + 1 != eng_last || !ENG_SPR_ON(eng_v.t.CR)) return;
    uint16_t m[256]; int n = 0;
    for (int i = 0; i < 64; i++) { const uint16_t *e = eng_v.sat + 4 * i;
        if (eng_spr_seen(e)) { m[4 * n] = e[0]; m[4 * n + 1] = e[1]; m[4 * n + 2] = e[2]; m[4 * n + 3] = e[3]; n++; } }
    const int ne = n;
    for (int i = 0; i < 64 && n < 64; i++) { const uint16_t *e = odd_sat + 4 * i;
        if (!eng_spr_seen(e)) continue;
        int j = 0;
        for (; j < ne; j++) if (m[4 * j] == e[0] && m[4 * j + 1] == e[1] && m[4 * j + 2] == e[2] && m[4 * j + 3] == e[3]) break;
        if (j < ne) continue;
        m[4 * n] = e[0]; m[4 * n + 1] = e[1]; m[4 * n + 2] = e[2]; m[4 * n + 3] = e[3]; n++;
    }
    for (int i = 0; i < 4 * n; i++) eng_v.sat[i] = m[i];
    for (int i = 4 * n; i < 256; i++) eng_v.sat[i] = 0;
    eng_steady_n += n - ne;
}
/* docs/92: the game's one-colour sprite palettes other than white (the red, $038) alternate frame by frame with the
   sprite's own (a dying airship, a boss being hit): a television's eye sees the two mixed - red-tinted. Held in front
   (docs/88, 91) they were a solid red-orange silhouette for as long as the hits went on (owner's 234330467, stage 3's
   boss 40.9-44.3 s). With HIT FLASH off each such palette is drawn as that mix: its sprites' own palette (flash_pal, the
   first of them that has one) half and half with the red, channel by channel */
__attribute__((section(".rodata.sap_steady"), noinline)) static void eng_red_blend(unsigned onec)
{
    for (int p = 0; p < 16; p++) {
        if (!(onec >> p & 1) || (eng_v.color[256 + 16 * p + 1] & 0x1FF) != 0x038) continue;   /* (the red alone: other one-colour
                                                              palettes are the game's fades and texts - ares, v27's first build: the
                                                              stage's fly-in blended, the engine 450 frames behind by stage 1) */
        int b = -1;
        for (int i = 0; i < 64 && b < 0; i++) { const uint16_t *e = eng_v.sat + 4 * i;
            if ((e[3] & 15) != (unsigned)p) continue;
            const unsigned k = (e[2] >> 1) & 0x1FF;
            if (flash_pal[k] != 0xFF && flash_pal[k] != p) b = flash_pal[k]; }
        if (b < 0) continue;
        uint16_t *c = eng_v.color + 256 + 16 * p; const uint16_t *o = eng_v.color + 256 + 16 * b; const unsigned r = c[1] & 0x1FF;
        for (int i = 1; i < 16; i++) { const unsigned q = o[i] & 0x1FF;
            c[i] = (uint16_t)((((q >> 6 & 7) + (r >> 6 & 7) + 1) >> 1) << 6 | (((q >> 3 & 7) + (r >> 3 & 7) + 1) >> 1) << 3 | (((q & 7) + (r & 7) + 1) >> 1)); }
    }
}
/* docs/92: STEADY BLINK's retry (a picture that found blocks under way is made again from the newest frame): an even
   frame there too - the odd one read, then the next waited for (on the console the retries are many: the owner's v26
   videos still had the bombs white and blue by turns) */
__attribute__((section(".rodata.sap_steady"), noinline)) static uint32_t eng_even(uint32_t g)
{
    if (!gm_steady || !sap_in || !(g & 1)) return g;   /* (in a stage only: v27's first builds, the briefing at half speed) */
    eng_odd_grab(g);
    /* (a read of the cart's window every ~40 us, not back to back: ares - polled flat out, the engine lost 570 frames
       by stage 1: the window's reads take its bus) */
    for (int n = 0; n < 600 && ENG_R(ENG_W6, 0x20E08) == g; n++) for (volatile int d = 0; d < 150; d++) { }
    return ENG_R(ENG_W6, 0x20E08);
}
static void eng_noflash(void)
{
    static uint8_t init;
    if (!init) { init = 1; for (int i = 0; i < 512; i++) flash_pal[i] = 0xFF; for (int j = 0; j < 16; j++) red_t[j].age = 0xFF; }
    if (!ENG_SPR_ON(eng_v.t.CR)) return;
    unsigned one = 0, onec = 0;                               /* the sprite palettes of one colour: white / another */
    for (int p = 0; p < 16; p++) {
        const uint16_t *c = eng_v.color + 256 + 16 * p; const uint16_t c1 = c[1] & 0x1FF; int u = c1 != 0;
        for (int i = 2; i < 16 && u; i++) u = (c[i] & 0x1FF) == c1;
        if (u && (c1 & 7) >= 6 && (c1 >> 3 & 7) >= 6 && (c1 >> 6 & 7) >= 6) one |= 1u << p;   /* white (docs/78) */
        else if (u) onec |= 1u << p;                          /* red (docs/88: the game's, kept) */
    }
    for (int j = 0; j < 16; j++) if (red_t[j].age < 0xFF) red_t[j].age++;
    if (onec == 0xFFFF) onec = 0;
    if (gm_flash || one == 0xFFFF) one = 0;                   /* (all of them: a fade to white - the game's picture) */
    if (!one && !onec) return;
    for (int i = 0; i < 64; i++) {
        uint16_t *e = eng_v.sat + 4 * i; const unsigned k = (e[2] >> 1) & 0x1FF, pal = e[3] & 15;
        if (onec >> pal & 1) {
            int j, o = 0;
            for (j = 0; j < 16 && red_t[j].k != k; j++) if (red_t[j].age > red_t[o].age) o = j;
            if (j == 16) j = o;
            red_t[j].k = (uint16_t)k; red_t[j].age = 0; red_t[j].pal = (uint8_t)pal;
            continue;
        }
        if (one >> pal & 1) { if (flash_pal[k] != 0xFF) e[3] = (uint16_t)((e[3] & ~15u) | flash_pal[k]); continue; }
        flash_pal[k] = (uint8_t)pal;
        for (int j = 0; j < 16; j++)
            if (red_t[j].k == k && red_t[j].age <= 2 && (onec >> red_t[j].pal & 1)) { e[3] = (uint16_t)((e[3] & ~15u) | red_t[j].pal); break; }
    }
    if (onec && !gm_flash) eng_red_blend(onec);
}
/* docs/116 (the owner's v42 videos: stage 5's boss a white silhouette two pictures in three; "There will be no sprite or
   icons flashing in the game"): the bosses drawn as background tiles flash by a background palette made one colour -
   white $1FF or red $038 - for a frame (the PC machine, recording playL, every frame's colours: palette 15 at 71,244-
   72,523, 337 runs of 1-4 frames, one of 51 as the boss comes in; stage 3's whole-screen white, palette 14, 8 frames four
   times at 46,140-46,397). With HIT FLASH off such a palette is shown with the colours it last had (BGF_MAX frames at
   most: longer, it is the game's own picture). The title's fade to white (6,529-6,575: every palette, two or more at
   once from its start) is left alone: two or more palettes one colour at once - none is held */
/* docs/118 (the owner's v44 videos at 60 a second: the briefing's green panels blink every frame): the game itself sets a
   colour to one value on even frames and another on odd ones - a see-through look on a CRT (the PC machine, playL: the
   five briefings, background palette 1 index 4, $002 / $110 frame by frame, 653-703 frames each). With STEADY BLINK on
   such a palette is shown as the mean of its two phases while it alternates (picture frames one or two apart) */
__attribute__((section(".rodata.sap_steady"), noinline)) static void eng_alt60(void)
{
    /* (by palette, the master's room being 600 bytes: a hash of each background palette for the last two pictures; a
       palette alternating gets one of two slots that keep both its phases' values, and shows their mean) */
    static uint32_t h1[16], h2[16], f1, f2, sh[2][2]; static uint8_t altp[16]; static int8_t sp[2] = { -1, -1 };
    static uint16_t sv[2][2][16];
    if (!gm_steady) return;
    const uint32_t now = ENG_R(ENG_W6, 0x20E08);
    const int near = now - f1 <= 2 && f1 - f2 <= 2 && now != f1;
    for (int p = 0; p < 16; p++) {
        uint16_t *c = eng_v.color + 16 * p; uint32_t h = 2166136261u;
        for (int i = 1; i < 16; i++) h = (h ^ (c[i] & 0x1FF)) * 16777619u;
        if (near && h == h2[p] && h != h1[p]) altp[p] = 6;
        else if (h != h1[p] && h != h2[p]) altp[p] = 0;
        else if (altp[p] && h == h1[p]) altp[p]--;
        h2[p] = h1[p]; h1[p] = h;
        if (!altp[p]) { for (int s = 0; s < 2; s++) if (sp[s] == p) sp[s] = -1; continue; }
        int s = sp[0] == p ? 0 : sp[1] == p ? 1 : sp[0] < 0 ? 0 : sp[1] < 0 ? 1 : -1;
        if (s < 0) continue;
        if (sp[s] != p) { sp[s] = (int8_t)p; sh[s][0] = sh[s][1] = 0; }
        const int j = sh[s][0] == h ? 0 : sh[s][1] == h ? 1 : sh[s][0] == 0 ? 0 : 1;
        sh[s][j] = h; for (int i = 1; i < 16; i++) sv[s][j][i] = c[i] & 0x1FF;
        if (!sh[s][j ^ 1]) continue;
        for (int i = 1; i < 16; i++) {
            const unsigned x = sv[s][0][i], y = sv[s][1][i];
            const unsigned g = ((x >> 6 & 7) + (y >> 6 & 7) + 1) >> 1, r = ((x >> 3 & 7) + (y >> 3 & 7) + 1) >> 1, b = ((x & 7) + (y & 7) + 1) >> 1;
            c[i] = (uint16_t)((c[i] & ~0x1FFu) | g << 6 | r << 3 | b);
        }
    }
    f2 = f1; f1 = now;
}
#define BGF_MAX 64
__attribute__((section(".rodata.sap_steady"), noinline)) static void eng_bgflash(void)
{
    static uint16_t keep[16][16]; static uint32_t since[16]; static uint16_t have;
    if (gm_flash) { have = 0; return; }
    {   /* the backdrop (colour 0) $1FC for a frame as a bomb goes off and as it ends (the PC machine: 143 times in playL,
           each a single frame, 160 frames apart; ares v43a: a whole picture pale yellow over stage 5's space) - kept as it was */
        static uint16_t c0; static uint32_t c0_since = 0xFFFFFFFFu; static uint8_t c0_have;
        if ((eng_v.color[0] & 0x1FF) == 0x1FC && c0_have) {
            const uint32_t now = ENG_R(ENG_W6, 0x20E08);
            if (c0_since == 0xFFFFFFFFu) c0_since = now;
            if (now - c0_since <= 8) eng_v.color[0] = c0; else c0_have = 0;
        } else if ((eng_v.color[0] & 0x1FF) != 0x1FC) { c0 = eng_v.color[0]; c0_have = 1; c0_since = 0xFFFFFFFFu; }
    }
    unsigned one = 0;
    for (int p = 0; p < 16; p++) {
        const uint16_t *c = eng_v.color + 16 * p; const unsigned c1 = c[1] & 0x1FF; int u = c1 == 0x1FF || c1 == 0x038;
        for (int i = 2; i < 16 && u; i++) u = (c[i] & 0x1FF) == c1;
        if (u) one |= 1u << p;
    }
    if (one & (one - 1)) { have = 0; return; }                /* (two or more: a fade, not a hit) */
    const uint32_t now = one ? ENG_R(ENG_W6, 0x20E08) : 0;
    for (int p = 0; p < 16; p++) {
        uint16_t *c = eng_v.color + 16 * p;
        if (one >> p & 1) {
            if (!(have >> p & 1)) continue;
            if (since[p] == 0xFFFFFFFFu) since[p] = now;
            if (now - since[p] > BGF_MAX) { have &= (uint16_t)~(1u << p); continue; }
            for (int i = 1; i < 16; i++) c[i] = keep[p][i];
        } else {
            for (int i = 1; i < 16; i++) keep[p][i] = c[i];
            have |= (uint16_t)(1u << p); since[p] = 0xFFFFFFFFu;
        }
    }
}
/* docs/85 (the owner, v19: "The Main title also looks great except for a white flash. If that's part of the design
   then please remove it"): it is the game's - before the title (START / CONFIG) it fades every colour to white and
   holds it (Mednafen, recording playL: frames 6,516-6,576, colour 0 grey $049 -> $1FF, 33-262 colours white), and the
   new screen's first pictures take longer on the 32X, so the white stayed ~1.2 s. Such a picture (colour 0 a grey,
   not black, and 8 colours or more white: the fade's first step, 6,513, has 16) is shown black. No other picture in the
   recording's 75,000 frames (every 15th) is one:
   colour 0 is otherwise black, a dark blue ($001 / $002 / $010 / $082) or, for a frame at a time, $1FC (a flash in
   play, not grey); the one other white backdrop (frames 4,545-4,575) has 4 white colours */
static void eng_nowhite(void)
{
    const unsigned c0 = eng_v.color[0] & 0x1FF;
    if (!c0 || (c0 & 7) != (c0 >> 3 & 7) || (c0 & 7) != (c0 >> 6 & 7)) return;
    int nw = 0;
    for (int i = 0; i < 512; i++) nw += (eng_v.color[i] & 0x1FF) == 0x1FF;
    if (nw < 8) return;
    for (int i = 0; i < 512; i++) eng_v.color[i] = 0;
}
#ifdef SAP_QUIET
/* docs/82: the game rewrites the intro's ship (about 100 tile blocks, then the map) just after each frame begins, and
   is idle the rest of the frame. A picture read while it writes has two poses mixed - on the console a picture's reads
   begin anywhere in a frame (in ares, slowed to the console's pace: 7.9 % of pixels off; read at once after each
   frame's end: none). Here: wait for the next frame to begin, then for the stamps to stand still (the game's writes for
   that frame done), and read then */
static uint32_t eng_quiet(uint32_t g)
{
    const uint32_t sb = ENG_W6 + 0x20000;
    for (uint32_t n = 0; n < 400000u && ENG_R(ENG_W6, 0x20E08) == g; n++) { }
    g = ENG_R(ENG_W6, 0x20E08);
    uint32_t h0 = 0;
    for (int still = 0, n = 0; still < 2 && n < 64; n++) {
        uint32_t h = 2166136261u;
        for (int k = 0; k < 512; k++) h = (h ^ ENG_R(sb, 2 * k)) * 16777619u;
        still = h == h0 ? still + 1 : 0; h0 = h;
        if (ENG_R(ENG_W6, 0x20E08) != g) { g = ENG_R(ENG_W6, 0x20E08); still = 0; }
    }
    return g;
}
#endif
static int eng_still(void)                                    /* every stamp as the copy has it? */
{
    const uint32_t sb = ENG_W6 + 0x20000;
    for (int k = 0; k < 512; k++) { const uint16_t s = ENG_R(sb, 2 * k); if (s != eng_stamp[k] && (uint16_t)(s ^ 0x8000) != eng_stamp[k]) return 0; }
    return 1;
}
static void eng_picture(uint32_t done)
{
    int uw = 0;
    /* docs/106: the engine goes on while this runs - a block written in the frame under way (its stamp past done, the
       last whole frame) may be written again in it, under the same stamp: so its copy isn't kept as that stamp's (it is
       copied again at the next picture), and its tag is one the stamp's own never is */
    const uint32_t sb = ENG_W6 + 0x20000;
    for (int k = 0; k < 512; k++) {
        const uint16_t s = ENG_R(sb, 2 * k);
        if (s == eng_stamp[k]) continue;
        const int under_way = (int16_t)(s - (uint16_t)done) > 0;
        uw += under_way;
        eng_stamp[k] = under_way ? (uint16_t)(s ^ 0x8000) : s;
        eng_blk_read(k, eng_v.vram + 64 * k);
        const uint16_t tag = (uint16_t)(VSRC_CODE | ((under_way ? s + 0x4000 : s) & 0x7FFF));
        for (int u = 0; u < 4; u++) rt_marks.v[(4 * k + u) & 2047] = tag;   /* (a cell, 4 units of 16 words) */
    }
#ifdef SAP_V10PIC
    if (uw && !ENG_SPR_ON(ENG_R(ENG_W6, 0x20E06))) eng_sync = 60;        /* (docs/75, back in docs/81: pictures with no sprites - the intro) */
#else
    (void)uw;
#endif
    for (int i = 0; i < 512; i++) eng_v.color[i] = ENG_R(ENG_W6, 0x20800 + 2 * i);
    eng_v.BXR = ENG_R(ENG_W6, 0x20E00); eng_v.BYR = ENG_R(ENG_W6, 0x20E02); eng_v.MWR = ENG_R(ENG_W6, 0x20E04);
    eng_v.t.CR = ENG_R(ENG_W6, 0x20E06);
    /* docs/109: the sprites off (CR bit 6: the game's blank screens) - none drawn. (The background off has no such
       way: the Genesis' display off keeps its blank flag up, and the 68000's list waits for it to fall) */
    if (ENG_SPR_ON(eng_v.t.CR)) for (int i = 0; i < 256; i++) eng_v.sat[i] = ENG_R(ENG_W6, 0x20C00 + 2 * i);
    else for (int i = 0; i < 256; i++) eng_v.sat[i] = 0;
    eng_steady_merge(); eng_noflash(); eng_alt60(); eng_bgflash(); eng_nowhite();
    spr_prio();
}
/* docs/50: the console showed blocks of the picture wrong and staying wrong (the intro's planet): a block is copied
   only when its stamp changes, so one wrong read of the cart's window keeps it wrong. Each picture ENG_VFY blocks in
   turn are read again; one that differs from the copy (its stamp unchanged) is read a third time, and if the two new
   reads agree it is taken and its units given a new tag (the drawing's caches convert it again) */
#ifndef ENG_VFY
#define ENG_VFY 8
#endif
static uint16_t vfy_tag = 0x6000, vfy_r1[64];
__attribute__((section(".rodata.sap_steady"), noinline)) static void eng_vfy1(int k)
{
    const uint32_t sb = ENG_W6 + 0x20000;
    if (ENG_R(sb, 2 * k) != eng_stamp[k]) return;             /* (a change under way: the copy's own path takes it) */
    const volatile uint16_t *src = (const volatile uint16_t *)(ENG_W6 + 128u * k);
    uint16_t *d = eng_v.vram + 64 * k; int diff = 0;
    for (int i = 0; i < 64; i++) { vfy_r1[i] = src[i]; diff |= vfy_r1[i] != d[i]; }
    if (!diff) return;
    for (int i = 0; i < 64; i++) if (src[i] != vfy_r1[i]) return;
    if (ENG_R(sb, 2 * k) != eng_stamp[k]) return;
    for (int i = 0; i < 64; i++) d[i] = vfy_r1[i];
    vfy_tag = (uint16_t)(vfy_tag + 1);
    const uint16_t tag = (uint16_t)(VSRC_CODE | (vfy_tag & 0x7FFF));
    for (int u = 0; u < 4; u++) rt_marks.v[(4 * k + u) & 2047] = tag;
    eng_fixn++;
}
/* docs/95 (the owner's v27 videos, stage 3's boss: strips of the forest across the road, a row of cells high, from
   mid-screen to the edge, for 1.5-2 s, then right - not in the original, not in ares): the stage's map is 128 cells
   wide (MWR $20), a row two blocks of 64 words; a strip is one block of a row - a block's copy gone stale, mended when
   eng_verify's round of the 512 blocks reached it (8 a picture: 2.5 s a round - the strips' time). The map's own
   blocks now have a round of their own, ENG_VFY_BAT a picture: 64 blocks in 5 pictures, a fifth of a second */
#ifndef ENG_VFY_BAT
#define ENG_VFY_BAT 12
#endif
__attribute__((section(".rodata.sap_steady"), noinline)) static void eng_verify(void)
{
    static int vk, vb;
    for (int n = 0; n < ENG_VFY; n++) { eng_vfy1(vk); vk = (vk + 1) & 511; }
    static const uint8_t wsh[4] = { 5, 6, 7, 7 };
    const int nb = 1 << (wsh[eng_v.MWR >> 4 & 3] + (eng_v.MWR & 0x40 ? 6 : 5) - 6);
    for (int n = 0; n < ENG_VFY_BAT; n++) { if (vb >= nb) vb = 0; eng_vfy1(vb++); }
}
/* docs/103: the CD audio - the engine's drive plays a track (register words 3-4: playing, the play's mode, its start
   sector); the Sega CD plays the disc's own copy of it (tools/eng_music.py: the game's track n is disc track n, its 1 is
   2), once or repeating as the play's mode says, by command 45; command 54 when the engine's stops. The tracks from the
   load port's image (still in the cart's resident slot: FwState word 16 + 4n, track n's first sector) */
/* docs/105: the scroll a line - the window's line table (+ 0x21000: each display line's background X, + 0x21200: its
   Y, as the engine's VDC took them): X into the H scroll table a line (rt_bg2.c BG2_LINES), Y's bands - where Y minus
   the line changes - into command 78's list (VSPLIT: the Genesis H interrupt changes V there), sent when they change */
static uint16_t eng_lines[224 * 2];
static uint32_t eng_vs[16]; static int eng_nvs = -1;          /* (the bands as sent: line << 20 | V A << 10 | V B) */
static uint32_t eng_vw[16]; static int eng_vwn;               /* (docs/67: the bands this picture wants: eng_bands_send) */
static int eng_hud(void)                                      /* (docs/121: a split at line 184 or below - a stage's score bar) */
{
    for (int i = 0; i < eng_vwn; i++) if ((eng_vw[i] >> 20) >= 184u) return 1;
    return 0;
}
static uint32_t eng_vs_sent;
#ifdef BG2_X32
/* docs/60: under the sprites (rt_spr.c's SPR_UNDER, between its clearing and its drawing) - the cells of the
   background's palettes the 32X shows. Each picture: the squares this buffer's last drawing of them is in are
   cleared (16 lines of 16 or 32 pixels at a time), this picture's cells drawn (bgx.c), and the squares of both marked
   changed - the sprites over them are drawn again, on top. */
static uint16_t bgx_sq[2][14];
uint32_t bgx_cells;                                           /* (the cells of the last picture: for the log) */
uint32_t split_used;                                          /* (docs/119: pictures whose cells the two SH2s shared) */
#ifdef SAP_SPLITSTAT
uint32_t split_n, split_idle, split_cells;                    /* (docs/119: is the secondary free when the cells start?) */
#endif
void spr_under(const V32 *v, int buf, const SprBuf *b, uint16_t *dirty)
{
    uint16_t *sq = bgx_sq[buf & 1];
#ifdef SAP_CELLSTAT
    { extern int bgx_stat_buf; extern uint16_t bgx_stat_dirty[14]; extern uint32_t bgx_stat[10];
      bgx_stat_buf = buf & 1; for (int r = 0; r < 14; r++) { bgx_stat_dirty[r] = dirty[r];
      for (unsigned k = sq[r]; k; k &= k - 1) bgx_stat[6]++; } }
#endif
    for (int r = 0; r < 14; r++) { const unsigned m = sq[r]; if (!m) continue;
        dirty[r] |= (uint16_t)m; sq[r] = 0;
        uint8_t *row = b->nrm + 16 * r * SPR_LINE;
        unsigned k = m;                                        /* (Sapphire docs/104: shifted by one - no library calls) */
        for (int c = 0; c < 16; c++, k >>= 1) if (k & 1) {
            if (c < 15 && (k & 2)) { spr_clear(row + 16 * c, 16, 16); c++; k >>= 1; }
            else spr_clear(row + 16 * c, 8, 16); }
    }
#ifdef SAP_TRACE
    { extern void sap_trace(uint32_t, uint32_t); sap_trace(12, 0); }
#endif
#ifdef SAP_SPLITSTAT
    { extern uint32_t split_n, split_idle, split_cells; split_n++; if (SEC_DONE == SEC_JOB) { split_idle++; } }
#endif
    if (!bgx_set || !(v->t.CR & 0x80)) { bgx_cells = 0; return; }
#ifdef BGX_SPLIT
    if (SEC_DONE == SEC_JOB) {                                /* (docs/119: the secondary free - it draws the lower part) */
        static uint32_t n; static int mid = 112;
        SPL.vram = v->vram; SPL.lines = eng_lines; SPL.dst = b->ovl; SPL.mwr = v->MWR; SPL.set = bgx_set; SPL.y0 = (uint32_t)mid;
        for (int i = 0; i < 16; i++) SPL.base[i] = bgx_base[i];
        SPL.req = ++n;
        bgx_cells = (uint32_t)bgx_draw(v->vram, v->MWR, eng_lines, bgx_set, bgx_base, b->ovl, sq, 0, mid);
        int waited = 0, k = 0;
        while (SPL.done != n && k < 3000000) { waited = 1; k++; }
        if (SPL.done != n) bgx_cells += (uint32_t)bgx_draw(v->vram, v->MWR, eng_lines, bgx_set, bgx_base, b->ovl, sq, mid, 224);
        else { for (int r = 0; r < 14; r++) sq[r] |= SPL.sq[r]; bgx_cells += SPL.cells; }
        mid += waited ? 8 : -8; if (mid < 48) mid = 48; else if (mid > 200) mid = 200;
        split_used++;
    } else
#endif
    TM(tm_cells, bgx_cells = (uint32_t)bgx_draw(v->vram, v->MWR, eng_lines, bgx_set, bgx_base, b->ovl, sq));
#ifdef SAP_TRACE
    { extern void sap_trace(uint32_t, uint32_t); sap_trace(13, bgx_cells); }
#endif
    for (int r = 0; r < 14; r++) dirty[r] |= sq[r];
}
/* docs/60: after the sprites - a sprite behind the background (its palette shown through, spr_thr) that lies over
   cells the 32X draws: the cells' pixels back over it, in its box (bgx.c bgx_over) */
static void bgx_after(const V32 *v, int buf)
{
    if (!bgx_set || !spr_thr || !(v->t.CR & 0x80)) return;
    for (int i = 0; i < 64; i++) {
        const uint16_t *s = v->sat + 4 * i; const unsigned at = s[3];
        if ((at & 0x80) || !(spr_thr >> (at & 15) & 1)) continue;
        const int sy = (s[0] & 0x3FF) - 64, sx = (s[1] & 0x3FF) - 32;
        const int w = at & 0x100 ? 32 : 16, hc = (int)(at >> 12) & 3, h = hc == 0 ? 16 : hc == 1 ? 32 : 64;
        const int x0 = sx < 0 ? 0 : sx, y0 = sy < 0 ? 0 : sy, x1 = sx + w > 256 ? 256 : sx + w, y1 = sy + h > 224 ? 224 : sy + h;
        if (x0 >= x1 || y0 >= y1) continue;
        {   /* (docs/61: only a sprite whose box touches a square this buffer's cells are in - most pictures of stages
               1, 3, 6 and 7 have sprites behind the background, few of them over such cells) */
            const uint16_t *sq = bgx_sq[buf & 1]; unsigned hit = 0;
            const unsigned m = (0xFFFFu >> (15 - ((x1 - 1) >> 4))) & (0xFFFFu << (x0 >> 4));
            for (int r = y0 >> 4; r <= (y1 - 1) >> 4; r++) hit |= sq[r] & m;
            if (!hit) continue;
        }
        bgx_over(v->vram, v->MWR, eng_lines, bgx_set, bgx_base, spr_buf[buf & 1].nrm, spr_thr, x0, y0, x1, y1);
    }
}
#endif
static void eng_scroll_bands(void);
static void eng_scroll(void)
{
    for (int l = 0; l < 224; l++) { eng_lines[2 * l] = ENG_R(ENG_W6, 0x21000 + 2 * l); eng_lines[2 * l + 1] = ENG_R(ENG_W6, 0x21200 + 2 * l); }
    eng_scroll_bands();
}
#ifdef SPR_YLIM
extern int spr_ylim, spr_ytop, spr_nrng;
#define SPR_NRNG 8
extern int16_t spr_rng[SPR_NRNG][2];
/* docs/67: where the game's status bar starts - sprites are off from there. Its band shows BAT row 234 (Y 234; 235 when
   the screen shakes) from line 192 down; the game turns sprites off at its split (CR $8C): over the recording (sapm_pc
   SPLIT_LOG, 75,000 frames) 61,695 + 386 frames turn them off at line 203 with Y 234 / 235 there and nowhere else, but
   a 600-frame curtain before stage 4 and 13 single frames */
static int spr_hud_line(void)
{
    for (int l = 192; l < 224; l++) {
        const unsigned y = eng_lines[2 * l + 1] & 0x1FF;
        if ((y == 234 || y == 235) && ((eng_lines[2 * l + 1] - l) & 0x1FF) != ((eng_lines[2 * l - 1] - (l - 1)) & 0x1FF)) return l;
    }
    return 224;
}
#endif
static void eng_scroll_bands(void)
{
#ifdef SPR_YLIM
    {   /* docs/69: core step 5 marks each line the game has sprites off on (CR bit 6 clear as the line starts) with the
           line table's Y bit 15: the ranges sprites show on, taken from it (and the bit cleared for every other use).
           An older core marks none: then 0 to the status bar's split (docs/67's spr_hud_line) */
        int16_t rg[SPR_NRNG][2]; int n = 0, any = 0, on = 0;
        for (int l = 0; l < 224; l++) {
            const int off = (eng_lines[2 * l + 1] & 0x8000) != 0; eng_lines[2 * l + 1] &= 0x7FFF;
            any |= off;
            if (!off && !on) { if (n < SPR_NRNG) { rg[n][0] = (int16_t)l; rg[n][1] = 224; n++; } on = 1; }
            else if (off && on) { rg[n - 1][1] = (int16_t)l; on = 0; }
        }
#ifndef SAP_LNMARK
        any = 0;       /* docs/73: the core's line marks are not used - on the console (fit 6) the intro's ship came apart in
                          strips, screens flickered and old sprites stayed (v5-v7); ares and the PC machine showed none of
                          it. Back to docs/67's cut at the status bar; LNMARK=1 builds with the marks */
#endif
        if (!any) { n = 1; rg[0][0] = 0; rg[0][1] = (int16_t)spr_hud_line(); }
        if (!n) { n = 1; rg[0][0] = rg[0][1] = 0; }      /* (none: sprites nowhere) */
        int same = n == spr_nrng;
        for (int i = 0; i < n && same; i++) same = rg[i][0] == spr_rng[i][0] && rg[i][1] == spr_rng[i][1];
        if (!same) {                                  /* (a change: both buffers drawn again whole - the old boxes outside the
                                                         ranges are not cleared by the sprite drawing) */
            for (int i = 0; i < n; i++) { spr_rng[i][0] = rg[i][0]; spr_rng[i][1] = rg[i][1]; }
            spr_nrng = n; spr_ytop = rg[0][0]; spr_ylim = rg[n - 1][1]; gm_wipe_n = 2;
        }
    }
#endif
#ifndef BG2_DRAW
    return;                                                   /* (v05, docs/128: no Genesis plane, no V splits - and no
                                                                 command 78 in a stack built without VSPLIT: unanswered,
                                                                 it held COMM0 and eng_pad never read the pad) */
#endif
    /* docs/67: V modulo the map's height (the plane is the map's size, BG2_MAPSIZE; the line table's Y has 9 bits): a
       playfield whose Y passes 511 within the picture is one band, not two (Sapphire: a false band at line 201 in
       most pictures of a stage, a command each) */
    const unsigned hm = (eng_v.MWR & 0x40) ? 0x1FF : 0xFF;
    int n = 0; unsigned last = 0xFFFF;
    for (int l = 0; l < 224; l++) {
        const unsigned v = (unsigned)(eng_lines[2 * l + 1] - l) & hm;
        if (v != last) {                                      /* Sapphire docs/125: past 16 bands the last place is the picture's
                                                                 last band - the status bar's: stage 1's ceiling (a band
                                                                 a line or two, 16-30 of them) left the bar out for 2.5 s,
                                                                 its lines at the ceiling's last V. The bands between the
                                                                 15th and the last keep the 15th's V */
            if (n < 16) eng_vw[n++] = (uint32_t)l << 20 | v << 10 | v;
            else eng_vw[15] = (uint32_t)l << 20 | v << 10 | v;
            last = v;
        }
    }
    /* docs/89: the playfield's V passing the status bar's (both $01F in stage 1) made one band for a picture or two:
       the splits were turned off, then on again - the top put back late, the first lines at the old V. The splits now
       stay on through such pictures (the last lines, this V in each), up to 60 pictures in a row */
    static int one_n;
    if (n == 1 && eng_nvs >= 2 && one_n < 60) {
        const uint32_t v = eng_vw[0] & 0x3FFu;
        for (int i = 0; i < eng_nvs; i++) eng_vw[i] = (eng_vs[i] & 0xFFF00000u) | v << 10 | v;
        n = eng_nvs; one_n++;
    } else if (n != 1) one_n = 0;
    if (n == 1) n = 0;                                        /* (one band: the kept part's V alone, no splits) */
    eng_vwn = n;
#ifdef BG2_MORE
    bg2_run_max = n ? GOT_RUN_MAX : 0xFFF;                              /* (docs/57: a picture with V splits - the list in runs of 8 words, so the
                                                                 68000 lets the splits' H interrupt in within a line) */
#endif
}
/* docs/67: the bands as command 78 has them - sent from draw_hook once the picture before is shown (VSSWAP: a list
   committed while the splits run is shown at the next swap of command 79, so the bands of picture N must come after
   N - 1's swap; sent before it, as they were, they went out with N - 1's picture, a scroll step early). Of the two
   lists the stack keeps, an entry goes into the one not shown, and each commit makes that the one shown at the next
   swap: so only the entries that list does not have already are sent (in play the playfield's V alone, entry 0) */
static uint32_t eng_vsl[2][16]; static int eng_vsc;           /* (what each list holds - 0xFFFFFFFF not known; the one the entries go to) */
static void eng_bands_send(void)
{
#ifdef BG2_DRAW
    const int n = eng_vwn;
    int same = n == eng_nvs;
    for (int i = 0; same && i < n; i++) same = eng_vw[i] == eng_vs[i];
    if (same) return;
    static int init; if (!init) { init = 1; for (int k = 0; k < 2; k++) for (int i = 0; i < 16; i++) eng_vsl[k][i] = 0xFFFFFFFFu; }
#ifdef SEC_TIMES
    uint32_t tb = wdt_now();                                  /* (docs/67: [10] the wait for COMM0, [11] the commands, [12] their count) */
#endif
    cdr_busy = 1;
    for (int k = 0; k < 4000000 && MARS_SYS_COMM0 != 0; k++) { LT_POLL(); }
#ifdef SEC_TIMES
    SEC_T(10, tb);
#endif
    int sent = 0;
    for (int i = 0; i < n; i++) {
        if (eng_vsl[eng_vsc][i] == eng_vw[i]) continue;
        MARS_SYS_COMM2 = (uint16_t)i; COMM8_32 = eng_vw[i]; cd_cmd(78); eng_vsl[eng_vsc][i] = eng_vw[i]; sent++;
    }
    MARS_SYS_COMM2 = (uint16_t)(0x8000 | n); cd_cmd(78);
    cdr_busy = 0;
    if (n) eng_vsc ^= 1;
    else for (int k = 0; k < 2; k++) for (int i = 0; i < 16; i++) eng_vsl[k][i] = 0xFFFFFFFFu;   /* (off: what follows not known) */
#ifdef SEC_TIMES
    SEC_T(11, tb); sec_t[12] += (uint32_t)sent + 1;
#endif
    for (int i = 0; i < n; i++) eng_vs[i] = eng_vw[i];
    eng_nvs = n; eng_vs_sent++;
#endif
}
#ifdef SAP_LISTVS
/* docs/103: the same splits, at the end of the picture's own command 79 list (the stack's op 0x5nnn, LISTVS: command
   78's triples, run by fb_list as the commands would be) in place of two command 78 round trips after each swap - the
   ~7 ms a picture the master spent on them was on the path that decides whether a picture shows after two blanks or
   three. The commit is the last triple; with VSSWAP it is taken at this list's own swap. Returns the words written at
   d (0: the splits as last sent - nothing) */
static int eng_bands_list(volatile uint16_t *d)
{
#ifdef BG2_DRAW
    const int n = eng_vwn;
    int same = n == eng_nvs;
    for (int i = 0; same && i < n; i++) same = eng_vw[i] == eng_vs[i];
    if (same) return 0;
    static int init; if (!init) { init = 1; for (int k = 0; k < 2; k++) for (int i = 0; i < 16; i++) eng_vsl[k][i] = 0xFFFFFFFFu; }
    int w = 1;
    for (int i = 0; i < n; i++) {
        if (eng_vsl[eng_vsc][i] == eng_vw[i]) continue;
        d[w++] = (uint16_t)i; d[w++] = (uint16_t)(eng_vw[i] >> 16); d[w++] = (uint16_t)eng_vw[i]; eng_vsl[eng_vsc][i] = eng_vw[i];
    }
    d[w++] = (uint16_t)(0x8000 | n); d[w++] = 0; d[w++] = 0;
    d[0] = (uint16_t)(0x5000 | (w - 1));
    if (n) eng_vsc ^= 1;
    else for (int k = 0; k < 2; k++) for (int i = 0; i < 16; i++) eng_vsl[k][i] = 0xFFFFFFFFu;
    for (int i = 0; i < n; i++) eng_vs[i] = eng_vw[i];
    eng_nvs = n; eng_vs_sent++;
    return w;
#else
    (void)d; return 0;
#endif
}
#endif
/* docs/122: the next picture read during the master's wait for the secondary (draw_hook) - into staging, not eng_v,
   which the secondary is reading: the changed blocks (up to ENG_STK; the rest read the old way after), the colours,
   the sprite table, the registers and the line table, of the newest whole frame the engine has then. Applied to eng_v
   (SDRAM to SDRAM) once the secondary is done: the cart reads off the secondary's idle time */
#define ENG_STK 40
static struct {
    uint32_t f; int ok, nb, more;
    uint16_t blk[ENG_STK], st[ENG_STK], data[ENG_STK][64];
    uint16_t color[512], sat[256], r[4], lines[224 * 2];
} eng_stg;
static uint32_t eng_stg_used, eng_stg_more;
/* (docs/123: returns 1 the staging filled, 0 nothing to read yet - no newer frame, or an odd one with STEADY BLINK -,
   -1 read and thrown away: draw_hook asks again while it waits for the secondary) */
static int eng_prefetch(void)
{
    eng_stg.ok = 0;
#ifdef SAP_V10PIC
    if (eng_sync) return 0;
#endif
#ifdef SAP_QUIET
    if (!ENG_SPR_ON(ENG_R(ENG_W6, 0x20E06))) return 0;        /* (docs/82: such pictures read when the game is idle) */
#endif
    const uint32_t f = ENG_R(ENG_W6, 0x20E08);
    if (f == eng_last) return 0;                              /* (no newer frame yet) */
    if (gm_steady && sap_in && (f & 1)) { eng_odd_grab(f); return 0; }   /* (docs/91: STEADY BLINK - even frames, in play) */
    eng_stg.r[0] = ENG_R(ENG_W6, 0x20E00); eng_stg.r[1] = ENG_R(ENG_W6, 0x20E02); eng_stg.r[2] = ENG_R(ENG_W6, 0x20E04);
    eng_stg.r[3] = ENG_R(ENG_W6, 0x20E06);
    for (int l = 0; l < 224; l++) { eng_stg.lines[2 * l] = ENG_R(ENG_W6, 0x21000 + 2 * l); eng_stg.lines[2 * l + 1] = ENG_R(ENG_W6, 0x21200 + 2 * l); }
    if (ENG_R(ENG_W6, 0x20E08) != f) return -1;               /* (the frame ended meanwhile: the snapshot not one frame's) */
    const uint32_t sb = ENG_W6 + 0x20000; int nb = 0, more = 0;
    for (int k = 0; k < 512; k++) {
        const uint16_t s = ENG_R(sb, 2 * k);
        if (s == eng_stamp[k]) continue;
        if (nb == ENG_STK) { more = 1; break; }
        eng_stg.blk[nb] = (uint16_t)k; eng_stg.st[nb] = s;
        eng_blk_read(k, eng_stg.data[nb]);
        nb++;
#ifdef SAP_V10PIC
        if ((int16_t)(s - (uint16_t)f) > 0 && !ENG_SPR_ON(eng_stg.r[3])) { eng_sync = 60; return 0; }
#endif
    }
    for (int i = 0; i < 512; i++) eng_stg.color[i] = ENG_R(ENG_W6, 0x20800 + 2 * i);
    if (ENG_SPR_ON(eng_stg.r[3])) for (int i = 0; i < 256; i++) eng_stg.sat[i] = ENG_R(ENG_W6, 0x20C00 + 2 * i);
    {   /* docs/76: the stamps again - one that moved since: the game wrote while this was read, the staging not used */
        int n = 0;
        for (int k = 0; k < 512; k++) {
            const uint16_t s = ENG_R(sb, 2 * k);
            if (n < nb && eng_stg.blk[n] == k) { if (s != eng_stg.st[n]) { eng_mix++; return -1; } n++; }
            else if (s != eng_stamp[k] && !more) { eng_mix++; return -1; }
        }
    }
    eng_stg.f = f; eng_stg.nb = nb; eng_stg.more = more; eng_stg.ok = 1;
    return 1;
}
static void eng_apply(void)                                   /* (eng_picture and eng_scroll, from the staging) */
{
    const uint32_t done = eng_stg.f;
    for (int n = 0; n < eng_stg.nb; n++) {
        const int k = eng_stg.blk[n]; const uint16_t s = eng_stg.st[n];
        const int under_way = (int16_t)(s - (uint16_t)done) > 0;
        eng_stamp[k] = under_way ? (uint16_t)(s ^ 0x8000) : s;
        uint32_t *d = (uint32_t *)(eng_v.vram + 64 * k); const uint32_t *q = (const uint32_t *)eng_stg.data[n];
        for (int i = 0; i < 32; i++) d[i] = q[i];
        const uint16_t tag = (uint16_t)(VSRC_CODE | ((under_way ? s + 0x4000 : s) & 0x7FFF));
        for (int u = 0; u < 4; u++) rt_marks.v[(4 * k + u) & 2047] = tag;
    }
    if (eng_stg.more) {                                       /* (more blocks than the staging: the rest the old way) */
        eng_stg_more++;
        const uint32_t sb = ENG_W6 + 0x20000;
        for (int k = 0; k < 512; k++) {
            const uint16_t s = ENG_R(sb, 2 * k);
            if (s == eng_stamp[k]) continue;
            const int under_way = (int16_t)(s - (uint16_t)done) > 0;
            eng_stamp[k] = under_way ? (uint16_t)(s ^ 0x8000) : s;
            eng_blk_read(k, eng_v.vram + 64 * k);
            const uint16_t tag = (uint16_t)(VSRC_CODE | ((under_way ? s + 0x4000 : s) & 0x7FFF));
            for (int u = 0; u < 4; u++) rt_marks.v[(4 * k + u) & 2047] = tag;
        }
    }
    for (int i = 0; i < 512; i++) eng_v.color[i] = eng_stg.color[i];
    eng_v.BXR = eng_stg.r[0]; eng_v.BYR = eng_stg.r[1]; eng_v.MWR = eng_stg.r[2]; eng_v.t.CR = eng_stg.r[3];
    if (ENG_SPR_ON(eng_v.t.CR)) for (int i = 0; i < 256; i++) eng_v.sat[i] = eng_stg.sat[i];
    else for (int i = 0; i < 256; i++) eng_v.sat[i] = 0;
    eng_steady_merge(); eng_noflash(); eng_alt60(); eng_bgflash(); eng_nowhite();
    spr_prio();
    for (int i = 0; i < 224 * 2; i++) eng_lines[i] = eng_stg.lines[i];
    eng_scroll_bands();
    eng_stg.ok = 0; eng_stg_used++;
}
static int eng_track_of(uint32_t lba)
{
    const volatile uint32_t *w = (const volatile uint32_t *)(CART_BASE + 0x080000u);
    const int first = (int)w[12], last = (int)w[13]; int t = 0;
    for (int n = first; n <= last; n++) if (w[16 + 4 * n] <= lba) t = n;
    return t;
}
#ifdef SAP_MDP
/* docs/113: MD+ - the EverDrive's player (krikzz's mdp.sv) takes the game's play / stop from the SD card's
   Sapphire_EDCD.cue. Command 105 (BootCamp mdplus/merge_mdp.py): the 68000 writes 0xCD54, 0, the command at cart
   0x03F7FA, RV = 1 - so the secondary parked (ed_cmd). The first command (a stop) is the test: "RATE" at 0x03F7F6 once
   it is open = MD+ (eng_mdp 1), anything else = the drive's 45 / 54 as before (0). A command waits (up to 3 blanks)
   while MD+ still works on the one before (0x03F7FE not 0). eng_mdp_n: commands sent; shown on STATUS? (not yet) */
int eng_mdp = -1; uint32_t eng_mdp_n;
static void eng_mdp_send(uint16_t c)
{
    if (eng_mdp == 1) { volatile uint16_t *st = (volatile uint16_t *)0x2203F7FEu; const uint32_t t = gTicks;
        while (*st && gTicks - t < 3) { } }
    MARS_SYS_COMM2 = c; COMM12_16 = 0xFFFF;
    if (!ed_cmd(105)) { eng_cdfail++; eng_cdlast = 0x6900; return; }
    eng_mdp_n++;
    if (eng_mdp < 0) { volatile uint16_t *r = (volatile uint16_t *)0x2203F7F6u; eng_mdp = r[0] == 0x5241 && r[1] == 0x5445; }
}
#endif
static void eng_audio(void)
{
    const uint32_t w3 = ENG_R(ENG_W7, 0x40006), w4 = ENG_R(ENG_W7, 0x40008);
    uint32_t a = (w3 & 0x8000 ? 1u << 31 : 0) | (w3 >> 13 & 3) << 24 | (w3 & 0x1F) << 16 | w4;
    {   static uint32_t graw;                                 /* (docs/77: a play the game begins - not one going on) */
        if ((a >> 31) && a != graw) sap_brief_lba = 0;
        graw = a; }
    const int demo = !(a >> 31) && (sap_demo_lba || sap_brief_lba);   /* (docs/71: a demo's stage - its track, looped; docs/77) */
    if (demo) a = 1u << 31 | 3u << 24 | (sap_demo_lba ? sap_demo_lba : sap_brief_lba);
    if (a == eng_aud) return;
    if (a >> 31) eng_tlast = eng_track_of(a & 0x1FFFFF);       /* (docs/50: for GOT_AUTOSTART) */
#ifndef GOT_AUDIO
    eng_aud = a; return;                                      /* (GoT: the disc has no CD audio tracks yet) */
#endif
    eng_audio_seen++;
    const int was = eng_aud >> 31, now = a >> 31;
    eng_aud = a;
    cdr_busy = 1;
    for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { LT_POLL(); }
#ifdef SAP_MDP
    if (eng_mdp < 0) eng_mdp_send(0x1300);                    /* (docs/113: the test - a stop) */
    if (eng_mdp == 1) {
        if (now) { const int t = eng_track_of(a & 0x1FFFFF), disc = t == 1 ? 2 : t;
            if (disc >= 2) { eng_mdp_send((uint16_t)(((a >> 24 & 3) == 3 ? 0x1200 : 0x1100) | disc)); eng_plays++; eng_playing = 1;
#ifdef SAP_CDFADE
                mus_mdp_paused = 0; mus_sent = 0xFFFFFFFFu;   /* (docs/114: the menu's level, or 0 in a fade, for each track) */
                mus_level(eng_fade_sent && !demo ? 0 : MUS_FULL(), 0); cdr_busy = 1;
#endif
            } }
        else if (was && eng_playing) { eng_mdp_send(0x1300); eng_playing = 0;
#ifdef SAP_CDFADE
            mus_mdp_paused = 0;                               /* (a stop: no resume after it) */
#endif
        }
        cdr_busy = 0;
        return;
    }
#endif
    if (now) {
        const int t = eng_track_of(a & 0x1FFFFF), disc = t == 1 ? 2 : t;
        if (disc >= 2) { MARS_SYS_COMM2 = (uint16_t)(disc | ((a >> 24 & 3) == 3 ? 0 : 0x8000));
            if (!cd_cmd(45)) { cd_answer_reset(); eng_cdfail++; eng_cdlast = 0x4500; } eng_plays++; eng_playing = 1;
#ifdef SAP_CDFADE
            mus_sent = 0x400;                                 /* (docs/67: 45 starts the track at full volume - the menu's level or the
                                                                 game's fade-out put back; cdr_busy stays set through it) */
            mus_level(eng_fade_sent && !demo ? 0 : MUS_FULL(), 0); cdr_busy = 1;
#endif
        }
    } else if (was) { if (eng_playing && !cd_cmd(54)) { cd_answer_reset(); eng_cdfail++; eng_cdlast = 0x5400; } eng_playing = 0; }
    cdr_busy = 0;
}
#ifdef GOT_MENU
/* docs/58, the core's step 20: the engine put back into its reset and started again - the options menu's STAGE SELECT
   from inside a stage. The key 'GTRS' is the load port's word 0xFF, written as the start writes the table: through the
   frame buffer (the list's area, free once the picture's list has run - as pool_wb) and command 101, here 2 KB from the
   word itself (+ 0x413FC; what follows the word is past the port). Then the start read again. The core keeps its
   memories, its frame count and its sound log's pointer, so nothing of this program's copies is redone: the System
   Card's writes arrive as any picture's. */
static void eng_restart(uint32_t f)
{
    pal_wait(0x15);                                           /* (a swap asked for is shown first, as pool_wb) */
    cdr_busy = 1;                                             /* (pace_vbi sends nothing meanwhile) */
    bg2_take();                                               /* (a list or a commit under way: its end; the frame buffer) */
    for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { }
    volatile uint16_t *d = (volatile uint16_t *)(0x24000000u + BG2_LIST);
    d[0] = 0x4754; d[1] = 0x5253; for (int i = 2; i < 1024; i++) d[i] = 0;
    volatile uint8_t *fm = (volatile uint8_t *)0x20004000;
    *fm = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }          /* (the frame buffer to the 68000) */
    MARS_SYS_COMM2 = (uint16_t)(BG2_LIST >> 4); COMM8_32 = ENG_W7_CART + 0x413FCu; COMM12_16 = 0xFFFF;
    const int ok = ed_cmd(101) && COMM12_16 == 0;
    *fm = 0x80; while (!(MARS_SYS_INTMSK & 0x8000)) { }       /* (and back) */
    cdr_busy = 0;
    if (!ok) { gm_mac = 0; gm_banner = 0; gm_wipe_n = 2; return; }
    for (volatile int n = 0; n < 20000; n++) { }              /* (the reset held a moment) */
#ifdef GOT_SND
    SND_RST = 1;
#endif
    (void)ENG_R(ENG_W7, 0x40080);                             /* the start, again */
    gm_mgo(21, f);
}
#endif
#ifdef DX_CONDIAG
/* docs/125: the console diagnostic (RTX=-DDX_CONDIAG) - each start step a line on the 32X screen, in both frame buffers
   (so the swaps don't lose it), and while no picture comes the engine's state every second: what the cart answers
   (README-FPGA-FINDINGS rule 13). Lines from y = 40, 9 apart; x from 8 */
static void cd_both(int y, const char *s, uint8_t c)
{
    for (int k = 0; k < 2; k++) { text(8, y, "                                ", c); text(8, y, s, c); show(); }
}
static int cdg_row;
#ifdef DX_LOADPIC
/* docs/168: the loading picture (the stack's boot picture, IMAGE.RAW, left on the screen by CDLOADER) stays until the
   engine's first picture - the start's lines are not printed over it */
static void cdg(const char *s) { (void)s; (void)cdg_row; }
#else
static void cdg(const char *s) { cd_both(40 + 9 * cdg_row, s, C_GREEN); if (cdg_row < 17) cdg_row++; }
#endif
static void cdg_hex4(char *d, uint32_t v) { for (int i = 0; i < 4; i++) d[i] = "0123456789ABCDEF"[(v >> (12 - 4 * i)) & 15]; d[4] = 0; }
static void cdg_state(void)                                   /* the engine's words, 4 lines at the bottom */
{
    /* (the first picture has put the game's colours in the 32X palette - all black while the engine has drawn
       nothing: the text in entries 0x10 / 0x20 / 0x30, which the pictures never set - pace_vbi skips i & 15 == 0) */
    volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
    cram[0x10] = 0x7FFF; cram[0x20] = 0x03E0; cram[0x30] = 0x03FF;
    static uint32_t n; char b[48], *p;
    uint16_t w[8], r[4]; for (int i = 0; i < 8; i++) w[i] = ENG_R(ENG_W7, 0x40010 + 2 * i);
    for (int i = 0; i < 4; i++) r[i] = ENG_R(ENG_W7, 0x40000 + 2 * i);
    const uint16_t fr = ENG_R(ENG_W6, 0x20E08), cr = ENG_R(ENG_W6, 0x20E06);
    p = str(b, "PC "); cdg_hex4(p, w[0]); p += 4; p = str(p, " EDGES "); cdg_hex4(p, w[1]); p += 4; p = str(p, " ROMCHG "); cdg_hex4(p, w[2]);
#ifdef DX_NOFEED
    p += 4; p = str(p, " W "); cdg_hex4(p, eng_want);         /* (the sector the engine asked for last) */
#endif
    cd_both(184, b, 0x30);
    p = str(b, "FL "); cdg_hex4(p, w[3]); p += 4; p = str(p, " FRAME "); cdg_hex4(p, w[4]); p += 4; p = str(p, " ID "); cdg_hex4(p, w[7]); p += 4;
    p = str(p, " ON "); cdg_hex4(p, w[6]);
    cd_both(193, b, 0x30);
#ifdef DX_PADDIAG
    /* (docs/130: P the stack's pad words OR'd, B the buttons sent to the core OR'd, K reads, S skipped for COMM0) */
    (void)r; (void)cr;
    p = str(b, "P "); cdg_hex4(p, pd_raw); p += 4; p = str(p, " B "); cdg_hex4(p, pd_sent); p += 4;
    p = str(p, " K "); cdg_hex4(p, pd_reads); p += 4; p = str(p, " S "); cdg_hex4(p, pd_skip); p += 4;
    p = str(p, " SN "); cdg_hex4(p, fr);
#else
    p = str(b, "R0 "); cdg_hex4(p, r[0]); p += 4; p = str(p, " R1 "); cdg_hex4(p, r[1]); p += 4; p = str(p, " R2 "); cdg_hex4(p, r[2]); p += 4;
    p = str(p, " SN "); cdg_hex4(p, fr); p += 4; p = str(p, " CR "); cdg_hex4(p, cr);   /* (39 characters: x 8-319) */
#endif
    cd_both(202, b, 0x30);
    p = str(b, "FED "); p = dec(p, eng_fed); p = str(p, "/"); p = dec(p, eng_feed_fail);
    p = str(p, " PICS "); p = dec(p, eng_frames); p = str(p, " N "); p = dec(p, ++n);
#ifdef DX_NOFEED
    p = str(p, " WN "); p = dec(p, eng_wants);                /* (how often it asked) */
#endif
#ifdef DX_PADDIAG
    p = str(p, " T "); cdg_hex4(p, pd_tick);                  /* (docs/131: the 68000's vblanks - counting = its handler runs) */
#endif
    cd_both(211, b, 0x10);
    /* docs/169: the CD's side - A the engine's play as last seen (bit 15 playing, the mode), Y the Sega CD told to
       play, PL plays sent, CH chunks read, CF commands failed and the last (91xx / 4500 / 5400), RF not sent */
    p = str(b, "A "); cdg_hex4(p, eng_aud >> 16); p += 4; p = str(p, " Y "); p = dec(p, (uint32_t)eng_playing); p = str(p, " PL "); p = dec(p, eng_plays);
    p = str(p, " CH "); p = dec(p, eng_chunks); p = str(p, " CF "); p = dec(p, eng_cdfail); p = str(p, " "); cdg_hex4(p, eng_cdlast);
    cd_both(175, b, 0x10);
}
#ifndef BG2_DRAW
static void cdg_each_second(void) { static uint32_t t; if (gTicks - t > 60) { t = gTicks; cdg_state(); } }
#endif
#define CDG(s) cdg(s)
#else
#define CDG(s) do { } while (0)
#endif
static void eng_fail(const char *what, uint16_t code)
{
#ifdef DX_LOADPIC
    screen();                                                 /* (the loading picture off: the text's colours) */
#endif
    text(16, 16, what, C_RED); show(); cd_status(code); while (1) { }
}
static void eng_bram_check(void) { }                          /* (GoT: no backup RAM port on the cart yet, docs/36) */
uint16_t got_pk_flags;                                         /* (docs/40: 0x100 packed; 1/2/4/8 track A, B, the System Card, GOTFWTAB as packed) */
static uint32_t got_sum(uint32_t a, uint32_t n)               /* (docs/40: the big-endian longs added, as got_pack.py) */
{
    const volatile uint32_t *p = (const volatile uint32_t *)a; uint32_t t = 0;
    for (uint32_t i = 0; i < n / 4; i++) t += p[i];
    return t;
}
static void eng_main(void)
{
    cd_rv_hook = ed_cmd;                                      /* (docs/121: 46's chunks parked too) */
    cd_status(0x4E20);
#ifndef DX_LOADPIC
    screen();
    text(16, 16, "SAPPHIRE: STARTING THE CART", C_WHITE); show();
#endif
#if defined(DX_CONDIAG) && !defined(DX_LOADPIC)
    cd_both(16, "DXENG: STARTING (CONSOLE DIAG)", C_WHITE);
#endif
#ifdef DX_CONDIAG
    { char b[40], *p = str(b, "BEFORE KEY: ID "); cdg_hex4(p, ENG_R(ENG_W7, 0x4001E)); cdg(b); }   /* (RAM's word: off) */
#endif
    /* Sapphire docs/67: the packed launcher (tools/sap_pack.py) - the EverDrive's menu has loaded everything into its
       banks with the program: SAPFWTAB.BIN at cart 0x080000 (bank 1), the track's pack from 0x081000 (banks 1-13), the
       Arcade Card's 2 MB as zeros (banks 16-19: Mednafen's card starts at zero, and the core reads it from there), the
       System Card (bank 27). The table at the program's bank + 0x40000 (window 0): 'SA' 'PK', 1, then the sums (the
       big-endian longs added) of SAPFWTAB.BIN's 2 KB and of the System Card, the pack's length. Nothing comes from the
       disc but the music. */
    const volatile uint16_t *pk = (const volatile uint16_t *)(CART_BASE + 0x40000u);
#define PK_SUM(i) ((uint32_t)pk[3 + 2 * (i)] << 16 | pk[4 + 2 * (i)])
    if (!(pk[0] == 0x5341 && pk[1] == 0x504B && pk[2] == 1)) eng_fail("NOT THE PACKED LAUNCHER (SAP_PACK.PY)", 0x4EE0);
    got_pk_flags = 0x100;
    if (pk_be32(0) != 0x5350414Bu || pk_be32(4) != 1) eng_fail("THE TRACK'S PACK IS NOT AT 0X081000", 0x4EE0);
    pk_n = pk_be32(8); pk_nu = pk_be32(12); pk_data = pk_be32(16);
    if (pk_n != 7599 || pk_nu > pk_n || pk_data + pk_be32(0x14 + 4 * pk_n + 4 * pk_nu) != PK_SUM(2)) eng_fail("THE TRACK'S PACK: ITS HEAD IS WRONG", 0x4EE0);
    got_pk_flags |= 1; CDG("PACKED: THE TRACK'S PACK OK");
    if (!eng_page(4)) eng_fail("PAGE 4 (COMMAND 68) REFUSED", 0x4EE8);
    {   const volatile uint32_t *c = (const volatile uint32_t *)(CART_BASE + 0x200000u); uint32_t o = 0;
        for (uint32_t i = 0; i < 0x200000u / 4; i++) o |= c[i];
        if (o) eng_fail("THE ARCADE CARD'S 2 MB (BANKS 16-19) ARE NOT ZERO", 0x4EE0); }
    got_pk_flags |= 2; CDG("PAGE 4: THE ARCADE CARD'S 2 MB ZERO");
    if (!eng_page(6)) eng_fail("PAGE 6 (COMMAND 68) REFUSED", 0x4EE8);
    if (got_sum(CART_BASE + 0x380000u, 0x40000u) != PK_SUM(1)) eng_fail("THE SYSTEM CARD (BANK 27) IS NOT THE PACK'S", 0x4EE0);
    got_pk_flags |= 4; CDG("PAGE 6: THE SYSTEM CARD OK");
    if (got_sum(CART_BASE + 0x080000u, 0x800u) != PK_SUM(0)) eng_fail("SAPFWTAB.BIN (CART 0X080000) IS NOT THE PACK'S", 0x4EE0);
    got_pk_flags |= 8;
#undef PK_SUM
    CDG("SAPFWTAB.BIN OK");
    CRUMB_M(0x64);
#ifdef SAP_SDSAVE
    sv_load();                                                /* (docs/67: the settings and the high score from the SD card) */
#endif
    {   /* the load port: the image (2 KB, its first 1 KB the words) through the frame buffer, command 101 */
        const volatile uint16_t *s = (const volatile uint16_t *)(CART_BASE + 0x080000u);
        volatile uint16_t *d = (volatile uint16_t *)(0x24000000u + ENG_FB_TABLE);
        for (int i = 0; i < 1024; i++) d[i] = s[i];
        volatile uint8_t *fm = (volatile uint8_t *)0x20004000;
        *fm = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }      /* (the frame buffer to the 68000) */
        MARS_SYS_COMM2 = (uint16_t)(ENG_FB_TABLE >> 4); COMM8_32 = ENG_W7_CART + 0x41000u; COMM12_16 = 0xFFFF;
        const int ok = ed_cmd(101) && COMM12_16 == 0;
        *fm = 0x80; while (!(MARS_SYS_INTMSK & 0x8000)) { }   /* (and back) */
        if (!ok) eng_fail("THE LOAD PORT (COMMAND 101) REFUSED", 0x4EE9);
        for (int n = 0; n < 1000000 && (ENG_R(ENG_W7, 0x40004) & 1); n++) { }   /* (its last word taken) */
    }
    CDG("LOAD PORT WRITTEN");
    CRUMB_M(0x65);
    CRUMB_M(0x66);
    (void)ENG_R(ENG_W7, 0x40080);                             /* the start */
#ifdef SAP_PADVB
    MARS_SYS_COMM4 = (short)0xFFFF; MARS_SYS_COMM6 = 0x5056; padvb_on_ = 1;   /* (docs/67: the pad at every blank, PADVB-1:
                                                                 0xFFFF first, then the key - ledger section 37) */
#endif
#ifdef GOT_MENU
    gm_core = (uint8_t)(ENG_R(ENG_W7, 0x40004) >> 8);         /* (docs/56: step 19 on says its number here; 0 before) */
#endif
#ifdef GOT_SND
    SND_GO = 1;                                               /* (docs/54: the secondary starts the sound) */
#endif
#ifdef DX_CONDIAG
    { char b[40], *p = str(b, "STARTED: ON "); for (int n = 0; n < 100000; n++) { } cdg_hex4(p, ENG_R(ENG_W7, 0x4001C)); cdg(b); }
#endif
#ifdef DX_LOADPIC
    screen();                                                 /* (the loading picture off: the engine is started, its
                                                                 first picture is next - before the renderers' set-up,
                                                                 which screen() would undo) */
#endif
    CRUMB_M(0x67);
    cd_status(0x4E21);
    {   /* the renderers, as the play build sets them up - no ripped cells: every sprite cell converted from VRAM,
           cached by its stamp */
        for (int i = 0; i < 2048; i++) rt_marks.v[i] = VSRC_CODE;
        rt_marks.tag = rt_marks.code = VSRC_CODE;
        for (int k = 0; k < 512; k++) eng_stamp[k] = 0xFFFF;
        spr_init(0);
        spr_buf[0].ovl = (uint8_t *)0x24020000 + 0x200 + 32; spr_buf[0].nrm = (uint8_t *)0x24000000 + 0x200 + 32;
        spr_buf[0].tail = (uint8_t *)0x24000000 + 0x1D000;
        spr_buf[1] = spr_buf[0];
#ifdef BG2_DRAW
        bg2_setup();
        bg2_lines = eng_lines;                                /* (docs/105: the scroll a line) */
#endif
    }
    pace_last = gTicks;
#if defined(DX_CONDIAG) && !defined(BG2_DRAW)
    cdg_tick = cdg_each_second;
#endif
    for (;;) {
        LT_POLL();
#ifdef DX_CONDIAG
        CDG_BEAT++; CDG_WHERE = 1; CDG_SPIN(0x10);
#endif
        CRUMB_M(1);
        PF(0, eng_feed());
#ifdef SAP_ADPCM
        eng_ad_copy();                                        /* (docs/67: a page of ADPCM RAM's mirror, when one is due) */
#endif
        const int stg = eng_stg.ok;                           /* (docs/122: read during the last picture's wait) */
        const uint32_t f = stg ? eng_stg.f : ENG_R(ENG_W6, 0x20E08);   /* the snapshot's frame: a new picture? */
#ifdef DX_CONDIAG
        {   /* (no picture for 2 s: the engine's state each second, the frame buffer taken back first) */
            static uint32_t t_pic, t_pr; if (!t_pic) t_pic = gTicks;
#ifdef BG2_DRAW
            if (f != eng_last) t_pic = gTicks;
            else if (gTicks - t_pic > 120 && gTicks - t_pr > 60) { t_pr = gTicks; bg2_take(); cdg_state(); }
#else
            /* (v05, docs/128: the 32X layer only - the state every second, pictures or not; only with the last swap
               shown and none asked for, so cd_both's two flips leave the screen where it was) */
            (void)t_pic;
            if (gTicks - t_pr > 60 && pal_go < 0 && (pace_req < 0 || (MARS_VDP_FBCTL & MARS_VDP_FS) == pace_req)) {
                t_pr = gTicks; cdg_state(); }
#endif
        }
#endif
#ifdef DX_PROF
        if (gTicks - pf_last >= 60 && eng_frames) {           /* (the line: as the state lines, the frame buffer taken back) */
            const uint32_t all = gTicks - pf_last, work = pf_t[0] + pf_t[1] + pf_t[2] + pf_t[3] + pf_t[4];
            char b[48], *p = str(b, "P"); p = dec(p, pf_pics); p = str(p, " E"); p = dec(p, (uint32_t)(f - pf_e0) & 0xFFFF);
            p = str(p, " W"); p = dec(p, all > work ? all - work : 0); p = str(p, " F"); p = dec(p, pf_t[0]);
            p = str(p, " K"); p = dec(p, pf_t[1]); p = str(p, " A"); p = dec(p, pf_t[2]); p = str(p, " I"); p = dec(p, pf_t[3]);
            p = str(p, " D"); p = dec(p, pf_t[4]); p = str(p, " X"); p = dec(p, pf_skip); str(p, "  ");
            for (char *q = b; *q; q++) if (*q == '0') *q = 'O';   /* (the font's zero reads as a B on a television) */
            volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM; cram[0x10] = 0x7FFF;
#ifdef BG2_DRAW
            bg2_take();
#endif
            cd_both(208, b, 0x10);
            pf_last = gTicks; pf_e0 = f; pf_pics = pf_skip = 0; for (int i = 0; i < 5; i++) pf_t[i] = 0;
        }
#endif
        if (f == eng_last) continue;
        if (ENG_FEED_PIC && gTicks - eng_fed_t <= 3u && gTicks - eng_pic_t < (uint32_t)ENG_FEED_PIC && !gm_open) continue;   /* (docs/122) */
        eng_pic_t = gTicks;
        /* docs/91 (the owner: "then work on it"), STEADY BLINK: the game draws some things in two versions on alternate
           frames - the bombs' white disc / blue ball, dying enemies red / dark, faces and signs on / off - seen on a
           television as a blend. A picture every 2-3 frames caught either at random: a slow, uneven flicker. With it on,
           a picture is made of an even frame, with the odd frame's sprites behind (eng_steady_merge) */
        if (gm_steady && sap_in && (f & 1)) { eng_odd_grab(f); continue; }   /* (sprites on: play; the loading and the intro as they were - ares: 370 frames lost at NOW LOADING otherwise) */
        eng_last = f;
#ifdef SAP_TRACE
        { extern void sap_trace(uint32_t, uint32_t); sap_trace(1, f); }
#endif

#ifdef DX_CONDIAG
        CDG_WHERE = 2;
#endif
        CRUMB_M(2);
#ifdef SEC_TIMES
        uint32_t tm = wdt_now();                              /* (docs/67: [8] the pad, the tick and the menu; [9] the audio, the
                                                                 fade, the picture's reads, the bands and the verify) */
#endif
        PF(1, eng_pad());
#ifdef GOT_MENU
        sap_tick(f);                                          /* (Sapphire docs/67: the lives, the high score) */
#endif
#ifdef GOT_MENU
        if (gm_rs_req) { gm_rs_req = 0; eng_restart(f); }     /* (docs/58: the menu's restart) */
        gm_stats(f);                                          /* (docs/60: the STATUS page) */
#endif
#ifdef SEC_TIMES
        SEC_T(8, tm);
#endif
#ifdef DX_CONDIAG
        CDG_WHERE = 3;
#endif
        CRUMB_M(3);
        PF(2, eng_audio());
#if defined(SAP_CDFADE) && defined(GOT_SND)
        eng_fade();                                           /* (docs/67: the game's own fades of its CD music) */
#endif
#ifdef DX_CONDIAG
        CDG_WHERE = 4;
#endif
        CRUMB_M(4);
        TM(tm_read, PF(3, SEC_X(20, if (stg) eng_apply(); else {
            /* docs/76: the picture's VRAM is read while the game goes on. Read, then look at the stamps again: one that
               moved means the game wrote meanwhile (the map half of one pose, half of the next) - the changed blocks are
               read again, with the frame that is whole by then, up to four times */
            uint32_t g = f;
#ifdef SAP_SLOW
            /* docs/82 (test builds only, SLOW=<n>): the console's pace in ares - its pictures came 25.8 a second (v9's
               STATUS), ares' near 60, each read just after a frame's end. Here a picture's reads wait a random spin first
               (they begin anywhere in a frame, as the console's) and each VRAM block read costs SAP_SLOW spins */
            {   static uint32_t rnd = 12345;
                rnd = rnd * 1103515245u + 12345u;
                for (volatile uint32_t n = (rnd >> 16) % 30000u; n; n--) { }
            }
#endif
#ifdef SAP_QUIET
            if (!ENG_SPR_ON(ENG_R(ENG_W6, 0x20E06))) {
                for (int t = 0; t < 4; t++) {
                    g = eng_quiet(g); eng_last = g;
                    eng_picture(g);
                    if (eng_still()) break;
                    eng_mix++;
                }
            } else
#endif
#ifdef SAP_V10PIC
            /* docs/81 (the owner, of v16: "go back to the first one that looked good" - v10's intro on the console):
               v10's reading - a picture that found a block under way makes the next 60 wait for a frame's end */
            if (ENG_SPR_ON(ENG_R(ENG_W6, 0x20E06))) eng_sync = 0;   /* (a stage: v16's reading - ares, v10's: tiles scrambled) */
            if (eng_sync) {
                eng_sync--;
                for (int n = 0; n < 60000 && ENG_R(ENG_W6, 0x20E08) == g; n++) { }
                g = ENG_R(ENG_W6, 0x20E08); eng_last = g;
            }
            if (eng_sync || !ENG_SPR_ON(ENG_R(ENG_W6, 0x20E06))) eng_picture(g);
            else for (int t = 0; t < 4; t++) {
                eng_picture(g);
                if (eng_still()) break;
                eng_mix++;
                g = eng_even(ENG_R(ENG_W6, 0x20E08)); eng_last = g;
            }
#else
            for (int t = 0; t < 4; t++) {
                eng_picture(g);
                if (eng_still()) break;
                eng_mix++;
                g = ENG_R(ENG_W6, 0x20E08); eng_last = g;
            }
#endif
            eng_scroll(); }); SEC_X(21, eng_verify())));
#ifdef SAP_TRACE
        { extern void sap_trace(uint32_t, uint32_t); sap_trace(2, eng_last); }
#endif
#ifdef SEC_TIMES
        SEC_T(9, tm);
#endif
#ifdef DX_CONDIAG
        CDG_WHERE = 5;
#endif
        CRUMB_M(5);
#ifdef SAP_PICSPIN
        for (volatile uint32_t n = SAP_PICSPIN; n; n--) { }   /* (docs/122, test builds only: a slower master, as the console's) */
#endif
        TM(tm_draw, PF(4, draw_hook(&eng_v)));
#ifdef DX_PROF
        pf_pics++;
#endif
#ifdef DX_CONDIAG
        CDG_WHERE = 6;
#endif
        CRUMB_M(6);
        eng_frames++;
        {   /* (docs/41: the program's values for the USB script, MCU bytes 21-28 - eight reads a picture) */
            SLOG(0, got_padw); SLOG(1, *(volatile uint32_t *)((uintptr_t)&got_more_n | 0x20000000));   /* (docs/55: slot 1 was the pad word's high byte, always 0x10) */
#ifdef GOT_SND
            SLOG(2, *(volatile uint32_t *)((uintptr_t)&snd_irqs | 0x20000000)); SLOG(3, *(volatile uint32_t *)((uintptr_t)&snd_writes | 0x20000000));   /* (docs/54: the sound's buffers played, its writes taken) */
#else
            SLOG(2, got_padw_or); SLOG(3, got_padw_or >> 8);
#endif   /* (docs/47: was swaps mended / stuck - 0 in every console run) */
            SLOG(4, eng_fixn); SLOG(6, got_padskip);
#ifdef GOT_SND
            SLOG(5, *(volatile uint32_t *)((uintptr_t)&snd_plays | 0x20000000));   /* (docs/54: ADPCM plays started; was the 68000's vblanks) */
#else
            SLOG(5, got_tick);
#endif           /* (docs/47: was commands refused - 0 in every run) */
#ifdef GOT_PACKED
#endif
            SLOG(7, eng_frames);
        }
#ifndef SAP_PADVB
        MARS_SYS_COMM4 = (uint16_t)eng_frames;
        MARS_SYS_COMM6 = (uint16_t)f;                         /* (the engine's frame drawn last: docs/105, ares's --shots) */
#endif
        eng_bram_check();
    }
}
