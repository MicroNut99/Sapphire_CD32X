/* dxspeed - Dracula X CD32X, M3's speed test (docs/17): the translated game on the master SH2.
 *
 * LEVEL00.BIN (file 100, the cart's level slot, SH2 0x02200000): the translated blocks of one trace window's
 * banks, linked there (dxspeed.ld). LEVEL01.BIN (file 201, the resident slot, 0x02080000): the window's starting
 * state and its pad masks ('DXS1', tools/m3_speedtest.py pack). Both are game data: built in the work folder only.
 *
 * The runtime (tools/m3rt) runs the game from that state as fast as it can - no waiting for the 32X's frame - and
 * the SH2's free-running timer measures each PC Engine frame. Then the screen shows: the frames, the SH2 cycles a
 * frame (mean, the busiest, the quietest), the 32X refreshes the whole run took, the state's hashes at the last frame's
 * end (tools/m3rt/rt_pc.c prints the same for the same file: "frame 599 hash <with stack> <without>"), and the
 * runtime's counts. COMM12: 4E20.. the steps, 4B10 done (4EE0 a load failed, 4EE5 a file is wrong). COMM4: the frames
 * run so far; at the end COMM8: the mean, COMM6: the 32X refreshes.
 */
#include <stdint.h>
#include <string.h>
#include "32x.h"
#include "cdapi.h"
#include "font8x8.h"
#ifdef DX_CONDIAG
static void cdg_spin(int where);   /* (docs/126: the watchdog diagnostic, below) */
static void cdg_dump(int where);
static void (*cdg_tick)(void);     /* (v05, docs/128: eng.c's state lines each second, from draw_hook between pictures) */
static volatile uint32_t cdg_beat_, cdg_where_; static volatile int *cdg_palgo;   /* (pal_go, set in draw_hook) */
#define CDG_BEAT  (*(volatile uint32_t *)((uintptr_t)&cdg_beat_ | 0x20000000))
#define CDG_WHERE (*(volatile uint32_t *)((uintptr_t)&cdg_where_ | 0x20000000))
#ifdef DX_PROF
#define CDG_SPIN(w) do { } while (0)   /* (docs/169: the profile line's two flips a second set the watchdog's block off) */
#else
#define CDG_SPIN(w) cdg_spin(w)
#endif
#else
#define CDG_SPIN(w) do { } while (0)
#endif
/* GoT docs/41 (Dracula X docs/174, its FPGA step 56): where each SH2 is, left in the core for the USB script - a read of bank 26 (window 6, page 6) at
   + 0x4A000 + (code << 4) (the master) or + 0x4B000 + (code << 4) (the secondary). MCU bytes 16 and 17. Codes: 01-06 the
   main loop's stages (feed, pad, audio, picture, draw, after), 10-3F the waits' own (CDG_SPIN's), 40-48 eng_feed's
   steps, 51 draw_hook past its swap wait. With an older core the reads do nothing. */
#ifdef DX_CRUMBS
#define CRUMB_M(c) ((void)*(volatile uint16_t *)(0x2234A000u + (((uint32_t)(c) & 0xFFu) << 4)))
#define CRUMB_S(c) ((void)*(volatile uint16_t *)(0x2234B000u + (((uint32_t)(c) & 0xFFu) << 4)))
/* GoT docs/41: the program's values for the MCU (bytes 21-28): a read of bank 26 + 0x4C000 + (i << 9) + (v << 1) */
#define SLOG(i, v) ((void)*(volatile uint16_t *)(0x2234C000u + ((uint32_t)(i) << 9) + (((uint32_t)(v) & 0xFFu) << 1)))
#else
#define CRUMB_M(c) do { } while (0)
#define CRUMB_S(c) do { } while (0)
#define SLOG(i, v) do { } while (0)
#endif
#include "rt.h"
#ifdef SPR_DRAW
#include "rt_spr.h"
#if defined(SPR_YLIM) && defined(SPR_SPLIT)
void spr_draw_rng(const SprCmd *k, int n, int buf, int ya, int yb);   /* (docs/69, tools/sap_spr.patch: within the lines sprites show on) */
#define SPR_DRAW_R spr_draw_rng
#else
#define SPR_DRAW_R spr_draw_cmds
#endif
#endif

volatile uint32_t gTicks = 0;
#ifdef SAP_TIMES
/* docs/119: where the master's time goes, for the STATUS page (the watchdog's count: 4,096 clocks) - reading the picture,
   drawing it (the cells among it), waiting for the secondary's list, waiting for the swap */
static uint32_t tm_read, tm_draw, tm_cells, tm_wlist, tm_wswap, tm_prew;
/* (docs/123, DIAGNOSTICS' third line: the sprite drawing's own sums (tools/sap_spr.patch, docs/67: [2] the old boxes
   cleared, [15] the sprites drawn) and the secondary's busy time, in blanks - its own count, coarse, right on the average) */
#ifndef SEC_TIMES
extern uint16_t rt_cdpos[512];                                /* (the recompiled game's disc table: 1 KB the engine build never touches - the bss is full) */
#define sec_t ((uint32_t *)(((uintptr_t)rt_cdpos + 3) & ~(uintptr_t)3))
#endif
static volatile uint32_t sec_busy_;
#define SEC_BUSY (*(volatile uint32_t *)((uintptr_t)&sec_busy_ | 0x20000000))
static uint32_t __attribute__((noinline)) wdt_now(void);
#define TM(acc, stmt) do { const uint32_t tm_a = wdt_now(); stmt; acc += wdt_now() - tm_a; } while (0)
#else
#define TM(acc, stmt) do { stmt; } while (0)
#endif
#ifdef SAP_LAYPAD
/* (docs/112, measuring only: RTX=-DSAP_LAYPAD=<bytes> moves the bss that follows - the same program at another place
   against the SH2's cache; a change's rate is the median over a few of these, not one run's) */
uint8_t sap_laypad[SAP_LAYPAD] __attribute__((used));
#endif
#ifdef SAP_TRACE
/* docs/84 (diagnostic builds only, TRACE=1): each picture's steps with their time, through SDRAM past the cache (both
   SH2s and the blank write it): 64 entries of {step | blank count << 8, value, watchdog ticks}; ares's --dump-sdram */
uint32_t sap_tr[192]; uint32_t sap_trn;
static uint32_t __attribute__((noinline)) wdt_now(void);
void sap_trace(uint32_t a, uint32_t b)
{
    volatile uint32_t *t = (volatile uint32_t *)((uintptr_t)sap_tr | 0x20000000), *n = (volatile uint32_t *)((uintptr_t)&sap_trn | 0x20000000);
    const uint32_t i = *n & 63; *n = *n + 1;
    t[3 * i] = a | *(volatile uint32_t *)((uintptr_t)&gTicks | 0x20000000) << 8; t[3 * i + 1] = b; t[3 * i + 2] = wdt_now();
}
#define TR(a, b) sap_trace((a), (uint32_t)(b))
#else
#define TR(a, b)
#endif
uint32_t got_more_n;                                          /* (GoT docs/55: pictures whose list went on past bg2_frame's - the secondary's count) */
volatile unsigned mars_pwdt_ovf_count = 0;
volatile unsigned mars_swdt_ovf_count = 0;
#ifdef SAP_PADVB
/* Sapphire docs/67 (the stack's PADVB=1, ledger section 37; Dracula X's v30 on, which played on the console): the 68000's
   vertical blank handler writes pad 1 into COMM4 once COMM6 holds 0x5056 (eng.c sets it after the start). Here, at
   every blank of this SH2: the word now and every button pressed since eng_pad last took them - a tap between two
   pictures is not lost, and eng_pad no longer waits for COMM0 (the 68000 on the last picture's list) to send command
   48: 12 ms of each stage picture in ares (docs/67 section 9). COMM4 / COMM6 carry nothing else in this build */
static volatile uint32_t padvb_on_, padvb_now_, padvb_or_, padvb_n_;
static inline void padvb_vbi(void)
{
    if (!padvb_on_) return;
    const uint16_t p = (uint16_t)MARS_SYS_COMM4;
    if ((uint16_t)MARS_SYS_COMM6 != 0x5056) MARS_SYS_COMM6 = 0x5056;
    if (p == 0xFFFF) return;                                  /* (the 68000 has not written it yet) */
    padvb_now_ = p; padvb_or_ |= p; padvb_n_++;
}
#else
#define padvb_vbi() ((void)0)
#endif
#ifdef SPR_PACE
static void pace_vbi(void);
void pri_vbi_handler(void) { gTicks++; padvb_vbi(); pace_vbi(); }
#else
void pri_vbi_handler(void) { gTicks++; }
#endif
#if defined(DX_ENGINE) && defined(GOT_SND)
#include "snd.c"                                           /* (docs/54: the PSG on the PWM; sec_dma1_handler) */
#else
void sec_dma1_handler(void) { }
#endif
/* the secondary SH2 has nothing to do here. It reads a COMM register now and then (one access in about 4,000 clocks):
   ares's bus model (cont=3) takes an SH2's use of the bus from its own accesses, so a loop that never leaves the cache
   would leave its last figures (the boot's) standing for the master's waits; the console has no such memory */
#ifdef SPR_SEC
/* SEC=1 (docs/66): the secondary draws the sprites while the master makes the background's list. A job: its number
   (bit 0 the buffer) and the VDC model, through SDRAM read past the cache (0x20000000 up); the secondary purges its
   cache first (the master changed VRAM, the table and the tags since), the master waits for the job's end before the
   game goes on (nothing the drawing reads may change under it) */
static volatile uint32_t sec_job_, sec_done_; static const V32 *volatile sec_v_;
#define SEC_JOB  (*(volatile uint32_t *)((uintptr_t)&sec_job_ | 0x20000000))
#define SEC_DONE (*(volatile uint32_t *)((uintptr_t)&sec_done_ | 0x20000000))
#define SEC_V    (*(const V32 *volatile *)((uintptr_t)&sec_v_ | 0x20000000))
#define SH2_CCR  (*(volatile uint8_t *)0xFFFFFE92)
#ifdef SEC_BG
/* SEC=2: the other way round - the secondary makes the background's list (its count back through SEC_N), the master
   draws the sprites */
static int sec_bg_job(const V32 *v, int buf);
#ifdef BG2_MORE
static int sec_bg_more(const V32 *v, int n);
#endif
#ifdef SEC_EARLY
static void sec_list_copy(uint32_t j, int n);
#endif
static volatile int sec_nw_; static volatile uint32_t sec_pn_;
#define SEC_PN   (*(volatile uint32_t *)((uintptr_t)&sec_pn_ | 0x20000000))
#ifdef SPR_SPLIT
/* SPLIT=1 (docs/67): the sprites' cells listed by the master, then drawn by both: the master lines 0 to SPLIT_Y - 1,
   the secondary the rest once its background is made (SEC_LIST: the list is there, SEC_NC its cells) */
#ifndef SPLIT_Y
#ifdef SPR_HUD
#define SPLIT_Y 224                                 /* (docs/84: with the HUD on the Genesis the secondary has the background
                                                       and the HUD; the master draws every sprite line - faster on 1, 2, 4, 6, 8) */
#else
#define SPLIT_Y 112
#endif
#endif
static volatile uint32_t sec_list_; static volatile int sec_nc_;
#define SEC_LIST (*(volatile uint32_t *)((uintptr_t)&sec_list_ | 0x20000000))
#define SEC_NC   (*(volatile int *)((uintptr_t)&sec_nc_ | 0x20000000))
#endif
#define SEC_N    (*(volatile int *)((uintptr_t)&sec_nw_ | 0x20000000))
#endif
#ifdef DX_ENGINE
/* docs/121: the EverDrive answers an SH2's cart read with garbage while the 68000 holds RV = 1 (BootCamp docs/12,
   edsave3, console 26 Oct 2026); ares holds the SH2 instead, so ares can't show it. Commands 46 (a file into the cart),
   68 (a page), 91 (a track chunk into the ring) and 101 (the frame buffer into the cart) copy with RV = 1, and this
   build's code is in the cart. So for each of them (ed_cmd), the OpenLara / Rayman way (EDSAVE-4, mars_ed.h):
   - the master parks the secondary (ED_PARK): in its loop it calls ed_slave_park, which spins in SDRAM with its
     interrupts masked (its DMA handler is in the cart) and says so (ED_PARKED);
   - the master sends the command and waits in SDRAM with its interrupts masked (ed_cmd_wait), then unparks.
   Neither spin calls anything or reads cart data: these functions, their literals and their stacks only */
#define ED_SDCODE __attribute__((section(".data.sdcode"), noinline, noclone))
static volatile uint32_t ed_park_, ed_parked_;
#define ED_PARK   (*(volatile uint32_t *)((uintptr_t)&ed_park_ | 0x20000000))
#define ED_PARKED (*(volatile uint32_t *)((uintptr_t)&ed_parked_ | 0x20000000))
ED_SDCODE static void ed_slave_park(void)
{
    volatile uint32_t *park = (volatile uint32_t *)((uintptr_t)&ed_park_ | 0x20000000);
    volatile uint32_t *parked = (volatile uint32_t *)((uintptr_t)&ed_parked_ | 0x20000000);
    uint32_t sr; __asm__ volatile("stc sr,%0" : "=r"(sr));
    const uint32_t masked = sr | 0xF0u; __asm__ volatile("ldc %0,sr" : : "r"(masked));
    *parked = 1;
    while (*park) for (volatile int32_t k = 0; k < 64; k++) { }
    *parked = 0;
    __asm__ volatile("ldc %0,sr" : : "r"(sr));
}
ED_SDCODE static int ed_cmd_wait(uint16_t cmd)
{
    volatile uint16_t *comm0 = (volatile uint16_t *)0x20004020;
    uint32_t sr; __asm__ volatile("stc sr,%0" : "=r"(sr));
    const uint32_t masked = sr | 0xF0u; __asm__ volatile("ldc %0,sr" : : "r"(masked));
    *comm0 = cmd;
    for (int32_t n = 0; n < 8000000; n++) { if (*comm0 == 0) break; for (volatile int32_t k = 0; k < 64; k++) { } }
    __asm__ volatile("ldc %0,sr" : : "r"(sr));
    return *comm0 == 0;
}
static uint32_t ed_refused;                                   /* (the secondary didn't park: the command not sent) */
static int ed_cmd(uint16_t cmd)
{
    CRUMB_M(0x45);
    ED_PARK = 1;
    int n = 0; while (!ED_PARKED && n++ < 4000000) { CDG_SPIN(0x14); for (volatile int k = 0; k < 64; k++) { } }
    if (!ED_PARKED) { ED_PARK = 0; ed_refused++; CRUMB_M(0x4F); return 0; }  /* (never copied unparked: the README_AI rule) */
    CRUMB_M(0x46);                                            /* (the last read of the cart before the command: none while it runs) */
    const int ok = ed_cmd_wait(cmd);
    ED_PARK = 0;
    CRUMB_M(0x47);
    n = 0; while (ED_PARKED && n++ < 4000000) for (volatile int k = 0; k < 64; k++) { }
    return ok;
}
#endif
#if defined(DX_ENGINE) && defined(BG2_X32) && defined(SEC_BG) && defined(SAP_SPLIT)
/* docs/119 (the owner: "try it anyway"): the 32X's background cells split between the two SH2s. When the master comes to
   the cells and the secondary has its list done already (ares, stage 1: 26-47 % of pictures), the secondary draws the
   lower lines (from SPL.y0) while the master draws the upper; the master waits for it, then marks both parts' squares.
   The split line follows who waited. Measured in ares, stage 1: 20.8 pictures a second with it, 21.2 without - off;
   -DSAP_SPLIT builds it */
#define BGX_SPLIT
typedef struct { uint32_t req, done; const uint16_t *vram; const uint16_t *lines; uint8_t *dst; uint32_t mwr, set, y0, cells; uint8_t base[16]; uint16_t sq[14]; } SplJob;
static SplJob spl_;
#define SPL (*(volatile SplJob *)((uintptr_t)&spl_ | 0x20000000))
int bgx_draw(const uint16_t *vram, unsigned mwr, const uint16_t *lines, unsigned set, const uint8_t *base, uint8_t *dst, uint16_t *sq, int y0, int y1);
static void spl_sec(void)
{
    static uint32_t seen;
    const uint32_t r = SPL.req;
    if (r == seen) return;
    seen = r;
    SH2_CCR = 0x11;                                           /* (the master's VRAM copy and line table: past this cache) */
    uint8_t base[16]; uint16_t sq[14];
    for (int i = 0; i < 16; i++) base[i] = SPL.base[i];
    for (int i = 0; i < 14; i++) sq[i] = 0;
    const int c = bgx_draw(SPL.vram, SPL.mwr, SPL.lines, SPL.set, base, SPL.dst, sq, (int)SPL.y0, 224);
    for (int i = 0; i < 14; i++) SPL.sq[i] = sq[i];
    SPL.cells = (uint32_t)c;
    SPL.done = r;
}
#endif
void secondary(void)
{
    uint32_t seen = 0;
    for (;;) {
        uint32_t j;
#ifdef DX_ENGINE
        while ((j = SEC_JOB) == seen) {
            if (ED_PARK) ed_slave_park();
#ifdef GOT_SND
            { static int snd_started; if (!snd_started && SND_GO) { snd_started = 1; snd_start(); } }
            /* (docs/121: no INVULNERABLE pokes while idle any more - v46/v47 made thousands a second there, and each one held
               the game on the console; the sound interrupt's, 86 a second, are enough with the ships given back) */
#endif
#ifdef BGX_SPLIT
            spl_sec();
#endif
            for (int i = 0; i < 200; i++) __asm__ volatile("");
#ifdef DX_CONDIAG
            {   /* (docs/126: the master's beat stopped for 1.5 million passes here: say where it is) */
                static uint32_t last, same;
                const uint32_t bt = CDG_BEAT;
                if (bt != last) { last = bt; same = 0; } else if (bt && ++same == 1500000u) { same = 0; cdg_dump(0x100 | 0x20); }
            }
#endif
        }
#else
        while ((j = SEC_JOB) == seen) for (int i = 0; i < 200; i++) __asm__ volatile("");
#endif
        seen = j;
#ifdef DX_PLAY
        if (j == 0xFFFFFFFFu) {                               /* (docs/70: a stage switch - to the blob's park) */
            extern const uint8_t dx_chain_blob[], dx_chain_sec[];
            __asm__ volatile("ldc %0,sr" : : "r"(0xF0));
            ((void (*)(void))(0x2603F440u + (uint32_t)(dx_chain_sec - dx_chain_blob)))();
        }
#endif
        SH2_CCR = 0x11;                                       /* (purge, cache on: measured as fast as reading the VDC
                                                                 model and the tags past the cache) */
#ifdef SEC_BG
#ifdef SEC_EARLY
        TR(10, j);
#ifdef SAP_TIMES
        const uint32_t sb0_ = *(volatile uint32_t *)((uintptr_t)&gTicks | 0x20000000);
#endif
#ifdef SEC_TIMES
        /* (docs/123: [22] its list made, [23] the wait for the frame buffer, the copy and the list's rest - in blanks, 60 a
           second: coarse, right on the average) */
#define SEC_F() ((uint16_t)*(volatile uint32_t *)((uintptr_t)&gTicks | 0x20000000))
        extern uint32_t sec_t[];
        volatile uint32_t *const st_ = (volatile uint32_t *)((uintptr_t)sec_t | 0x20000000); static uint32_t sacc[2];
        const uint16_t fa = SEC_F();
#endif
        { int n = sec_bg_job(SEC_V, (int)(j & 1));
          TR(11, n);
#ifdef SEC_TIMES
          const uint16_t fb = SEC_F(); sacc[0] += (uint16_t)(fb - fa); st_[22] = sacc[0];
#endif
          if (n & 0x3FFF) { sec_list_copy(j, n & 0x3FFF);
#ifdef BG2_MORE
              n = sec_bg_more(SEC_V, n);                      /* (GoT docs/55: a new screen's entries, the list continued) */
#endif
          }
#ifdef SEC_TIMES
          sacc[1] += (uint16_t)(SEC_F() - fb); st_[23] = sacc[1];
#endif
#ifdef SAP_TIMES
          SEC_BUSY = SEC_BUSY + (*(volatile uint32_t *)((uintptr_t)&gTicks | 0x20000000) - sb0_);
#endif
          SEC_N = n; }
#else
        SEC_N = sec_bg_job(SEC_V, (int)(j & 1));
#endif
#ifdef SPR_SPLIT
        while (SEC_LIST != j) { }                             /* (the master's list of the sprites' cells) */
        SPR_DRAW_R((const SprCmd *)((uintptr_t)spr_cmd | 0x20000000), SEC_NC, (int)(j & 1), SPLIT_Y, SPR_LINES);
#endif
#else
        spr_frame(SEC_V, (int)(j & 1));
#endif
        SEC_DONE = j;
    }
}
#else
void secondary(void)
{
    for (;;) {
        for (int i = 0; i < 1000; i++) __asm__ volatile("");
        (void)MARS_SYS_COMM0;
    }
}
#endif
extern void CacheControl(int mode);

#define COMM8_32   (*(volatile uint32_t *)0x20004028)
#ifdef RT_CD_RING
static volatile int cdr_busy;                                 /* (docs/69: a sector read under way) */
#endif
#define COMM12_16  (*(volatile uint16_t *)0x2000402C)
#define FB         ((volatile uint16_t *)&MARS_FRAMEBUFFER)
#define STATE      ((const uint8_t *)0x02080000)          /* LEVEL01.BIN, cached */
#ifndef FRAMES
#define FRAMES     600
#endif

/* ---- the screen: 256 colours, text ---- */
enum { C_BLACK, C_WHITE, C_RED, C_GREEN, C_YELLOW, C_GREY };
static void screen(void)
{
    static const uint16_t pal[6] = { 0x0000, 0x7FFF, 0x001F, 0x03E0, 0x03FF, 0x4210 };
    MARS_VDP_DISPMODE = MARS_224_LINES | MARS_VDP_MODE_256;
    volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
    while ((MARS_VDP_FBCTL & MARS_VDP_PEN) == 0) { }
    for (int i = 0; i < 256; i++) cram[i] = i < 6 ? pal[i] : 0;
    for (int b = 0; b < 2; b++) {
        for (int i = 0; i < 256; i++) FB[i] = (uint16_t)(0x100 + (i < 224 ? i : 223) * 160);
        for (int i = 0; i < 160 * 224; i++) FB[0x100 + i] = 0;
        const uint16_t cur = MARS_VDP_FBCTL & MARS_VDP_FS;
        MARS_VDP_FBCTL = (uint16_t)(cur ^ 1);
        while ((MARS_VDP_FBCTL & MARS_VDP_FS) == cur) { }
    }
}
static void show(void)                                        /* the buffer drawn into goes on screen */
{
    const uint16_t cur = MARS_VDP_FBCTL & MARS_VDP_FS;
    MARS_VDP_FBCTL = (uint16_t)(cur ^ 1);
    while ((MARS_VDP_FBCTL & MARS_VDP_FS) == cur) { }
}
static void text(int x, int y, const char *s, uint8_t c)      /* x a multiple of 8 */
{
    for (; *s; s++, x += 8) {
        int ch = (uint8_t)*s; if (ch < 32 || ch > 127) ch = '?';
        const unsigned char *g = font8x8[ch - 32];
        for (int r = 0; r < 8; r++)
            for (int b = 0; b < 8; b += 2)
                FB[0x100 + (y + r) * 160 + ((x + b) >> 1)] = (uint16_t)((((g[r] & (0x80 >> b)) ? c : 0) << 8) | ((g[r] & (0x40 >> b)) ? c : 0));
    }
}
static char *dec(char *d, uint32_t v)
{
    char t[12]; int n = 0;
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *d++ = t[--n];
    *d = 0; return d;
}
static char *hex8(char *d, uint32_t v)
{
    for (int i = 0; i < 8; i++) *d++ = "0123456789ABCDEF"[(v >> (28 - 4 * i)) & 15];
    *d = 0; return d;
}
static char *str(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static void line(int y, const char *label, uint32_t v, int hex, uint8_t c)
{
    char b[48]; char *p = str(b, label); if (hex) hex8(p, v); else dec(p, v);
    text(16, y, b, c);
}
#ifdef DX_CONDIAG
/* docs/126: the watchdog diagnostic. A wait that could last for ever calls CDG_SPIN(where) each pass; after about
   1.5 million passes in one place the SH2 waiting there prints, on the 32X screen, where it waits and what the COMM
   registers, the 32X and the engine say - counted in passes, not in vertical blanks (gTicks may be what stopped).
   The secondary, in its idle loop, does the same for the master when the master's beat stops. Text in palette entries
   0x10 / 0x20 / 0x30 (no picture sets them), into both frame buffers: it takes the frame buffer from the 68000 and
   flips it itself - the game is stuck anyway */
#define CDG_PALGO (cdg_palgo ? *cdg_palgo : 0x7777)
static void cdg_h4(char *d, uint32_t v) { for (int i = 0; i < 4; i++) d[i] = "0123456789ABCDEF"[(v >> (12 - 4 * i)) & 15]; d[4] = 0; }
static void cdg_dump(int where)
{
    static volatile uint32_t dumps; dumps++;
    volatile uint8_t *fm = (volatile uint8_t *)0x20004000;
    const uint16_t intmsk = MARS_SYS_INTMSK, comm0 = MARS_SYS_COMM0, comm12 = COMM12_16, fbctl = MARS_VDP_FBCTL;
    const uint16_t comm10 = MARS_SYS_COMM10, comm14 = *(volatile uint16_t *)0x2000402E, comm2 = MARS_SYS_COMM2;
    *fm = 0x80; for (int n = 0; n < 100000 && !(MARS_SYS_INTMSK & 0x8000); n++) { }
    volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
    cram[0x10] = 0x7FFF; cram[0x20] = 0x03E0; cram[0x30] = 0x03FF;
    const volatile uint16_t *w7 = (const volatile uint16_t *)0x223C0000u;
    uint16_t e[8]; for (int i = 0; i < 8; i++) e[i] = w7[8 + i];               /* (window 7 + 0x40010-0x4001E) */
    char b[5][44];
    char *p = str(b[0], (where & 0x100) ? "SLAVE: MASTER AT " : "MASTER WAITS AT "); cdg_h4(p, CDG_WHERE); p += 4;
    p = str(p, " W "); cdg_h4(p, (uint32_t)where);
    p = str(b[1], "TK "); cdg_h4(p, gTicks); p += 4; p = str(p, " BT "); cdg_h4(p, CDG_BEAT); p += 4;
    p = str(p, " IM "); cdg_h4(p, intmsk); p += 4; p = str(p, " FB "); cdg_h4(p, fbctl);
    p = str(b[2], "C0 "); cdg_h4(p, comm0); p += 4; p = str(p, " C12 "); cdg_h4(p, comm12); p += 4;
    p = str(p, " PC "); cdg_h4(p, e[0]); p += 4; p = str(p, " ED "); cdg_h4(p, e[1]);
    p = str(b[3], "RC "); cdg_h4(p, e[2]); p += 4; p = str(p, " FL "); cdg_h4(p, e[3]); p += 4;
    p = str(p, " FR "); cdg_h4(p, e[4]); p += 4; p = str(p, " ID "); cdg_h4(p, e[7]); p += 4;
    p = str(p, " N "); cdg_h4(p, dumps);
    p = str(b[4], "C10 "); cdg_h4(p, comm10); p += 4; p = str(p, " C14 "); cdg_h4(p, comm14); p += 4;
    p = str(p, " PG "); cdg_h4(p, (uint32_t)CDG_PALGO); p += 4; p = str(p, " C2 "); cdg_h4(p, comm2);
    const int y0 = (where & 0x100) ? 157 : 112;               /* (v05: the start steps end at 111; the master's block
                                                                 112-156 is clear of eng.c's state lines, 184-219; the
                                                                 secondary's only comes when the master has stopped,
                                                                 and those lines are stale then) */
    for (int k = 0; k < 2; k++) {
        for (int l = 0; l < 5; l++) { text(8, y0 + 9 * l, "                              ", 0x10); text(8, y0 + 9 * l, b[l], l ? 0x30 : 0x10); }
        const uint16_t cur = MARS_VDP_FBCTL & MARS_VDP_FS;
        MARS_VDP_FBCTL = (uint16_t)(cur ^ 1);
        for (int n = 0; n < 300000 && (MARS_VDP_FBCTL & MARS_VDP_FS) == cur; n++) { }
    }
}
static void cdg_spin(int where)
{
    static uint32_t n[2], at[2];
    const int sec = (where & 0x100) != 0;
    if (at[sec] != (uint32_t)where) { at[sec] = (uint32_t)where; n[sec] = 0; if (sec) CRUMB_S(where); else CRUMB_M(where); }
    if (++n[sec] == 1500000u) { n[sec] = 0; cdg_dump(where); }
}
#endif

/* ---- the timer: FRT at the system clock / 32 (one tick 32 cycles, 91 ms around) ---- */
#define SDTEXT __attribute__((section(".sdtext")))   /* (in SDRAM with the runtime, dxspeed.ld: run each frame, docs/38) */
static SDTEXT uint16_t frt(void) { const uint8_t h = SH2_FRT_FRCH; const uint8_t l = SH2_FRT_FRCL; return (uint16_t)(h << 8 | l); }
static uint16_t t_last; static uint32_t t_sum, t_max, t_min = 0xFFFFFFFF, nframes, hash, hash_stack;
static long frames_to_run; static uint32_t frt_check; static volatile uint32_t ticks_end;
#ifdef CONV_TEST
#include "conv.h"
/* DIAG (docs/45): each frame CONV_TEST background tiles and CONV_CELLS sprite cells of the VRAM converted, to
   measure what the console's own conversion would cost (make EXTRA=...) */
#ifndef CONV_CELLS
#define CONV_CELLS 0
#endif
static uint32_t conv_out[64];
static SDTEXT void conv_frame(Rt *r)
{
    const uint16_t *v = r->vdc.vram;
    for (int i = 0; i < CONV_TEST; i++) conv_tile(v + 0x2000 + 16 * ((i * 37 + (int)r->frame) & 511), conv_out);
    for (int i = 0; i < CONV_CELLS; i++) conv_cell(v + 0x4000 + 64 * ((i * 11 + (int)r->frame) & 127), conv_out);
}
#endif
#if defined(PROF_LOG) || defined(SEC_TIMES) || defined(LIST_TIMES) || defined(SAP_TRACE) || defined(SAP_TIMES)
/* DIAG (docs/62, make RTX=-DPROF_LOG): each PC Engine frame's time, its drawing's time, the sprite cells drawn and the
   sprites left as they were, 4 words a frame in the frame buffer's spare part (the speed test draws into one buffer
   and never swaps); copied at the end to SDRAM 0x0600B000 (over the hot code, run no more) for ares's --dump-sdram
   (tools/m3prof/frames.py). The clock: the watchdog timer as an interval timer (system clock / 4096, crt0's overflow
   interrupt counting the wraps at level 2: its handler keeps / 4096) - the FRT can't be one, crt0 clears it at each
   compare match for the interrupts' acknowledge */
#define PROF_LOG_N 600
static volatile uint16_t *const prof_log = (volatile uint16_t *)0x24012000;
static uint32_t prof_n, prof_draw, prof_cells0, prof_skip0, prof_last;
extern volatile unsigned mars_pwdt_ovf_count;
static uint32_t __attribute__((noinline)) wdt_now(void)            /* ticks of 4,096 clocks */
{
    for (;;) {
        const uint32_t c = mars_pwdt_ovf_count; const uint8_t w = SH2_WDT_RTCNT; const uint8_t f = SH2_WDT_RTCSR;
        if (c != mars_pwdt_ovf_count) continue;
        return (c + ((f & 0x80) && w < 128)) << 8 | w;   /* (a wrap whose interrupt is not taken yet) */
    }
}
#if defined(SEC_TIMES) || defined(SAP_TIMES)
uint32_t sap_wdt(void) { return wdt_now(); }                  /* (docs/67: for rt_spr.c's timings) */
#endif
static void prof_init(void)
{
    SH2_WDT_VCR = (uint16_t)(65 << 8 | (SH2_WDT_VCR & 0xFF));     /* vector 65 (crt0: pri_irq, levels 2-3) */
    SH2_INT_IPRA = (uint16_t)((SH2_INT_IPRA & 0xFF0F) | 0x0020);  /* level 2 */
    SH2_WDT_WTCSR_TCNT = 0x5A00;                                  /* the count 0 */
    SH2_WDT_WTCSR_TCNT = 0xA53E;                                  /* interval mode, on, / 4096 */
    prof_last = wdt_now();
}
#ifdef PROF_LOG
static void __attribute__((noinline)) prof_frame(void)
{
    const uint32_t t = wdt_now();
    if (prof_n < PROF_LOG_N) {
        volatile uint16_t *e = prof_log + 4 * prof_n;
#ifdef SPR_DRAW
        e[0] = (uint16_t)(t - prof_last); e[1] = (uint16_t)prof_draw;
        e[2] = (uint16_t)(spr_stat.cells - prof_cells0); e[3] = (uint16_t)(spr_stat.skipped - prof_skip0);
        prof_cells0 = spr_stat.cells; prof_skip0 = spr_stat.skipped;
#else
        e[0] = (uint16_t)(t - prof_last); e[1] = 0; e[2] = 0; e[3] = 0;
#endif
        prof_n++;
    }
    prof_draw = 0; prof_last = t;
}
#endif
#endif
static SDTEXT void on_frame(Rt *r)
{
#if defined(RT_DIGEST) && defined(DIGEST_FSTOP)
    if (r->frame == DIGEST_FSTOP) {                           /* (DIAG, docs/74: rt_sdump at that frame's end, over the hot
                                                                 code, for ares's --dump-sdram; then stop) */
        volatile uint32_t *o = (volatile uint32_t *)0x2600B000; o[0] = 0x44474653; o[1] = (uint32_t)r->frame;
        COMM8_32 = (uint32_t)rt_sdump(r, (uint8_t *)0x2600B010);
#ifdef RT_ELOG
        { extern volatile uint32_t rt_elog_n; volatile uint32_t *e = (volatile uint32_t *)0x2601E000;   /* (the entries after it) */
          const volatile uint32_t *l = (const volatile uint32_t *)0x24000200; e[0] = 0x44474550; e[1] = rt_elog_n;
          for (uint32_t i = 0; i < 4 * rt_elog_n; i++) e[2 + i] = l[i]; }
#endif
        cd_status(0x4B10); while (1) { }
    }
#endif
#if defined(PAD_FROM) && defined(RT_PLAY) && !defined(DX_PLAY)
    if (r->frame >= PAD_FROM) rt_pad_live = PAD_MASK;     /* (DIAG, docs/81: the PC's RUN_PAD_FROM / RUN_PAD_MASK - a pad of
                                                             our own from that frame, the validation compared with the PC's) */
#endif
#if defined(RT_DIGEST) && defined(DIGEST_FLOG)
    if (r->frame < 3000) ((volatile uint32_t *)0x24014000)[r->frame] = rt_hash(r, 0);   /* (DIAG, docs/74: each frame's
                                                                 hash, at the frame's end; to SDRAM after the run) */
#endif
#ifdef CONV_TEST
    conv_frame(r);
#endif
    const uint16_t t = frt(); const uint32_t d = (uint16_t)(t - t_last);
    t_sum += d; if (d > t_max) t_max = d; if (d < t_min) t_min = d; nframes++;
#ifdef PROF_LOG
    prof_frame();
#endif
    MARS_SYS_COMM4 = (short)nframes;                          /* the progress (ares prints COMM4 each second) */
    if (r->frame == frames_to_run - 1) {                      /* the last frame's end: rt_pc prints the same two */
        ticks_end = gTicks;                                   /* (the run's time: the hashes not counted) */
        hash_stack = rt_hash(r, 1); hash = rt_hash(r, 0);
    }
    t_last = frt();                                           /* (the hash not counted) */
}

#ifdef RT_DIGEST
/* the validation build (make RT_DIGEST=1, docs/20): each wait's state hash, as rt_pc prints them ("idle"), folded
   into one digest (FNV-1a over the hashes) - shown at the end and left in COMM8 instead of the mean */
static uint32_t digest = 2166136261u, idles_hashed;
#ifdef RT_POOL
static uint32_t pool_fail;                                    /* (the write-backs refused: pool_wb) */
#endif
static void on_idle_digest(Rt *r)
{
    const uint32_t h = rt_hash(r, 0);
    for (int k = 0; k < 4; k++) { digest ^= (h >> (8 * k)) & 0xFF; digest *= 16777619u; }
#ifdef DIGEST_STOP
    if (idles_hashed == DIGEST_STOP) {                        /* (DIAG, docs/71: the hashed state at that wait, over the hot
                                                                 code - run no more - for ares's --dump-sdram; then stop) */
        volatile uint8_t *o = (volatile uint8_t *)0x2600B000;
        o[0] = 'D'; o[1] = 'G'; o[2] = 'S'; o[3] = 'T'; o += 16;
        for (int i = 0; i < 8192; i++) *o++ = r->base_ram[i];
        const uint8_t *q = (const uint8_t *)r->vdc.vram; for (int i = 0; i < 65536; i++) *o++ = q[i];
        q = (const uint8_t *)r->vdc.sat; for (int i = 0; i < 512; i++) *o++ = q[i];
        q = (const uint8_t *)r->vdc.color; for (int i = 0; i < 1024; i++) *o++ = q[i];
        for (int b = 0x68; b < 0x88; b++) {                   /* (each RAM bank's FNV-1a, the bank's address, then the
                                                                 bank DIGEST_BANK whole) */
            uint32_t f = 2166136261u; const uint8_t *k = r->bank[b];
            for (int i = 0; i < 8192; i++) { f ^= k[i]; f *= 16777619u; }
            const uint32_t a = (uint32_t)(uintptr_t)k;
            *o++ = (uint8_t)(f >> 24); *o++ = (uint8_t)(f >> 16); *o++ = (uint8_t)(f >> 8); *o++ = (uint8_t)f;
            *o++ = (uint8_t)(a >> 24); *o++ = (uint8_t)(a >> 16); *o++ = (uint8_t)(a >> 8); *o++ = (uint8_t)a;
        }
#ifdef DIGEST_BANK
        { const uint8_t *k = r->bank[DIGEST_BANK]; for (int i = 0; i < 8192; i++) *o++ = k[i]; }
#endif
#ifdef RT_POOL
        { const uint32_t q4[4] = { (uint32_t)rt_pool_takes, (uint32_t)rt_pool_wbs, pool_fail, (uint32_t)(uintptr_t)r->bank[0x6A] };
          for (int i = 0; i < 4; i++) { *o++ = (uint8_t)(q4[i] >> 24); *o++ = (uint8_t)(q4[i] >> 16); *o++ = (uint8_t)(q4[i] >> 8); *o++ = (uint8_t)q4[i]; } }
#endif
        COMM8_32 = h; cd_status(0x4B10); while (1) { }
    }
#endif
#ifdef DIGEST_LOG
    if (idles_hashed < 12000) ((volatile uint32_t *)0x24014000)[idles_hashed] = h;   /* (DIAG, docs/71: each wait's hash, in
                                                                 the frame buffer past the picture; to SDRAM at the end) */
#endif
    idles_hashed++;
}
#endif
#ifdef SPR_DRAW
/* the sprites drawn at each display start (make SPR=1, docs/56): into the buffer not shown - always the same one here,
   as the speed test does not swap (its cost, not its picture: the picture is the paced build's) */
static uint32_t spr_ticks;                                    /* (the drawing's time, FRT ticks of 32 clocks) */
static uint16_t frt_(void) { const uint8_t h = SH2_FRT_FRCH; const uint8_t l = SH2_FRT_FRCL; return (uint16_t)(h << 8 | l); }
#ifndef SPR_PACE
#ifdef PROF_LOG
static void draw_hook(V32 *v) { const uint32_t a = wdt_now(); spr_frame(v, 0); prof_draw += wdt_now() - a; }
#else
static void draw_hook(V32 *v) { const uint16_t a = frt_(); spr_frame(v, 0); spr_ticks += (uint16_t)(frt_() - a); }
#endif
#else
/* PACE=1 (docs/57): one PC Engine picture a 32X refresh, as docs/08's motion test. At each display start: wait for the
   swap asked for last time (the picture before is on screen from that vblank) and write its colours then; take this
   picture's sprite colours; draw it into the buffer not shown, its number (9 bits) in the left border; ask for the
   swap. The colours: entry p * 16 + i is the PC Engine's sprite colour p, i; 16 and 32 (never drawn: pixel 0) the
   border's black and the number's white. ares's screenshots against rt_pc RUN_SPR_DUMP: tools/m3_sprcheck.py */
#ifdef BG2_DRAW
#include "rt_bg2.h"
/* BG=1 (docs/65): the background on the Genesis. rt_bg2 writes each picture's list into the frame buffer's spare
   part; command 79 (FBVDP) runs it on the 68000 while the SH2 waits (the frame buffer is the 68000's then: FM), and
   its kept runs - the scroll, the colours - are committed after the swap, from the vertical blank's interrupt
   (op 1: the 68000's own RAM, no frame buffer). bg2_wait: a commit still under way before the next command */
static Bg2 bg2;
static volatile int bg2_given;                                /* (the frame buffer is the 68000s: op 0 or the commit) */
static uint32_t bg2_sent, bg2_words, bg2_fail, bg2_late;
static volatile int bg2_pairs;                                /* (the picture's list has pairs: op 1 after its swap) */     /* (late: blanks the list was still running at) */
static void bg2_wait(void);
static int bg2_run(uint32_t off)                              /* a list at off in the buffer seen: 1 done */
{
    bg2_wait();
    volatile uint8_t *fm = (volatile uint8_t *)0x20004000;
    *fm = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }          /* (the frame buffer to the 68000) */
    MARS_SYS_COMM2 = 0; COMM8_32 = off; COMM12_16 = 0xFFFF;
    const int ok = cd_cmd(79) && COMM12_16 == 1;
    *fm = 0x80; while (!(MARS_SYS_INTMSK & 0x8000)) { }       /* (and back) */
    return ok;
}
/* op 2 / 3: the picture's list, the 32X's swap to frame buffer op - 2, the kept runs at its vblank; op 1 (the commit,
   from the vertical blank's interrupt once the swap has been): the tables' pairs into the buffer the SH2 draws in
   next. Either way the frame buffer is the 68000's until bg2_take; nothing touches it, the 32X's registers or its
   palette meanwhile (the game's code does not; draw_hook and pace_vbi take it back first) */
static void bg2_send(uint32_t off, int op)                    /* op 2 / 3, not waited for: bg2_take waits */
{
    bg2_wait();
    *(volatile uint8_t *)0x20004000 = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }
    bg2_given = 1;
    MARS_SYS_COMM2 = (short)op; COMM8_32 = off; COMM12_16 = 0xFFFF; MARS_SYS_COMM0 = 79;
}
static void bg2_commit(void)
{
    if (MARS_SYS_COMM0 != 0) return;
    *(volatile uint8_t *)0x20004000 = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }
    bg2_given = 1;
    MARS_SYS_COMM2 = 1; MARS_SYS_COMM0 = 79;
}
static void bg2_take(void)
{
    bg2_wait();
    if (bg2_given) { *(volatile uint8_t *)0x20004000 = 0x80; while (!(MARS_SYS_INTMSK & 0x8000)) { } bg2_given = 0; }
}
#ifdef SEC_BG
static void pic_extras(const V32 *v, uint32_t num);
#ifdef SEC_EARLY
/* EARLY (docs/113, ENG=1 with BG2_SDRAM): the job is given as soon as the engine's picture is copied - before the
   master waits for the swap of the picture before, while the 68000 still has the frame buffer and runs that picture's
   list. So the list is made in SDRAM (bg2's buffers point there: with BG2_SDRAM only the list is in them) and the
   secondary copies it into the frame buffer once the master has the buffer back (SEC_FBOK: the job's number). The
   sprite colours and the number (pic_extras) are the master's again: pace_vbi reads cram_pend at that swap */
static uint16_t bg2_sdlist[BG2_LIST_WORDS + 16] __attribute__((aligned(16)));
static volatile uint32_t sec_fbok_;
#define SEC_FBOK (*(volatile uint32_t *)((uintptr_t)&sec_fbok_ | 0x20000000))
static void sec_list_copy(uint32_t j, int n)
{
    while (SEC_FBOK != j) { CDG_SPIN(0x121); for (int i = 0; i < 64; i++) __asm__ volatile(""); }   /* (docs/116: a read past the cache
                                                     each 64 steps, not each step - the bus is the master's meanwhile) */
    const uint32_t *s = (const uint32_t *)bg2_sdlist; volatile uint32_t *d = (volatile uint32_t *)(0x24000000u + BG2_LIST);
    for (int i = 0; i < (n + 1) >> 1; i++) d[i] = s[i];
}
#endif
static int sec_bg_job(const V32 *v, int buf) {
#ifndef SEC_EARLY
    pic_extras(v, SEC_PN);                                    /* (measured: the master's is the longer side) */
#endif
    const int n = bg2_frame(&bg2, v, buf);
#ifdef DX_ENGINE
    return (bg2.jn ? n | 0x8000 : n) | (bg2.late ? 0x4000 : 0); }   /* (docs/115: the list not all of it) */
#else
    return bg2.jn ? n | 0x8000 : n; }
#endif
#ifdef BG2_MORE
/* Gate of Thunder docs/55: bg2_frame's list is full at ~150 tiles, and a new screen has up to 900: on the console (~15
   pictures a second) it was seen being made for half a second, top to bottom (the owner's videos). When more than 64
   entries are left, the list goes on in the frame buffer (the secondary has it: the copy is done) up to GOT_MORE_WORDS -
   a screen's worth; command 79 runs a list of any length, the 68000 for a few frames more, and the screen is whole in
   that one picture. Such pictures may follow each other for GOT_MORE_RUN blanks (1.5 s: a stage's fade in is 0.6 s of
   colours placed again step after step), then none for GOT_MORE_REST: colours that would place themselves again
   picture after picture must not slow the play (none seen in stage 1 - its merge tries a pack every 64 pictures, one
   long list each) */
#define GOT_MORE_WORDS 16000
#define GOT_MORE_RUN 90
#define GOT_MORE_REST 60
/* Sapphire docs/82: a picture with no sprite on the screen (the intro's ship is all background; its CR has the sprite
   bit on all the same) */
static int sap_nospr(const V32 *v)
{
    for (int i = 0; i < 64; i++) {
        const int y = v->sat[4 * i] & 0x3FF, x = v->sat[4 * i + 1] & 0x3FF;
        if (y > 0 && y < 64 + 240 && x > 0 && x < 32 + 256 + 32) return 0;
    }
    return 1;
}
static int sec_bg_more(const V32 *v, int n)
{
    static uint32_t t_run, t_rest; static uint8_t in_run, in_rest;
    const uint32_t now = *(volatile uint32_t *)((uintptr_t)&gTicks | 0x20000000);
    /* (Sapphire docs/82: no sprite on the screen - nothing played to slow, so no run limit and no rest: the intro's ship
       changes the whole screen for over 1.5 s, and in the rest that followed the plane fell 15-20 frames behind, half
       sent - the console's blocks and two poses at once) */
#ifdef SAP_REPL
    /* (docs/86: palettes placed again - the rest of their entries now, whatever the pace: on the console the rest went a
       picture at a time, the new tiles in the old colours or the old in the new, ~8 frames of orange and white walls) */
    extern int bg2_replaced;
    const int free_run = sap_nospr(v) || bg2_replaced;
    if (in_rest && !free_run) { if (now - t_rest < GOT_MORE_REST) return n; in_rest = 0; }
    if (bg2.ndirty <= (bg2_replaced ? 0 : 64)) { in_run = 0; return n; }
#else
    const int free_run = sap_nospr(v);
    if (in_rest && !free_run) { if (now - t_rest < GOT_MORE_REST) return n; in_rest = 0; }
    if (bg2.ndirty <= 64) { in_run = 0; return n; }
#endif
    if (!in_run) { in_run = 1; t_run = now; }
    else if (!free_run && now - t_run > GOT_MORE_RUN) { in_run = 0; in_rest = 1; t_rest = now; return n; }
    TR(7, bg2.ndirty);
    const int m = bg2_more(&bg2, v, (uint16_t *)0x24000000, GOT_MORE_WORDS);
    TR(8, m);
    (*(volatile uint32_t *)((uintptr_t)&got_more_n | 0x20000000))++;
    return (m & 0x3FFF) | (bg2.late ? 0x4000 : 0);
}
#endif
#endif
static void bg2_setup(void)
{   /* the Genesis for it (rt_bg2.h's map): display off, plane A and B at 0xC000 (B: the same map under A, the same
       scroll), the sprite table 0xF000 (sprite 0: off), the H scroll table 0xE000 (one value: full-screen), 64 x 64
       cells, no window, the backdrop palette 0 colour 0 (black), H40, increment 2; then the display on. The 32X's
       colour 0 see-through; its borders (x 0-31, 288-319: the PC Engine shows 256) black, in both buffers */
    volatile uint16_t *L = (volatile uint16_t *)(0x24000000 + BG2_LIST); int n = 0;
    static const uint16_t regs[] = { 0x8134, 0x8230, 0x8406, 0x8578, 0x8D38, 0x8B00, 0x9011, 0x9100, 0x9200, 0x8700, 0x8C81, 0x8F02 };
    L[n++] = (uint16_t)(0x1000 | (sizeof regs / 2)); for (unsigned i = 0; i < sizeof regs / 2; i++) L[n++] = regs[i];
    L[n++] = 0x1002; L[n++] = 0x7000; L[n++] = 0x0003; L[n++] = 0x2004; L[n++] = 0; L[n++] = 0; L[n++] = 0; L[n++] = 0;   /* SAT 0xF000 */
    L[n++] = 0x1002; L[n++] = 0x6000; L[n++] = 0x0003; L[n++] = 0x2002; L[n++] = 32; L[n++] = 32;                         /* H scroll */
    L[n++] = 0x1002; L[n++] = 0x4000; L[n++] = 0x0010; L[n++] = 0x2002; L[n++] = 0; L[n++] = 0;                             /* VSRAM */
    L[n++] = 0x1002; L[n++] = 0xC000; L[n++] = 0x0000; L[n++] = 0x2001; L[n++] = 0;                                         /* CRAM 0 */
    L[n++] = 0x1002; L[n++] = 0x4000; L[n++] = 0x0003; L[n++] = 0x2000 | 2048;                                            /* plane A: 0 */
    for (int i = 0; i < 2048; i++) L[n++] = 0;
    L[n++] = 0x1002; L[n++] = 0x5000; L[n++] = 0x0003; L[n++] = 0x2000 | 2048;
    for (int i = 0; i < 2048; i++) L[n++] = 0;
    L[n++] = 0x1001; L[n++] = 0x8174;                                                                                      /* display on */
    L[n++] = 0;
    if (!bg2_run(BG2_LIST)) { bg2_fail++; cd_status(0x4EE8); while (1) { } }
    volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
    MARS_VDP_DISPMODE = MARS_224_LINES | MARS_VDP_MODE_256 | MARS_VDP_PRIO_32X;   /* (the 32X in front: its colour 0
                                                                                  see-through, the rest over the plane) */
    while ((MARS_VDP_FBCTL & MARS_VDP_PEN) == 0) { }
    cram[0] = 0x8000;
#ifdef SEC_EARLY
    bg2_init(&bg2, bg2_sdlist - (BG2_LIST >> 1), bg2_sdlist - (BG2_LIST >> 1));   /* (the list in SDRAM: its offset as in a buffer) */
#else
    bg2_init(&bg2, (uint16_t *)0x24000000, (uint16_t *)0x24000000);
#endif
    for (int b = 0; b < 2; b++) {
        const int cur = MARS_VDP_FBCTL & MARS_VDP_FS;
        for (int y = 0; y < 224; y++) for (int k = 0; k < 160; k++) FB[0x100 + y * 160 + k] = (k < 16 || k >= 144) ? 0x1010 : 0;
        bg2_fill(&bg2, cur ^ 1); spr_last_clear(cur ^ 1);
        MARS_VDP_FBCTL = (uint16_t)(cur ^ 1); while ((MARS_VDP_FBCTL & MARS_VDP_FS) == cur) { }
    }
}
#endif
static uint16_t cram_shadow[256], cram_pend[256];
#ifdef BG2_MAPSIZE
#define CRAM_FIRST 0                                          /* (docs/108: colour 0, the backdrop, too) */
#else
#define CRAM_FIRST 1
#endif
static int pace_req = -1; static uint32_t pace_n, pace_last, pace_missed, pace_worst, pace_shown_at;
uint32_t pace_p;                                              /* (docs/109: the pace chosen, frames a picture) */
static volatile int pal_go = -1;                              /* (the buffer whose colours are in cram_pend) */
#ifdef LIST_TIMES
/* DIAG (RTX=-DLIST_TIMES, docs/123): a picture's chain through the frame buffer, in watchdog ticks (4,096 clocks), 8
   words a picture in an SDRAM ring of 128 read from a dump: the list's words; from the blank that gave the frame buffer
   back to the master out of its wait, to pic_extras done, to the sprites drawn, to the list sent (the wait for the
   secondary); sent to the 68000's command seen done; done to the next blank */
#define LT_N 128
uint16_t lt_log[8 * LT_N]; uint32_t lt_i;
static volatile uint32_t lt_v, lt_s, lt_d; static uint32_t lt_w, lt_m[3];
#define LT_MARK(k) (lt_m[k] = wdt_now())
#define LT_POLL() do { if (lt_s && !lt_d && MARS_SYS_COMM0 == 0) lt_d = wdt_now(); } while (0)
#else
#define LT_POLL() do { } while (0)
#define LT_MARK(k) do { } while (0)
#endif
static void bg2_wait(void) { for (int n = 0; n < 2000000 && MARS_SYS_COMM0 != 0; n++) { LT_POLL(); CDG_SPIN(0x13); } }
static int pal_dirty;                                         /* (cram_pend differs from what the 32X has) */
#define PAL_DIRTY (*(volatile int *)((uintptr_t)&pal_dirty | 0x20000000))   /* (SEC=2: the secondary's: past the cache) */
/* the colours at the vblank the picture comes on in, however late the next drawing is */
#ifdef BG2_DRAW
/* BG=1 (docs/65, docs/66): the list goes as command 79 op 2 / 3, so the 68000 itself asks for the 32X's swap when the
   list has run and writes the kept runs (the scroll, the background's colours) from its vblank interrupt at the vblank
   the swap shows at: the same line as the 32X's picture, however late the Sub-CPU is. Here, in the blank that shows
   it: the sprites' colours, then op 1, the tables' pairs into the buffer drawn in next. A list still running, or a
   swap not yet shown: the next blank (the 68000's FBCTL write takes effect there) */
#if defined(DX_ENGINE) && defined(GOT_MENU)
static uint8_t gm_pal; static void gm_colours(void);          /* (menu.c, docs/56) */
#endif
static void pace_vbi(void)
{
    if (pal_go < 0) return;
#ifdef RT_CD_RING
    if (cdr_busy) { bg2_late++; return; }                     /* (a sector read under way: the COMM registers are its) */
#endif
    if (MARS_SYS_COMM0 != 0) {                                /* (the command not answered yet: the frame buffer the 68000's) */
        if (PAL_DIRTY && (uint16_t)MARS_SYS_COMM10 == (uint16_t)(0xFB00 | pal_go))
            for (int n = 0; n < 12000 && MARS_SYS_COMM0 != 0; n++) { }   /* (the swap asked for before this blank: it
                                                                 is at this blank, the sprites' new colours must be too -
                                                                 wait for the command's end, docs/68) */
        if (MARS_SYS_COMM0 != 0) { bg2_late++; return; }      /* (else its swap is at a later blank: a list that ends in
                                                                 a blank waits for the display first) */
    }
    bg2_take();                                               /* (the frame buffer back) */
    if ((MARS_VDP_FBCTL & MARS_VDP_FS) != pal_go) { bg2_late++; return; }
    if (PAL_DIRTY) {
        volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
        const volatile uint16_t *pend = (const volatile uint16_t *)((uintptr_t)cram_pend | 0x20000000);
        for (int i = CRAM_FIRST; i < 256; i++) if ((i & 15 || !i) && pend[i] != cram_shadow[i]) cram[i] = cram_shadow[i] = pend[i];
        PAL_DIRTY = 0;
    }
#if defined(DX_ENGINE) && defined(GOT_MENU)
    if (gm_pal) { gm_pal = 0; gm_colours(); }                 /* (docs/56: the menu's four colours) */
#endif
    if (bg2_pairs) bg2_commit();                              /* (op 1 only for pairs: the kept runs are the 68000's) */
#ifdef LIST_TIMES
    { const uint32_t t = wdt_now();
      if (lt_s && lt_d) { uint16_t *e = lt_log + 8 * (lt_i++ & (LT_N - 1));
          e[0] = (uint16_t)lt_w; e[1] = (uint16_t)(lt_m[0] - lt_v); e[2] = (uint16_t)(lt_m[1] - lt_m[0]);
          e[3] = (uint16_t)(lt_m[2] - lt_m[1]); e[4] = (uint16_t)(lt_s - lt_m[2]); e[5] = (uint16_t)(lt_d - lt_s);
          e[6] = (uint16_t)(t - lt_d); e[7] = 0; }
      lt_v = t; lt_s = 0; lt_d = 0; }
#endif
    pal_go = -1;
}
/* GoT docs/41, Dracula X v19 (its docs/172): the wait for a picture's swap, with a way out. The 68000 writes the swap
   itself after an op 2 / 3 list; pace_vbi sees it and clears pal_go. On the console Dracula X stopped in such a wait
   ("JUST A MOMENT", the System Card's screen): a swap that never came. After half a second with the command answered
   and the frame buffer back, the SH2 asks for the swap itself (it shows at the next blank) and counts it. */
uint32_t pal_fixed, pal_stuck;
static void bg2_take(void);
static void pal_wait(int where)
{
    uint32_t t0 = gTicks;
    while (pal_go >= 0) {
        LT_POLL(); CDG_SPIN(where);
        if (gTicks - t0 > 30) {
            t0 = gTicks;
            if (MARS_SYS_COMM0 != 0) { pal_stuck++; CRUMB_M(0x1E); continue; }   /* (the command itself unanswered: not ours to mend) */
            bg2_take();
            const int want = pal_go;
            if (want >= 0 && (MARS_VDP_FBCTL & MARS_VDP_FS) != want) { MARS_VDP_FBCTL = (uint16_t)want; pal_fixed++; CRUMB_M(0x1F); }
        }
    }
}
#else
#define pal_wait(w) do { while (pal_go >= 0) { } } while (0)
static void pace_vbi(void)
{
    if (pal_go < 0 || (MARS_VDP_FBCTL & MARS_VDP_FS) != pal_go) return;
    TR(6, pal_go);
    volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
    for (int i = 1; i < 256; i++) if ((i & 15) && cram_pend[i] != cram_shadow[i]) cram[i] = cram_shadow[i] = cram_pend[i];
    pal_go = -1;
}
#endif
static const uint8_t c5[8] = { 0, 4, 9, 13, 18, 22, 27, 31 };   /* (tools/m1b_motion.py c32word: v * 255 / 7, top 5 bits) */
/* the picture's sprite colours (cram_pend, pal_dirty) and its number in the left border - the master's, or with SEC=2
   the secondary's (the master reads cram_pend and pal_dirty past its cache then: pace_vbi) */
#ifdef DX_ENGINE
/* docs/114: the sprites behind the background (SAT attribute bit 7 clear) - shown only where the plane is colour 0.
   The 32X in front (PRIO_32X), a colour with bit 15 set goes behind the Genesis' plane except where the plane is
   see-through: so a back sprite's palette is drawn with its colours | 0x8000. eng_picture's spr_prio: palette q
   (spr_thr's bit q) shows sprite palette spr_srcp[q] that way - q itself when no front sprite uses q, else a palette
   no sprite uses this picture (the back sprites' attribute changed to it) */
static uint16_t spr_thr; static uint8_t spr_srcp[16];
#ifdef BG2_X32
/* Gate of Thunder docs/60: the background's palettes the 32X draws (rt_bg2.c BG2_X32, bgx.c) - bgx_set: this
   picture's; palette p's cells are drawn in 32X palette bgx_base[p] / 16, one no sprite uses this picture
   (eng.c bgx_assign, at pic_extras - after the blank: the secondary has mostly chosen for this picture by then);
   bgx_q[q]: the background palette + 1 that 32X palette q shows, 0 the sprites'; bgx_taken: the sprites' palettes */
static uint16_t bgx_set, bgx_taken; static uint8_t bgx_base[16], bgx_q[16];
static void bgx_assign(void);
static void bgx_after(const V32 *v, int buf);
#define BGX_AFTER(v, buf) bgx_after(v, buf)
#endif
#endif
#if defined(DX_ENGINE) && defined(SEC_EARLY) && defined(BG2_MAPSIZE)
#define PIC_AHEAD
/* docs/123: the colours worked out before the blank (pic_ahead, while the master waits for it), only compared and put
   in cram_pend after it - pace_vbi reads cram_pend at that blank, for the picture before */
static uint16_t cram_next[256];
static void pic_ahead(const V32 *v)
{
    const int bgoff = !(v->t.CR & 0x80); const unsigned c0 = v->color[bgoff ? 0x100 : 0];
    cram_next[0] = (uint16_t)((bgoff ? 0 : 0x8000) | c5[c0 & 7] << 10 | c5[(c0 >> 6) & 7] << 5 | c5[(c0 >> 3) & 7]);
    for (int i = 1; i < 256; i++) if (i & 15) {
        const int q = i >> 4, th = spr_thr >> q & 1;
        const unsigned c = v->color[256 + (th ? spr_srcp[q] * 16 + (i & 15) : i)];
        cram_next[i] = (uint16_t)((th ? 0x8000 : 0) | c5[c & 7] << 10 | c5[(c >> 6) & 7] << 5 | c5[(c >> 3) & 7]);
    }
}
#endif
static void pic_extras(const V32 *v, uint32_t num)
{
    int pd = 0;
#ifdef PIC_AHEAD
    (void)v;
    for (int i = 0; i < 256; i++) if (!i || (i & 15)) { cram_pend[i] = cram_next[i]; pd |= cram_next[i] != cram_shadow[i]; }
#else
#ifdef BG2_MAPSIZE
    {   /* docs/108: the backdrop - the PC Engine's colour 0 - is the 32X's colour 0 (its pixels see-through, the
           Genesis' own backdrop never shows through the 32X's), with the see-through bit */
#ifdef DX_ENGINE
        /* docs/115: the background off (CR bit 7 clear) - the PC Engine shows colour 0x100 where no sprite is, over the
           whole picture (Mednafen's VDC fill, and its burst mode with the sprites off too): the 32X's colour 0 is that
           colour, opaque, over the plane */
        const int bgoff = !(v->t.CR & 0x80); const unsigned c = v->color[bgoff ? 0x100 : 0];
        cram_pend[0] = (uint16_t)((bgoff ? 0 : 0x8000) | c5[c & 7] << 10 | c5[(c >> 6) & 7] << 5 | c5[(c >> 3) & 7]);
#else
        const unsigned c = v->color[0];
        cram_pend[0] = (uint16_t)(0x8000 | c5[c & 7] << 10 | c5[(c >> 6) & 7] << 5 | c5[(c >> 3) & 7]);
#endif
        pd |= cram_pend[0] != cram_shadow[0];
    }
#endif
    for (int i = 1; i < 256; i++) if (i & 15) {
#ifdef DX_ENGINE
        const int q = i >> 4, th = spr_thr >> q & 1;
        const unsigned c = v->color[256 + (th ? spr_srcp[q] * 16 + (i & 15) : i)];
        cram_pend[i] = (uint16_t)((th ? 0x8000 : 0) | c5[c & 7] << 10 | c5[(c >> 6) & 7] << 5 | c5[(c >> 3) & 7]);
#else
        const unsigned c = v->color[256 + i];
        cram_pend[i] = (uint16_t)(c5[c & 7] << 10 | c5[(c >> 6) & 7] << 5 | c5[(c >> 3) & 7]);
#endif
        pd |= cram_pend[i] != cram_shadow[i];
    }
#endif
#if defined(DX_ENGINE) && defined(BG2_X32)
    /* docs/60: the 32X palettes that show a background palette this picture - its 15 colours, in front of the plane */
    bgx_assign();
    for (int q = 0; q < 16; q++) if (bgx_q[q]) { const uint16_t *bc = v->color + (bgx_q[q] - 1) * 16;
        for (int i = 1; i < 16; i++) { const unsigned c = bc[i];
            const uint16_t w = (uint16_t)(c5[c & 7] << 10 | c5[(c >> 6) & 7] << 5 | c5[(c >> 3) & 7]);
            cram_pend[16 * q + i] = w; pd |= w != cram_shadow[16 * q + i]; } }
#endif
    pal_dirty = pd;
#ifndef DX_CONDIAG
    for (int bit = 0; bit < 9; bit++) {                       /* (the number: blocks at x 4-27, 12 lines each) */
        const uint16_t w = (num >> bit) & 1 ? 0x2020 : 0x1010;
        for (int y = bit * 16; y < bit * 16 + 12; y++) for (int x = 2; x < 14; x++) FB[0x100 + y * 160 + x] = w;
    }
#else
    (void)num;                                                /* (docs/128: not over the diagnostic's text, x 8 on; the
                                                                 state's PICS counts the pictures) */
#endif
}
#ifdef SEC_TIMES
/* DIAG (RTX=-DSEC_TIMES, docs/66): where a picture's time goes, in watchdog ticks (4,096 clocks), summed over the run
   (read from an SDRAM dump): [0] the game from one display start to the next, [1] waiting for the picture before to
   be shown, [2] the background's list (the master), [3] then waiting for the secondary's sprites, [4] sending the
   list, [5] pictures, [6] hook-to-hook over one refresh's ticks */
uint32_t sec_t[24]; static uint32_t sec_last;   /* (docs/123: [16] the sprites' cells converted ahead, [17] the wait for the swap, [18] the next picture's reads, [19] then the wait for the secondary, [20] the picture applied or read, [21] the verify) */
#define SEC_X(i, stmt) do { const uint32_t x_ = wdt_now(); stmt; sec_t[i] += wdt_now() - x_; } while (0)
#define SEC_T(i, a) do { const uint32_t n_ = wdt_now(); sec_t[i] += n_ - (a); (a) = n_; } while (0)
#else
#define SEC_T(i, a) do { } while (0)
#define SEC_X(i, stmt) do { stmt; } while (0)
#endif
#ifdef DX_PLAY
/* PLAY=1 (docs/70): the game played with the controller, and a menu over it. The pad comes each picture through the
   stack's command 48 at the one moment nothing else is under way (the picture before shown, the frame buffer back:
   draw_hook), and goes to the game as the libretro mask at its next frame's end (rt_pad_live). Start opens the menu:
   the game waits inside draw_hook while the 32X layer shows the menu over the Genesis' background (each refresh an
   empty command 79 list for the swap). LEVEL SELECT starts another stage's program (chain.s), LIVES sets the game's
   rest count ($008D and its HUD copy $1616, BCD), CREDITS. A stage switch carries the lives through the 32X's
   palette (entries 0xD0-0xF0, which the sprites never use) */
#ifndef DX_STAGE
#define DX_STAGE 4
#endif
#define DX_FILE_ROM(s) (103 + 3 * (s))                         /* (dxspeed/game_files.h: S<s>ROM, S<s>BLK, S<s>STA) */
#define PLAY_MAGIC 0x4C56
#define M_TXT 0x20                                            /* (white: the number's colour) */
#define M_HI 0x30                                             /* (colours 0x30-0x50: index 0 of sprite palettes 3-5, */
#define M_DIM 0x40                                            /*  never drawn, never written by pace_vbi) */
#define M_BOX 0x50
extern int SetSH2SR(int level);
extern const uint8_t dx_chain_blob[], dx_chain_sec[], dx_chain_end[];
#define CHAIN_AT 0x2603F440u
static uint8_t *play_ram;                                     /* (the game's base RAM: main) */
static uint16_t pad_was;
static int play_lives = 3, play_open = 1;                     /* (open: the menu at the first picture, at power-on) */
static uint32_t pad_mask(uint16_t p)                          /* B: II (attack), C: I (jump), A: RUN, X Y Z MODE: SELECT */
{
    uint32_t m = 0;
    if (p & SEGA_CTRL_B) m |= 1u << 0;
    if (p & SEGA_CTRL_C) m |= 1u << 8;
    if (p & SEGA_CTRL_A) m |= 1u << 3;
    if (p & (SEGA_CTRL_X | SEGA_CTRL_Y | SEGA_CTRL_Z | SEGA_CTRL_MODE)) m |= 1u << 2;
    if (p & SEGA_CTRL_UP) m |= 1u << 4;
    if (p & SEGA_CTRL_DOWN) m |= 1u << 5;
    if (p & SEGA_CTRL_LEFT) m |= 1u << 6;
    if (p & SEGA_CTRL_RIGHT) m |= 1u << 7;
    return m;
}
static void lives_set(int n) { const uint8_t b = (uint8_t)((n / 10) << 4 | n % 10); play_ram[0x8D] = b; play_ram[0x1616] = b; }
static void m_fill(int x0, int y0, int x1, int y1, uint8_t c)  /* (x0, x1 even) */
{
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x += 2) FB[0x100 + y * 160 + (x >> 1)] = (uint16_t)(c << 8 | c);
}
static void m_text(int x, int y, const char *t, uint8_t c)    /* (x even) */
{
    for (; *t; t++, x += 8) {
        int ch = (uint8_t)*t; if (ch < 32 || ch > 127) ch = '?';
        const unsigned char *g = font8x8[ch - 32];
        for (int r = 0; r < 8; r++) for (int b = 0; b < 8; b += 2)
            FB[0x100 + (y + r) * 160 + ((x + b) >> 1)] = (uint16_t)(((g[r] & (0x80 >> b)) ? c : M_BOX) << 8 | ((g[r] & (0x40 >> b)) ? c : M_BOX));
    }
}
static void m_mid(int y, const char *t, uint8_t c) { m_text((160 - 4 * (int)strlen(t)) & ~1, y, t, c); }
static void m_clear(void)                                     /* the buffer drawn in: no sprite, nothing remembered */
{
    m_fill(32, 0, 288, 224, 0); spr_last_clear((MARS_VDP_FBCTL & MARS_VDP_FS) ^ 1);
}
static void m_show(void)                                      /* the buffer drawn in on screen at the next blank */
{
    const int b = (MARS_VDP_FBCTL & MARS_VDP_FS) ^ 1;
    FB[BG2_LIST >> 1] = 0; bg2_pairs = 0;
    bg2_send(BG2_LIST, 2 + b); pace_req = b; pal_go = b;
    pal_wait(0x12);
    bg2_take();
}
static char *m_num(char *d, int v) { if (v >= 10) *d++ = (char)('0' + v / 10); *d++ = (char)('0' + v % 10); *d = 0; return d; }
static void play_chain(int s)                                 /* (docs/70: never returns) */
{
    volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
    cram[0xF0] = PLAY_MAGIC; cram[0xE0] = (uint16_t)play_lives; cram[0xD0] = (uint16_t)s;
    for (int k = 0; k < 2; k++) {
        m_fill(0, 0, 320, 224, 0x10); m_fill(48, 96, 272, 128, M_BOX);   /* (opaque black over the Genesis: the loads'
                                                                 progress text goes onto its plane meanwhile) */
        char t[20] = "LOADING STAGE "; m_num(t + 14, s); m_mid(108, t, M_TXT); m_show();
    }
    SetSH2SR(15);
    const uint32_t *a = (const uint32_t *)dx_chain_blob; volatile uint32_t *d = (volatile uint32_t *)CHAIN_AT;
    for (unsigned i = 0; i < (unsigned)(dx_chain_end - dx_chain_blob + 3) / 4; i++) d[i] = a[i];
    SEC_JOB = 0xFFFFFFFFu;                                    /* (the secondary to its park in the blob) */
    volatile uint32_t *parked = (volatile uint32_t *)(CHAIN_AT + (uint32_t)(dx_chain_end - dx_chain_blob) - 4);
    while (*parked != 1) { }
    ((void (*)(int))CHAIN_AT)(DX_FILE_ROM(s));
    while (1) { }
}
static const char *const credits[] = {
    "AKUMAJOU DRACULA X", "CHI NO RONDO", "(C) KONAMI 1993", "", "THE CD32X PORT:", "THE GAME'S OWN CODE,",
    "RECOMPILED FOR THE SH2", "CD32X BOOT STACK", "REFERENCE: MEDNAFEN", 0 };
static void menu(void)
{
    volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
    while (!(MARS_VDP_FBCTL & MARS_VDP_VBLK)) { }
    cram[M_HI] = 0x03FF; cram[M_DIM] = 0x4210; cram[M_BOX] = 0x2800;
    static const char *const rows[4] = { "CONTINUE", "LEVEL SELECT", "LIVES", "CREDITS" };
    int page = 0, row = 0, stage = DX_STAGE; const char *msg = 0;
    uint16_t was = cd_pad(0, 0);
    for (;;) {
        m_clear(); m_fill(48, 32, 272, 192, M_BOX);
        if (page == 0) {
            m_mid(40, "DRACULA X  CD32X", M_TXT); m_mid(56, "OPTIONS", M_DIM);
            for (int i = 0; i < 4; i++) {
                m_text(72, 80 + 16 * i, rows[i], i == row ? M_HI : M_TXT);
                if (i == 2) { char t[4]; m_num(t, play_lives); m_text(216, 80 + 16 * i, t, i == row ? M_HI : M_TXT); }
            }
        } else if (page == 1) {
            m_mid(40, "LEVEL SELECT", M_TXT);
            for (int i = 0; i < 9; i++) {
                char t[12] = "STAGE "; m_num(t + 6, i);
                m_text(104, 56 + 11 * i, t, i == stage ? M_HI : M_TXT);
                if (i == DX_STAGE) m_text(176, 56 + 11 * i, "*", M_DIM);
            }
        } else {
            for (int i = 0; credits[i]; i++) m_mid(40 + 12 * i, credits[i], M_TXT);
        }
        if (msg) m_mid(160, msg, M_HI);
        m_mid(176, "PORTED BY MICRONUT99", M_TXT);
        m_show();
        const uint16_t p = cd_pad(0, 0), k = (uint16_t)(p & ~was); was = p;
        if (k) msg = 0;
        const int ok = (k & (SEGA_CTRL_A | SEGA_CTRL_C | SEGA_CTRL_START)) != 0, back = (k & SEGA_CTRL_B) != 0;
        if (page == 0) {
            if (k & SEGA_CTRL_UP) row = (row + 3) & 3;
            if (k & SEGA_CTRL_DOWN) row = (row + 1) & 3;
            if (row == 2 && (k & (SEGA_CTRL_LEFT | SEGA_CTRL_RIGHT | SEGA_CTRL_A | SEGA_CTRL_C))) {
                play_lives += (k & SEGA_CTRL_LEFT) ? -1 : 1;
                if (play_lives < 1) play_lives = 99; if (play_lives > 99) play_lives = 1;
                lives_set(play_lives);
            } else if (back || (ok && row == 0)) break;
            else if (ok && row == 1) page = 1;
            else if (ok && row == 3) page = 2;
        } else if (page == 1) {
            if (k & SEGA_CTRL_UP) stage = stage ? stage - 1 : 8;
            if (k & SEGA_CTRL_DOWN) stage = stage < 8 ? stage + 1 : 0;
            if (back) page = 0;
            else if (ok) { if (cd_open(DX_FILE_ROM(stage)) > 0) play_chain(stage); msg = "NOT ON THIS DISC"; cd_error_clear(); }
        } else if (back || ok) page = 0;
    }
    for (int k = 0; k < 2; k++) { m_clear(); m_show(); }      /* (both buffers empty: the game draws everything again) */
    m_clear();
    pad_was = was; rt_pad_live = (int32_t)pad_mask(was);
    pace_last = gTicks;
}
static void play_pad(void)                                    /* (draw_hook: the picture before shown, nothing under way) */
{
    if (play_open) { play_open = 0; menu(); return; }
    const uint16_t p = cd_pad(0, 0), k = (uint16_t)(p & ~pad_was); pad_was = p;
    rt_pad_live = (int32_t)pad_mask(p);
    if (k & SEGA_CTRL_START) menu();
}
#endif
#ifdef DX_ENGINE
static int eng_prefetch(void);
#ifdef GOT_MENU
#include "menu.c"                                          /* (docs/56: the options menu's picture) */
#endif
#endif
#ifndef BGX_AFTER
#define BGX_AFTER(v, buf) ((void)0)
#endif
#ifdef DX_ENGINE
static void eng_bands_send(void);                             /* (docs/67: eng.c) */
#ifdef SAP_LISTVS
static int eng_bands_list(volatile uint16_t *d);             /* (docs/103: eng.c) */
#endif
#endif
static void draw_hook(V32 *v)
{
#ifdef SEC_TIMES
    uint32_t ta = wdt_now();
    if (sec_last) { sec_t[0] += ta - sec_last; sec_t[5]++; }
    { static uint32_t e0; if (e0 && ta - e0 > 94) sec_t[6]++; e0 = ta; }
#else
    uint32_t ta = 0;
#endif
#ifdef SEC_EARLY
    static uint32_t sec_n;
    const uint32_t job = ++sec_n << 1;                        /* (docs/113: given now - the list goes to SDRAM first) */
    SEC_V = v; SEC_PN = pace_n; SEC_JOB = job;
#endif
#ifdef PIC_AHEAD
    pic_ahead(v);                                             /* (docs/123: before the blank, off the frame buffer's time) */
#ifdef SPR_BIGCACHE
    SEC_X(16, TM(tm_prew, spr_prewarm(v)));
#endif
#endif
#ifdef DX_CONDIAG
    cdg_palgo = &pal_go;
#endif
    if (pace_req >= 0) {
#ifdef BG2_DRAW
        CRUMB_M(0x11);
        SEC_X(17, TM(tm_wswap, pal_wait(0x11)));                         /* (on screen, its colours in: pace_vbi saw the swap) */
        TR(3, 0);
        CRUMB_M(0x51);
        LT_MARK(0);
        bg2_take();                                           /* (the commit done, the frame buffer back) */
#ifdef DX_ENGINE
#ifndef SAP_LISTVS
        eng_bands_send();                                     /* (docs/67: this picture's V splits, after the one before is shown) */
#endif
#endif
        SEC_T(1, ta);
#else
        while ((MARS_VDP_FBCTL & MARS_VDP_FS) != pace_req || pal_go >= 0) { CDG_SPIN(0x15); }   /* (on screen, its colours in) */
#ifdef DX_CONDIAG
        if (cdg_tick) cdg_tick();                             /* (the last swap shown, none asked for: cd_both's two flips
                                                                 leave the screen where it is) */
#endif
#endif
        const uint32_t now = gTicks, took = now - pace_last; pace_last = now;
        if (took > 1) pace_missed += took - 1;
        if (took > pace_worst) pace_worst = took;
        pace_shown_at = now;
#ifdef DX_PLAY
        play_pad();
#endif
    } else pace_last = gTicks;
#if !defined(SEC_BG) || defined(SEC_EARLY)
    pic_extras(v, pace_n);
#endif
    LT_MARK(1);
#ifdef SPR_HUD
    rt_hud_cur = HUD_NEXT;                                    /* (docs/85: this picture's place for the HUD, the
                                                                 secondary's choice at its last list's end) */
    __asm__ volatile("" : : : "memory");
#endif
    const int cur = MARS_VDP_FBCTL & MARS_VDP_FS;
#ifdef SEC_EARLY
    SEC_FBOK = job;                                           /* (the frame buffer is the SH2s': the list may go in) */
#if defined(DX_ENGINE) && defined(GOT_MENU)
    if (gm_wipe_n) { gm_wipe_n--; gm_wipe(cur ^ 1); }         /* (docs/56: the menu's picture off this buffer, the sprites all drawn again) */
    if (gm_open) gm_draw(); else { spr_frame(v, cur ^ 1); BGX_AFTER(v, cur ^ 1); if (gm_banner) gm_note(); }
#if defined(SAP_TRACE) && defined(BG2_X32)
    { extern uint32_t bgx_cells; TR(9, bgx_cells); }
#endif
#else
    spr_frame(v, cur ^ 1); BGX_AFTER(v, cur ^ 1);
#endif
    LT_MARK(2);
#elif defined(SPR_SEC)
    static uint32_t sec_n;
    const uint32_t job = (++sec_n << 1) | (uint32_t)(cur ^ 1);
    SEC_V = v;
#ifdef SEC_BG
    SEC_PN = pace_n;
#endif
    SEC_JOB = job;                                            /* (the sprites: the secondary, meanwhile the background) */
#ifdef SEC_BG
#ifdef SPR_SPLIT
    spr_frame_list(v, cur ^ 1);
    SEC_T(8, ta);
    SEC_NC = spr_ncmd; SEC_LIST = job;                        /* (the cells' list: the secondary draws its band) */
    SPR_DRAW_R(spr_cmd, spr_ncmd, cur ^ 1, 0, SPLIT_Y);
#else
    spr_frame(v, cur ^ 1);
#endif
#endif
#else
    spr_frame(v, cur ^ 1);
#endif
    pace_n++;
    SEC_T(7, ta);
#ifdef BG2_DRAW
    {
#ifdef SEC_BG
        SEC_T(2, ta);
#ifdef DX_ENGINE
        /* docs/123: the next picture's reads while the secondary works (Dracula X docs/122) - asked again while the master
           waits: v49 asked once, and with STEADY BLINK an odd frame (every other time) left the whole wait unused - in
           ares the master waited 10.6 ms a picture in stage 1 (42-95 ms in the slow ones) and then read for 6.6. At most
           three reads thrown away a picture (the game writing meanwhile) */
        {   int got = 0, bad = 0;
            while (SEC_DONE != job) {
                if (!got && bad < 3) { int r = 0; SEC_X(18, r = eng_prefetch()); if (r > 0) got = 1; else if (r < 0) bad++;
#ifdef SEC_TIMES
                    sec_t[r > 0 ? 13 : r < 0 ? 14 : 10]++;    /* (docs/123: filled / thrown away / nothing to read yet) */
#endif
                }
                SEC_X(19, TM(tm_wlist, for (int n = 0; n < 24 && SEC_DONE != job; n++) { CDG_SPIN(0x12); for (int i = 0; i < 64; i++) __asm__ volatile(""); }));
            }                                         /* (the list made; docs/116: the SDRAM read past the cache each 64
                                                         steps - the bus the secondary's) */
        }
#else
        while (SEC_DONE != job) { CDG_SPIN(0x12); for (int i = 0; i < 64; i++) __asm__ volatile(""); }
#endif
#ifdef DX_ENGINE
        TR(4, SEC_N);
        const int n = SEC_N & 0x3FFF; bg2_pairs = (SEC_N & 0x8000) != 0;
        {   /* docs/115: after the background was off (a new screen loaded meanwhile), the plane stays covered - the
               32X's colour 0 opaque, the PC Engine's 0x100 - until a picture's list is all of it: the screen comes
               back a picture or two late, not half made */
            static int hold;
            if (!(v->t.CR & 0x80)) hold = 1;
            else if (hold) {
                if (SEC_N & 0x4000) { const unsigned c = v->color[0x100];
                    cram_pend[0] = (uint16_t)(c5[c & 7] << 10 | c5[(c >> 6) & 7] << 5 | c5[(c >> 3) & 7]); PAL_DIRTY = 1; }
                else hold = 0;
            }
        }
#else
        const int n = SEC_N & 0x7FFF; bg2_pairs = (SEC_N & 0x8000) != 0;
#endif
#else
        const int n = bg2_frame(&bg2, v, cur ^ 1); bg2_pairs = bg2.jn != 0;
        SEC_T(2, ta);
#ifdef SPR_SEC
        while (SEC_DONE != job) { }                           /* (the sprites drawn: the 68000 may have the buffer) */
#endif
#endif
        if (!gm_open && !gm_banner && (gm_sub1 || gm_sub2)) gm_subs();
        if (!gm_open && !gm_banner && gm_diag) gm_diag_draw();   /* (docs/120: DIAGNOSTICS, last of all) */   /* (docs/78: the English lines last - the secondary's sprites are drawn by now; on the console v13's letters were wiped where its band crossed them) */
        if (n == 0) FB[BG2_LIST >> 1] = 0;                    /* (no list this picture: an empty one, for the swap) */
        SEC_T(3, ta);
#if defined(DX_ENGINE) && defined(SAP_LISTVS)
        {   /* docs/103: this picture's V splits at the list's end, over its end word (the commands as before if that
               word is not where it should be, or no room) */
            volatile uint16_t *L = FB + (BG2_LIST >> 1);
            const int e = n ? n - 1 : 0;                      /* (the end word: bg2_frame's count includes it) */
            if (e < 15900 && L[e] == 0) { const int w = eng_bands_list(L + e); if (w) L[e + w] = 0; }
            else eng_bands_send();
        }
#endif
#ifdef SAP_PACE
        {   /* docs/109 (PACE=1): an even pace - each picture on for P frames, P the fewest that 14 of the last 16 pictures
               were ready in (drawn, frames after the picture before came on, + 1), 1 to 4. A picture ready sooner waits:
               its list sent at the start of the frame before its blank. One ready later goes as soon as it can, as
               before; the pictures after it set P again. The game itself runs at 60 on the cart whatever this does */
            static uint8_t ph[16]; static uint32_t pi;
            const uint32_t rel = gTicks - pace_last;
            ph[pi++ & 15] = (uint8_t)(rel > 7 ? 7 : rel);
            unsigned cnt[8] = { 0 }; for (int i = 0; i < 16; i++) cnt[ph[i]]++;
            unsigned acc = 0, P = 4;
            for (unsigned r = 0; r < 4; r++) { acc += cnt[r]; if (acc >= 14) { P = r + 1; break; } }
            pace_p = P;
            while (gTicks - pace_last + 1 < P) { LT_POLL(); CDG_SPIN(0x17); }
        }
#endif
        bg2_sent++; bg2_words += (uint32_t)n;
        bg2_send(BG2_LIST, 2 + (cur ^ 1));                    /* (op 2 / 3, not waited for) */
        TR(5, n);
#ifdef LIST_TIMES
        lt_w = (uint32_t)n; lt_d = 0; lt_s = wdt_now();
#endif
        SEC_T(4, ta);
#ifdef SEC_TIMES
        sec_last = ta;
#endif
        pace_req = cur ^ 1; pal_go = cur ^ 1;                 /* (the swap: pace_vbi, at the next blank) */
#ifndef SAP_PADVB
    MARS_SYS_COMM6 = (short)pace_missed;
#endif
        return;
    }
#endif
#if defined(SPR_SEC) && !defined(SEC_BG)
    while (SEC_DONE != job) { CDG_SPIN(0x16); for (int i = 0; i < 64; i++) __asm__ volatile(""); }   /* (v05, docs/128:
                                                     SEC=1 without BG - the secondary's sprites drawn before the swap) */
#endif
    /* (an FS write in the vertical blank swaps at once - 32X manual, FS: so never in the blank the picture before came
       on in, or that one is not shown at all) */
    if (pace_req >= 0 && gTicks == pace_shown_at) while (MARS_VDP_FBCTL & MARS_VDP_VBLK) { }
    pal_go = cur ^ 1;
    MARS_VDP_FBCTL = (uint16_t)(cur ^ 1); pace_req = cur ^ 1;
    if ((MARS_VDP_FBCTL & MARS_VDP_FS) == pace_req) pace_vbi();   /* (asked in a blank: swapped at once, after its interrupt) */
#ifndef SAP_PADVB
    MARS_SYS_COMM6 = (short)pace_missed;
#endif
}
#endif
#endif
static Rt rt __attribute__((section(".bss.place_rt")));          /* (their places: dxspeed.ld, docs/35) */
static RtState st;
static uint8_t base_ram[8192] __attribute__((aligned(16), section(".bss.place_ram"))), bram[2048];   /* (aligned: the SH2 hot code reads zero-page words, docs/21) */

/* CDR=1 (docs/69): the PC Engine's data track read from the CD32X disc while the game runs. The drive model
   (tools/m2host/scsi_model.c, from the state's own table) asks for a sector when the game's read reaches it; the
   sectors come 16 at a time (32 KB, a chunk of the track) through the stack's command 91 (CDRING, ledger 29) into a
   ring of CDR_N chunks in the cart, read back past the cache. The disc's file: DXTRACK.TRK, file 102 (game_files.h) */
#ifdef RT_CD_RING
#define CDR_N 16
#define CDR_CART 0x140000u                                    /* (cart 0x140000-0x1BFFFF: past LEVEL01's resident slot) */
static uint16_t cdr_tag[CDR_N]; static uint32_t cdr_misses, cdr_fail;
#ifdef RT_POOL
/* POOL=1 (docs/72): the RAM banks the game writes, one at a time in an SDRAM slot; the slot's bank before goes back to
   its place in the cart through the frame buffer (the background list's area: free once a list has run) and the
   stack's command 101 (FBCART), 4 KB at a time; then the cache is purged (the cart's lines changed under it) */
static uint8_t pool_slot[1][8192] __attribute__((aligned(16)));
static uint32_t pool_fail;
#ifdef RT_POOL_LOG
static uint32_t pool_nlog;                                    /* (DIAG, docs/74: each take, 4 words, in the frame buffer at
                                                                 0x18000 - free in the validation build - to SDRAM at the end) */
static void pool_log_fb(uint32_t fr, int b, int out, uint32_t h)
{
    if (pool_nlog >= 512) return;
    volatile uint32_t *l = (volatile uint32_t *)0x24018000 + 4 * pool_nlog++;
    l[0] = fr; l[1] = (uint32_t)b << 8 | (uint32_t)(out & 0xFF); l[2] = out >= 0 ? h : 0; l[3] = 0;
}
#endif
static int pool_wb(const uint8_t *mem, uint8_t *home)
{
    const uint32_t coff = (uint32_t)(uintptr_t)home & 0x00FFFFFFu;    /* (home: the cart, 0x02000000 up) */
    int ok = 1;
#ifdef BG2_DRAW
    pal_wait(0x13);                                           /* (docs/75: a picture's swap asked for is shown first - the
                                                                 68000 flips the buffers at the blank after its list, and
                                                                 a flip between the copy below and command 101's read
                                                                 gives the cart the other buffer's bytes; pace_vbi clears
                                                                 it, so before cdr_busy) */
#endif
    cdr_busy = 1;                                             /* (pace_vbi sends nothing meanwhile) */
#ifdef BG2_DRAW
    bg2_take();                                              /* (a list or a commit under way: its end; the frame buffer) */
#else
#define BG2_LIST 0x11A00                                      /* (the validation build: the same spare area, no list) */
    for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { }
#endif
    for (int h = 0; h < 2; h++) {
        volatile uint16_t *d = (volatile uint16_t *)(0x24000000 + BG2_LIST);
        const uint16_t *q = (const uint16_t *)(mem + h * 4096);
        for (int i = 0; i < 2048; i++) d[i] = q[i];
        volatile uint8_t *fm = (volatile uint8_t *)0x20004000;
        *fm = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }      /* (the frame buffer to the 68000) */
        MARS_SYS_COMM2 = (uint16_t)(BG2_LIST >> 4); COMM8_32 = (coff + (uint32_t)h * 4096u) | 1u << 24; COMM12_16 = 0xFFFF;
        MARS_SYS_COMM0 = 101;
        for (int n = 0; n < 40000000 && MARS_SYS_COMM0 != 0; n++) { }
        if (COMM12_16 != 0) ok = 0;
        *fm = 0x80; while (!(MARS_SYS_INTMSK & 0x8000)) { }   /* (and back) */
    }
    cdr_busy = 0;
    *(volatile uint8_t *)0xFFFFFE92 = 0x11;                                        /* (the cart's lines: purged) */
    if (!ok) pool_fail++;
    return ok;
}
#endif
#ifdef CDR_LOG
static uint32_t cdr_nlog;
#endif
int rt_disc_sector(int32_t sector, uint8_t *out)
{
    if (sector < 0) return 0;
    const unsigned c = (unsigned)sector >> 4, slot = c % CDR_N;
    if (cdr_tag[slot] != (uint16_t)(c + 1)) {
        cdr_busy = 1;                                         /* (pace_vbi sends nothing meanwhile) */
        for (int n = 0; n < 4000000 && MARS_SYS_COMM0 != 0; n++) { }   /* (a list or a commit under way: its end) */
        MARS_SYS_COMM2 = (uint16_t)(c * 16); COMM8_32 = (CDR_CART + slot * 32768u) | 15u << 24; COMM12_16 = 0xFFFF;
        MARS_SYS_COMM0 = 91;
        for (int n = 0; n < 40000000 && MARS_SYS_COMM0 != 0; n++) { }
        const int ok = COMM12_16 == 0;
        cdr_busy = 0; cdr_misses++;
        if (!ok) { cdr_fail++; cdr_tag[slot] = 0; return 0; }
        cdr_tag[slot] = (uint16_t)(c + 1);
    }
    const uint32_t *src = (const uint32_t *)(0x22000000u + CDR_CART + slot * 32768u + ((unsigned)sector & 15) * 2048u);
    uint32_t *dst = (uint32_t *)out; for (int i = 0; i < 512; i++) dst[i] = src[i];
#ifdef CDR_LOG
    if (cdr_nlog < 512) {                                     /* (DIAG, docs/74: each sector given and its FNV-1a, in the
                                                                 frame buffer at 0x1A000; to SDRAM after the pool's log) */
        uint32_t f = 2166136261u; for (int i = 0; i < 2048; i++) { f ^= out[i]; f *= 16777619u; }
        volatile uint32_t *l = (volatile uint32_t *)0x2401A000 + 2 * cdr_nlog++; l[0] = (uint32_t)sector; l[1] = f;
    }
#endif
    return 1;
}
#else
int rt_disc_sector(int32_t sector, uint8_t *out) { (void)sector; (void)out; return 0; }
#endif
#ifdef DX_ENGINE
static void eng_main(void);                                   /* (src/eng.c, at this file's end: docs/102) */
#endif
int main(void)
{
#ifdef DX_ENGINE
#if defined(LIST_TIMES) || defined(SEC_TIMES) || defined(SAP_TRACE) || defined(SAP_TIMES)
    prof_init();                                              /* (docs/67: SEC_TIMES on the engine build too) */
#endif
    eng_main();
#endif
    cd_status(0x4E20);
#ifdef DX_PLAY
    int chained = 0;
    {                                                         /* (a stage switch's lives, in the palette: docs/70) */
        volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
        if (cram[0xF0] == PLAY_MAGIC && cram[0xE0] >= 1 && cram[0xE0] <= 99) { chained = 1; play_lives = cram[0xE0]; }
    }
    if (!cd_load(100 + 4 + 3 * DX_STAGE) || !cd_load(200 + 5 + 3 * DX_STAGE)) { cd_status(0x4EE0); while (1) { } }
#else
    if (!cd_load(100) || !cd_load(201)) { cd_status(0x4EE0); while (1) { } }
#endif
    CacheControl(0x11);                                       /* the 68000 wrote the cart: purge (docs/06 rule 10) */
    screen();
    if (!rt_state_load(STATE, &st, 0)) { text(16, 16, "LEVEL01.BIN IS NOT A DXS1 STATE", C_RED); show(); cd_status(0x4EE5); while (1) { } }
    if (!blocks[0].key) { text(16, 16, "NO BLOCKS IN LEVEL00.BIN", C_RED); show(); cd_status(0x4EE5); while (1) { } }
#ifndef SPR_PACE
    text(16, 16, "DXSPEED: RUNNING", C_WHITE); show();
#else
    {                                                         /* (the paced build: no text; its two border colours) */
        volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
        while ((MARS_VDP_FBCTL & MARS_VDP_PEN) == 0) { }
        cram[16] = 0x0000; cram[32] = 0x7FFF;
        for (int i = 0; i < 256; i++) cram_shadow[i] = 0xFFFF;   /* (unknown: screen() left its own; no colour is FFFF) */
    }
#endif
    cd_status(0x4E21);

#ifdef HUC_MARKS
    uint8_t *banks[256] = { 0 };                              /* (on the stack: rt_init reads it once; its 1 KB of
                                                                 SDRAM goes to the marks, docs/54) */
#else
    static uint8_t *banks[256];                               /* base RAM and backup RAM in SDRAM; the rest stays
                                                                 where the state has it (the cart, read only) */
#endif
    banks[0xF8] = base_ram; banks[0xF7] = bram;
#ifdef SDRAM_BANKS
    {                                                         /* the Super RAM banks the stage reads most, in SDRAM
                                                                 (make SDRAM_BANKS=0x72,0x6A: tools/cachesim, docs/38) */
        static const uint8_t sb[] = { SDRAM_BANKS };
        static uint8_t sbank[sizeof sb][8192] __attribute__((aligned(16)));
        for (unsigned i = 0; i < sizeof sb; i++) banks[sb[i]] = sbank[i];
    }
#endif
    rt_init(&rt, &st, banks);
#ifdef RT_POOL
    { static uint8_t *const sl[1] = { pool_slot[0] }; rt_pool_init(sl, 1); rt_pool_wb = pool_wb; }
#ifdef RT_POOL_LOG
    rt_pool_log = pool_log_fb;
#endif
#endif
#ifdef POOL_TEST
    {                                                         /* DIAG (docs/72): command 101 checked - a pattern written
                                                                 back to the cart at 0x1C0000 (free: past the sector ring),
                                                                 read back past the cache; COMM8 = the bytes wrong */
        static const uint32_t at[4] = { 0x1C0000, 0x096064, 0x1C2002, 0x1C4800 };   /* (aligned; bank 6A's home; 2; 2 KB) */
        uint32_t bad = 0, first = 0xFFFFFFFF;
        for (int k = 0; k < 4; k++) {
            for (int i = 0; i < 8192; i++) pool_slot[0][i] = (uint8_t)(i * 7 + k * 31 + (i >> 8));
            if (!pool_wb(pool_slot[0], (uint8_t *)(0x02000000 + at[k]))) bad += 0x10000;
            const volatile uint8_t *c = (const volatile uint8_t *)(0x22000000 + at[k]);
            for (int i = 0; i < 8192; i++) if (c[i] != pool_slot[0][i]) { bad++; if (first == 0xFFFFFFFF) first = (uint32_t)k << 16 | (uint32_t)i; }
        }
        COMM8_32 = bad; MARS_SYS_COMM4 = (uint16_t)(first >> 16); MARS_SYS_COMM6 = (uint16_t)first;
        cd_status(0x4B10); while (1) { }
    }
#endif
#ifdef DX_PLAY
    play_ram = base_ram; rt_pad_live = 0;
    if (chained) { play_open = 0; lives_set(play_lives); }
    else { const uint8_t b = base_ram[0x8D]; play_lives = (b >> 4) * 10 + (b & 15); if (play_lives < 1 || play_lives > 99) play_lives = 3; }
#endif
#ifdef RT_CD_RING
    if (st.scsi_o) {                                          /* (the drive, docs/69: the track's file opened, kept open) */
        char err[4];
        if (!cd_open(102)) { cd_status(0x4EE3); while (1) { } }
        if (!scsi_start_tab(&rt.hw, st.scsi_o, st.scsi_fifo, st.toc, st.disc_tab,
                            st.io_t0 + (int64_t)(int32_t)(st.scsi_o[34] - st.io_regs[18]), err, sizeof err)) { cd_status(0x4EE4); while (1) { } }
    }
#endif
#ifdef HUC_MARKS
    {                                                         /* D6b's marks (docs/54): the key table, the seed */
        extern const uint8_t binary_rip_keys_start[], binary_rip_seed_start[];
        extern const uint8_t *rt_keys; extern uint32_t rt_nkeys; extern uint16_t rt_cdpos[512];
        const uint8_t *k = binary_rip_keys_start, *sd = binary_rip_seed_start;
        rt_keys = k; rt_nkeys = (uint32_t)k[0] << 24 | (uint32_t)k[1] << 16 | (uint32_t)k[2] << 8 | k[3];
        for (int i = 0; i < 512; i++) rt_cdpos[i] = (uint16_t)(sd[2 * i] << 8 | sd[2 * i + 1]);
    }
#endif
#ifdef SPR_DRAW
    {                                                         /* the window's marks at its start, the stage's cells
                                                                 (rt_pc RUN_MARKS_OUT, m3_rip.py cells: docs/56) */
        extern const uint8_t binary_rip_marks_start[], binary_rip_cells_start[];
        const uint8_t *m = binary_rip_marks_start;
        for (int i = 0; i < 2048; i++) rt_marks.v[i] = (uint16_t)(m[2 * i] << 8 | m[2 * i + 1]);
        spr_init(binary_rip_cells_start);
        spr_buf[0].ovl = (uint8_t *)0x24020000 + 0x200 + 32; spr_buf[0].nrm = (uint8_t *)0x24000000 + 0x200 + 32;
        spr_buf[0].tail = (uint8_t *)0x24000000 + 0x1D000;  /* (the buffer's spare part: the picture ends at 0x11A00; 9 KB) */
        spr_buf[1] = spr_buf[0];
#ifndef SPR_NOHOOK
        rt_draw_hook = draw_hook;                             /* (SPR_NOHOOK, DIAG: the build without the drawing) */
#endif
#ifdef BG2_DRAW
        bg2_setup();
#endif
    }
#endif
#ifdef CONV_TEST
    conv_init();
#endif
#ifdef RT_DIGEST
    rt.on_idle = on_idle_digest;
#endif
    SH2_FRT_TCR = 0x01;                                       /* the system clock / 32 */
    {                                                         /* the timer's own check: two 32X refreshes in ticks
                                                                 (24,000 at /32 on the console) */
        uint32_t g = gTicks; while (gTicks == g) { }
        const uint16_t a = frt(); g = gTicks; while (gTicks - g < 2) { }
        frt_check = (uint16_t)(frt() - a);
    }
#ifdef FBVDP_TEST
    {                                                         /* DIAG (docs/61): command 79 - a list in the frame buffer's
                                                                 spare part run by the 68000 (the stack built GENPLANE=1
                                                                 VSPLIT=1 FBVDP=1). The backdrop red, the Genesis on, the
                                                                 32X's colour 0 see-through; then 10 lists of 4,000 data
                                                                 words timed: COMM8 = the refreshes << 16 | the
                                                                 replies that said done (11) */
        volatile uint16_t *cram = (volatile uint16_t *)&MARS_CRAM;
        while ((MARS_VDP_FBCTL & MARS_VDP_PEN) == 0) { }
        cram[0] = 0x8000;
        volatile uint16_t *L = (volatile uint16_t *)0x24012000; int n = 0;
        L[n++] = 0x1003; L[n++] = 0x8F02; L[n++] = 0xC000; L[n++] = 0x0000;   /* increment 2, CRAM 0 */
        L[n++] = 0x2001; L[n++] = 0x000E;                                      /* red */
        L[n++] = 0x1002; L[n++] = 0x8700; L[n++] = 0x8174;                     /* backdrop 0, display on */
        L[n++] = 0;
        volatile uint16_t *L2 = (volatile uint16_t *)0x24014000; int m = 0;
        L2[m++] = 0x1003; L2[m++] = 0x8F02; L2[m++] = 0x4000; L2[m++] = 0x0002; /* VRAM 0x8000 */
        for (int r = 0; r < 4; r++) { L2[m++] = 0x2000 | 1000; for (int i = 0; i < 1000; i++) L2[m++] = (uint16_t)i; }
        L2[m++] = 0;
        volatile uint8_t *fm = (volatile uint8_t *)0x20004000;
        uint32_t ok = 0;
        *fm = 0x00; while (MARS_SYS_INTMSK & 0x8000) { }                       /* the frame buffer to the 68000 */
        MARS_SYS_COMM2 = 0; COMM8_32 = 0x12000; COMM12_16 = 0xFFFF;
        if (!cd_cmd(79)) { cd_status(0x4EE7); while (1) { } }
        ok += COMM12_16 == 1;
        uint32_t g = gTicks; while (gTicks == g) { }
        g = gTicks;
        for (int k = 0; k < 10; k++) {
            MARS_SYS_COMM2 = 0; COMM8_32 = 0x14000; COMM12_16 = 0xFFFF;
            if (!cd_cmd(79)) { cd_status(0x4EE7); while (1) { } }
            ok += COMM12_16 == 1;
        }
        const uint32_t took = gTicks - g;
        *fm = 0x80; while (!(MARS_SYS_INTMSK & 0x8000)) { }                    /* and back */
        COMM8_32 = took << 16 | ok; cd_status(0x4B10); while (1) { }
    }
#endif
#ifdef GEN_BENCH
    {                                                         /* DIAG (docs/60): GEN_BENCH command-62 VRAM word writes (the
                                                                 stack built with GENPLANE=1); the refreshes they took in
                                                                 COMM8, then stop */
        uint32_t g = gTicks; while (gTicks == g) { }
        g = gTicks;
        for (int i = 0; i < GEN_BENCH; i++) {
            MARS_SYS_COMM2 = (uint16_t)(0xE000 + 2 * (i & 1023)); COMM8_32 = (uint32_t)i << 16;
            if (!cd_cmd(62)) { cd_status(0x4EE6); while (1) { } }
        }
        COMM8_32 = gTicks - g; cd_status(0x4B10); while (1) { }
    }
#endif
#ifdef FB_BENCH
    {                                                         /* DIAG (docs/56): FB_BENCH 16-bit writes into the overwrite
                                                                 area, 1: one a loop turn, 2: 8 a turn; the refreshes they took
                                                                 in COMM8, then stop */
        volatile uint16_t *o = (volatile uint16_t *)0x24020000 + 0x100;
        uint32_t g = gTicks; while (gTicks == g) { }
        g = gTicks;
#if FB_BENCH == 1
        for (int i = 0; i < 1000000; i++) o[i & 0x3FFF] = 0x0101;
#else
        for (int i = 0; i < 125000; i++) { volatile uint16_t *p = o + ((i * 8) & 0x3FF8);
            p[0] = 0x0101; p[1] = 0x0101; p[2] = 0x0101; p[3] = 0x0101; p[4] = 0x0101; p[5] = 0x0101; p[6] = 0x0101; p[7] = 0x0101; }
#endif
        COMM8_32 = gTicks - g; cd_status(0x4B10); while (1) { }
    }
#endif
#if defined(PROF_LOG) || defined(SEC_TIMES)
    prof_init();
#endif
    const uint32_t v0 = gTicks;
    t_last = frt();
#ifdef DX_PLAY
    frames_to_run = 0x7FFFFFFF;                               /* (the play build: on and on) */
#else
#ifdef PAD_FROM
    frames_to_run = FRAMES;                                   /* (DIAG: past the recording's masks) */
#else
    frames_to_run = st.nmasks < FRAMES ? st.nmasks : FRAMES;
#endif
#endif
    rt_run(&rt, frames_to_run, on_frame);
    const uint32_t vblanks = (ticks_end ? ticks_end : gTicks) - v0;
#if defined(RT_DIGEST) && defined(DIGEST_END)
    {   volatile uint32_t *o = (volatile uint32_t *)0x2600B000;  /* (DIAG, docs/74: the state at the run's end, by frame,
                                                                 for ares's --dump-sdram: 'DGEN', the frame, then an FNV-1a
                                                                 per 1 KB of base RAM, VRAM, CD RAM, Super RAM) */
        o[0] = 0x4447454E; o[1] = (uint32_t)rt.frame; o += 4;
        const uint8_t *src[1 + 8 + 32]; int n = 0;
        src[n++] = rt.base_ram; for (int k = 0; k < 8; k++) src[n++] = (const uint8_t *)rt.vdc.vram + 8192 * k;
        for (int b = 0x80; b < 0x88; b++) src[n++] = rt.bank[b];
        for (int b = 0x68; b < 0x80; b++) src[n++] = rt.bank[b];
        for (int k = 0; k < n; k++) for (int j = 0; j < 8; j++) {
            uint32_t f = 2166136261u; const uint8_t *q = src[k] + 1024 * j;
            for (int i = 0; i < 1024; i++) { f ^= q[i]; f *= 16777619u; }
            *o++ = f;
        }
    }
#endif
#if defined(RT_DIGEST) && defined(RT_POOL_LOG)
    {   volatile uint32_t *o = (volatile uint32_t *)0x2600B000; const volatile uint32_t *l = (const volatile uint32_t *)0x24018000;
        o[0] = 0x44475050; o[1] = pool_nlog;                  /* 'DGPP', the takes, 4 words each */
        for (uint32_t i = 0; i < 4 * pool_nlog; i++) o[2 + i] = l[i];
#ifdef CDR_LOG
        o += 2 + 4 * pool_nlog; l = (const volatile uint32_t *)0x2401A000;
        o[0] = 0x44474344; o[1] = cdr_nlog;                   /* 'DGCD', the sectors, 2 words each */
        for (uint32_t i = 0; i < 2 * cdr_nlog; i++) o[2 + i] = l[i];
#endif
    }
#endif
#if defined(RT_DIGEST) && defined(DIGEST_FLOG)
    {   volatile uint32_t *o = (volatile uint32_t *)0x2600B000; const volatile uint32_t *l = (const volatile uint32_t *)0x24014000;
        o[0] = 0x4447464C; o[1] = (uint32_t)rt.frame;          /* 'DGFL', the frames, each frame's hash */
        for (long i = 0; i < rt.frame && i < 3000; i++) o[2 + i] = l[i]; }
#endif
#if defined(RT_DIGEST) && defined(DIGEST_LOG)
    {   volatile uint32_t *o = (volatile uint32_t *)0x2600B000; const volatile uint32_t *l = (const volatile uint32_t *)0x24014000;
        o[0] = 0x44474C47; o[1] = idles_hashed;               /* 'DGLG', the count, the hashes (ares --dump-sdram; over
                                                                 the hot code, run no more) */
        for (uint32_t i = 0; i < idles_hashed && i < 12000; i++) o[2 + i] = l[i]; }
#endif
#ifdef SPR_PACE
#ifdef BG2_DRAW
    while (pal_go >= 0) { }
    bg2_take();                                               /* (the last commit done before COMM8 is the report's) */
    MARS_SYS_COMM2 = (short)bg2_late;
#endif
    COMM8_32 = pace_n << 16 | (pace_worst & 0xFFFF); MARS_SYS_COMM4 = (short)nframes; MARS_SYS_COMM6 = (short)pace_missed;
    cd_status(0x4B10); while (1) { }                          /* (the last picture stays on screen) */
#endif
#ifdef SPR_DRAW
    uint32_t spr_hash = 2166136261u;                          /* the buffer drawn into, before the screen's text */
    for (int i = 0x100; i < 0x100 + 160 * 224; i++) { const uint16_t w = FB[i]; spr_hash ^= w >> 8; spr_hash *= 16777619u; spr_hash ^= w & 0xFF; spr_hash *= 16777619u; }
#endif
    cd_status(0x4E22);

    const uint32_t mean = nframes ? t_sum / nframes * 32 : 0;
    text(16, 16, "DXSPEED: DONE      ", C_GREEN);
    line(32, "FRAMES          ", nframes, 0, C_WHITE);
    line(44, "SH2 CYCLES MEAN ", mean, 0, C_YELLOW);
    line(56, "SH2 CYCLES MAX  ", t_max * 32, 0, C_YELLOW);
    line(68, "SH2 CYCLES MIN  ", t_min * 32, 0, C_YELLOW);
    line(80, "32X REFRESHES   ", vblanks, 0, C_WHITE);
    line(196, "FRT IN 2 REFR.  ", frt_check, 0, C_GREY);
    line(96, "HASH            ", hash, 1, C_WHITE);
    line(104, "HASH WITH STACK ", hash_stack, 1, C_GREY);
    line(112, "BLOCK ENTRIES   ", (uint32_t)rt.block_entries, 0, C_GREY);
    line(124, "INTERPRETED     ", (uint32_t)rt.interpreted, 0, C_GREY);
    line(136, "INTERRUPTS      ", (uint32_t)(rt.irqs + rt.irq2s), 0, C_GREY);
    line(148, "IDLE EXITS      ", (uint32_t)rt.idles, 0, C_GREY);
    line(160, "VDC STEPS       ", (uint32_t)rt.vdc.t.steps, 0, C_GREY);
    line(172, "RO WRITES       ", (uint32_t)rt.ro_writes, 0, rt.ro_writes ? C_RED : C_GREY);
    line(184, "NOT MODELLED    ", (uint32_t)(rt.unmodelled + rt.hw.unmodelled), 0, (rt.unmodelled + rt.hw.unmodelled) ? C_RED : C_GREY);
    line(212, "COLD ENTRIES    ", (uint32_t)rt.cold_entries, 0, C_GREY);
#ifdef SPR_DRAW
    line(16, "SPRITE CELLS    ", spr_stat.cells, 0, C_GREY);
    line(24, "FROM THE CART   ", spr_stat.cart, 0, C_GREY);
    line(188, "CONVERTED       ", spr_stat.conv, 0, C_GREY);
#endif
#ifdef RT_DIGEST
    line(0, "IDLE DIGEST     ", digest, 1, C_WHITE);
    line(8, "IDLES HASHED    ", idles_hashed, 0, C_GREY);
    show();
    COMM8_32 = digest; MARS_SYS_COMM4 = (short)nframes; MARS_SYS_COMM6 = (short)vblanks;
#else
    show();
    COMM8_32 = mean; MARS_SYS_COMM4 = (short)nframes; MARS_SYS_COMM6 = (short)vblanks;
#endif
#ifdef HUC_MARKS
    {                                                         /* the marks' hash, as rt_pc prints it ("marks: hash") */
        extern long rt_entries, rt_entries_found;
        uint32_t h = 2166136261u; for (int i = 0; i < 2048; i++) { h ^= rt_marks.v[i]; h *= 16777619u; }
        line(220, "MARKS HASH      ", (h >> 16) ^ (h & 0xFFFF), 1, C_WHITE); show();
#ifndef RT_DIGEST
#ifdef SPR_DRAW
        (void)spr_ticks;
        COMM8_32 = spr_hash;                                  /* (the picture's hash: rt_pc RUN_SPR_ONEBUF's) */
#else
        COMM8_32 = ((h >> 16) ^ (h & 0xFFFF)) << 16 | ((uint32_t)rt_entries_found & 0xFFFF);   /* (instead of the mean) */
#endif
#endif
        (void)rt_entries;
    }
#endif
#ifdef PROF_LOG
    {   volatile uint16_t *o = (volatile uint16_t *)0x2600B000;   /* (cache-through) */
        o[0] = 0x5052; o[1] = (uint16_t)prof_n;                    /* 'PR', the frames logged; then 4 words each */
        for (uint32_t i = 0; i < 4 * prof_n; i++) o[2 + i] = prof_log[i];
    }
#endif
    cd_status(0x4B10);
    while (1) { }
}
#ifdef DX_ENGINE
#include "eng.c"
#endif
