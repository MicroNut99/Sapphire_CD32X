# 117. v44: the boss deaths; Sapphire's core and timing in ares (29 Nov 2026)

## v44 (the owner, on docs/116's choice: "yes")
`X32SPR=1` is now the default: with sprites on the screen too, a new screen goes to the 32X while the plane changes a lot
(rt_bg2's `x32_heavy` from 160 tiles a picture, held 8 pictures). ares, recording playL, the stage 2 boss's death
(engine 36,171-36,207): Mednafen shows the flames from 36,181; v43 a black background 36,177-36,185, the flames from
36,187; v44 black 36,175-36,181, the flames from 36,183 - one or two pictures sooner. Rates (ares, the whole recording,
one layout): stage 1 21.0 (v43 21.3), stage 2 20.6 (21.0), stage 3 22.2 (20.1), stage 4 23.2 (23.9), stage 5 20.3
(19.9). Stage 1 at three layouts: 21.0 / 21.5 / 21.0 against 22.5 / 22.9 / 22.6 (docs/116). No trap but the usual one;
the recording played to its end.

Seen while checking it (in v43 too, not changed): the stage 2 skull is shown red-tinted for seconds where Mednafen shows
it grey - the sprites' red flash is blended in by design (docs/88, `eng_red_blend`). In v44 one picture at engine 36,055
showed its upper half grey, its lower half red.

Kit: `S:\KoboPort\sega-toolchain-12.1\sega\Sapphire\console_sd_v44\` - `Sapphire_EDCD.32X` md5 6109ac1c...,
v43's `.cue` / `.bin` and fit 4's `mega-pro.rbf`. UNTESTED on the console.

## ares (the owner: "update ARES with your core", "send the timing results to ares for integration. SH2 timing is important")
The local `sapphire-ac-engine` branch (Sapphire's `sapx` model, docs/52-69) without its local diagnostics, merged with
ares main (v1.15 and after: the 'win' and 'everdrive' timing), fit 4 known by its SHA-256 (no `mega-pro.rbf.ares` side
file needed), README-CD32X "Sapphire CD32X on the console against ares: the two SH2s" and release notes v1.16. The merged
build gives v43's stage 1 exactly as the local one (21.3 pictures a second, the same gaps). The table: console (v42,
docs/115) against ares with `ARES_32X_TIMING=console` and `=everdrive`; the measure that compares the two SH2s is LATE
(the master reading the secondary's palette choice before it is made): console 71 %, ares 52 %.

Pushed: ares_android `main` `e5b440a` (v1.16). Figures on it, v43 through playL: `console` 21.3 pictures a second, LATE
52 %, re-read 55 %; `everdrive` 19.4, LATE 55 %, re-read 52 %; the console (v42) 20.2, 71 %, 50 %. For Sapphire runs use
`ARES_32X_TIMING=everdrive` from now on (the closer of the two). The local diagnostics stay on the local branch only.
