# Where the port stands (resume notes)

Last updated 2026-11-30. Short on purpose: the state, the rules, how to run things, what is next. The notes of every
fix and feature (cause, test mode, what was left out) are in `docs/history.md`: search it by PR number, class or test
mode, do not read it whole. New notes go at the top of its first list.

## Next session: Mario, run what was ported (emulator), then section 5

The user's goal is 100 % of Mario's movement as in the original. Sections 1-4 of **`docs/mario-todo.md`** were ported
as code only on 2026-11-29 / 30 (#836, #838, #840): of 126 actions (J5 / A7 / A8 are never reached in the original)
98 % are ported, 82 % without shortcuts, only 8 % verified, since none of the new code has run. The 21 shortcuts left
are visual or by design (pointer on the right stick, Wii tilt on the left one), the 2 missing are 2P (B15, O2).
Next: an emulator session down the "to run later" list at the end of `docs/mario-todo.md` (first B10's bind ends and
J10's Spring landings, then egg-walk / egg-slope against smg-native with `tools/logicref.sh`); section 5's
divergences need those runs too. H17 (slice.py Screw / Valve joint collisions), L5 (slice.py FOLT) and D1 (camera.py
CARE) wait for the repack (`D:/smg-ps2-wt/repack-todo.md`). Background: `study/mario-coverage.md` (as of 2026-11-29,
not updated), `study/logic-gaps.md`, `study/native-logic.md`.

## State

- 2026-11-29: merged #831 (the original's random stream; `tools/logicref.sh`, a frame-by-frame Mario comparison
  against smg-native, which runs the original logic) and #833 (Mario against the original in Good Egg: binder offset /
  bind ratio / checkAllWall, front square to head, acosEx / JMASinRadian tables, force grounding, air jump vector,
  jump clip held in the air, blink and clipped-effect randoms; matches to g 255 of egg-walk; plus the Bee wall climb,
  Pull Star and jump / clip fixes of fix/bee-pullstar-anim, which were NOT run against the original). An ISO of #833's
  branch is on nuld as "Super Mario Galaxy PR833.iso" (3.59 GB, main's packs) for the user's console test; the user's
  earlier console report: Bee wall climb and Pull Stars did not work right.

- Playable on PCSX2 and on a real PS2 (SCPH-75001, the ISO read over the network from nuld: Orbit + Neutrino udpfs)
  from the title through the opening, the Gateway, the first Grand Star and the Observatory into the Terrace dome.
- Last ISO: 2026-11-17 (main c04897f: the five console reports #555-#559, a full repack of 592 packs, smoke.ps1
  passed), on nuld. Nothing released since.
- Sprint 2026-11-18 .. 22 (the whole port this week): about 170 PRs merged after that ISO, most of them classes
  and gaps ported from Petari by parallel agents and merged on a build, the host tests, memcheck and the route test
  (EggStarGalaxy/1 `star got, f 4281`), NOT each on a run in PCSX2. What still wants its run:
  `D:/smg-ps2-wt/unverified-2026-11-18.md` and `-19.md` (one line a PR: what to run, what to see). The packs in
  `out/packs` are the 2026-11-17 ones: many of those PRs changed a converter (pack formats too: VGRP #731, RGPH #745,
  lyt.py #685 / #733, the appear-SE flag #737) and wait for the full repack; their lines are in
  `D:/smg-ps2-wt/repack-todo.md`. Until then a PR that needs new packs is run on an overlay slice of its galaxy
  (`D:/smg-ps2-wt/lead-slice.sh`, `XF=-DPACKS_OVERLAY=wt-<name>`).
- 2026-11-20 (code only, no emulator): a full repack and an ISO of main a59d2f3 are on nuld since 2026-11-19 night
  and have never booted; the user's console test of it comes first. Merged after that ISO, none run: #810 #812
  #814 (clipping under TeresaMario2DGalaxy's far camera), #815 (Observatory revival / count down plate sounds),
  #816 (JetTurtle trample), #817 #818 (Bowser's grand star fanfares), #819 (AudEffector's special effect), #821
  #822 (control guidance with pictures drawn for the pad: tools/padart.py, issue #820), #823 (Kiraira's BCKs).
  The user wants changes gathered before ONE repack + ISO: the queue is the 2026-11-20 block of
  `D:/smg-ps2-wt/repack-todo.md` (lyt.py for menus.bin and its size; OceanPhantomCaveGalaxy). Decided to wait
  until after the release: the SPU2 reverb for AudioEffectCube, #663 (the map in the domes), #661 (comet filter).
  BGM: nothing left by id (docs/sound-gaps.md's BGM lines rewritten); next in line: #684's classes.
- 2026-11-20 night: the user's console test of the 2026-11-19 ISO froze in EggStarGalaxy/2 after launch 13 (#825:
  TicoFat's goods bound to a Skin a zone swap freed; fixed in #826, seen in PCSX2). A new ISO of main c790638 is on
  nuld since 22:51 (3,588,990,976 B, udpfs restarted): #826 and the ten PRs of 2026-11-20, after a partial repack
  (`release.sh OceanPhantomCaveGalaxy`: menus.bin with the guidance pictures, 1553 KB; the other scenarios' sound
  packs are still the 2026-11-19 ones). It has not booted anywhere: the user's console test comes first. The
  console's log: `python tools/udptty.py out/console/udptty-<date>.log` while they play. A "TLB Miss" line in
  PCSX2's emulog is a freeze on the console: grep every run for it. PCSX2 is shared with other sessions: take the
  directory lock `D:/smg-ps2-wt/pcsx2.lock` (mkdir / rmdir) around every run.
- Memory: the ELF's bss is the limit (the packs' region shrinks in 256 KB steps): `tools/memcheck.sh <elf>
  out/mem-baseline-plain.elf` after every plain build; per-class tables go to the scene's arena, not to statics.
- The user tests each ISO on the console and reports with a capture; the Wii reference is the walkthrough
  `C:\Users\danie\Videos\smg-wii-reference\` (iFAT6BqhE5A).

## Rules

- Fidelity first (user requirement, 2026-10-11): behaviour is ported exactly as Petari (vendor/Petari) has it -
  constants, reference frames, joints and hit sensors, nerves and their order, timings, clip names. No values
  guessed from data and no approximate versions where the decompiled code exists. Only where Petari lacks the code
  (or the PS2 lacks the service) is a gap filled, marked `ponytail:` naming it. 30 fps is acceptable.
- Our disc is RMGE01 (US): where Petari has `#if VERSION` branches, port the RMGE01 one.
- Every change: a GitHub issue, a branch `fix/<n>-...` / `feat/<n>-...`, a PR to main ("Closes #n"), its note in
  `docs/history.md`. No game data in the repo (private paths: `.git/info/exclude`).
- Pack names are 31 characters at most and `slice.name32` cuts them silently ("<model>#Open" did not fit for
  AstroDomeEntranceObservatory: #551).

## How to run

From Git Bash, WSL is called as `MSYS_NO_PATHCONV=1 wsl.exe -e bash /mnt/d/smg-ps2/...`. Converters (slice.py and all
that import it) run only in WSL with `~/smgvenv/bin/python` (Smart App Control blocks bin/meshopt.dll on Windows).

| What | Command |
|---|---|
| Build a test ELF from the packs | `wsl.exe -e bash /mnt/d/smg-ps2/engine/build.sh MODE out/slice/hd2.bin Galaxy/n` -> `out/slice-packs-MODE.elf`; extra defines: `bash -c "XF=-DNAME=1 bash .../build.sh ..."`. The modes: the header of `engine/build.sh` and `docs/history.md` ("How to run") |
| Run it in PCSX2, in the background | from `out/`: `tools/run_quiet.ps1 -Elf <elf> -Wait <s>`, picture `tools/snapbg.ps1 <png> [-N shots -Ms between]`, log `Documents/PCSX2/logs/emulog.txt` |
| Several test modes in a row | `tools/regress.ps1 "mode:Galaxy/n:seconds:pattern" ...` |
| Smoke test before an ISO | `tools/smoke.ps1` (the opening, the Gateway, the grand star's return through the Terrace's door, a Good Egg star: FAIL lines and exit status 1) |
| Host tests | `wsl.exe -e bash /mnt/d/smg-ps2/engine/test/run.sh` |
| Repack (all, or some galaxies) | `wsl.exe -e bash /mnt/d/smg-ps2/tools/release.sh [Galaxy,Galaxy...]`: on the WSL disk (`~/smg-repack`), the packs that changed copied back to `out/packs` |
| ISO, and to nuld | `build.sh plain out/slice/hd2.bin FileSelect/1 disc`, then `wsl.exe -e bash /mnt/d/smg-ps2/tools/iso.sh [nuld \| nuld-ts \| -]` (-> `~/smg-repack/out/smg-ps2.iso`, rsync to nuld, udpfs restarted when idle) |

D: is slow for writes and for many small files (drvfs): anything heavy runs on the WSL disk, as build.sh, release.sh
and iso.sh do. The console's log over the network: `tools/udptty.py` (UDP 18194).

## Release flow

1. Fixes are gathered: one ISO for a batch, not one per fix (each ISO costs the user a session on the console).
2. A fix that changes a converter says which galaxies it needs repacked (its PR and its history note); engine-only
   fixes need no repack.
3. `release.sh` (the galaxies named, or all), `smoke.ps1`, the disc ELF, `iso.sh`.
4. The user plays it; what they report becomes issues.

## Next

1. The sprint's queue, in this order: the open PRs run and merged; the two unverified lists worked down (each line
   run on an overlay slice, what is wrong fixed); then ONE full repack (`release.sh`), `smoke.ps1`, the disc ELF,
   `iso.sh nuld`, and the user's console test of that ISO. Open leads: the audit issues (#649, #650, #653, #684,
   #691), the light volumes (#790), sound (#15: `docs/sound-gaps.md` must be regenerated first, its table is older
   than the sprint).
2. The opening against the Wii (the user's capture of 2026-11-10): Mario stands inside Rosalina when she appears
   (should stand apart); the save screen after the tutorial stayed black for a while; then a scene by scene
   comparison of the whole opening (prologue, Bowser's attack, Gateway, Grand Star, the Observatory's talks).
3. The network on the console: nuld's ARP flux (eno1 + wlp1s0 on one subnet: `arp_ignore=1`, `arp_announce=2`, the user
   runs it with sudo) and the udpfs client that never reconnects (danielnuld/nuld PR #25, patched `udpfs_fhi.irx`,
   untested): the cause of "slice: bad blob" on 2026-11-09.
4. Leftovers: AstroMapObj's Open nerve (the door opens after the result, not in the demo; #551), GrandStar's demo
   nerves (#548), the glass's tint grey and no IndBendZara (#550), Mario's colour / eyelid swaps maybe baked flat
   (#540), Koopa's boot TLB miss on the console (#525), sound.bin's sample rates, the file select's water band, the
   plaza after the attack.
5. Then, as the release plan goes: every menu / UI / game flow as the original, Good Egg against the Wii frame by
   frame, sound last.
6. Repack time left on the table (#553): `vu_groups` / `strip_batches` run again for every scenario of a galaxy (a
   fifth of slice_all), tex.refine_palette (a sixth).
