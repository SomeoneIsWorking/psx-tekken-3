---
id: 36
title: The 16:9 survey has not reached continue, practice, Tekken Force or Tekken Ball
symptom: the widescreen survey of 2026-12-10 covered the boot screens, the movie, the attract loop, options and fights on twelve stages; four screens were not reached
state_items: S007
tags: tekken3,widescreen,survey
status: resolved
created: 2026-12-10
updated: 2026-12-16
---

## Surveyed

At 16:9 (`ires=0`, `fps60=1`, sink 3840x2160, unpaced, hidden), 2026-12-10, after the 0035 fix. The reduced sheets
are in the main checkout's `scratch/t3ws2/`.

| screen | reached by | finding |
|---|---|---|
| NAMCO PRESENTS card, title menu, PUSH START title, the title's grey fade-in | no input, boot to field 12,000 | 2D, pillarboxed cleanly (`attract_a.jpg`, `attract_b.jpg`) |
| title movie (mode 3 phase 2) | no input, `pshot` at 25 s and 45 s | psxport `Fmv` picture, 4:3, pillarboxed cleanly (`s_movie.jpg`) |
| 3D attract scenes (mode 6, temple, fields 900-4,350) | no input | fill both margins; no combing and no seam at the 4:3 edge at full size under progressive 480i (`crop_attract_seam.jpg`) |
| VS card before the demo fight | no input | 2D, pillarboxed |
| attract demo fights (jungle, wall) | no input | fill both margins |
| ranking: CHARACTER TIME RECORD, GREATEST SURVIVORS (modes 16, 17) | no input | the 3D backdrop fills the margins, the table keeps its 4:3 place; no combing under progressive 480i (`crop_rank_seam.jpg`) |
| OPTION MODE, RECORDS | Start, Up, Cross, Down, Down, Cross | 2D, pillarboxed cleanly (`s_options.jpg`) |
| round end (time-out DRAW, forest) | `warp 4/7` | margins held (issue 0035) |
| VS fights: wall, Hong Kong street, ring, industrial, temple, jungle, dojo, palace hall, overpass, cave (Ogre), industrial | `warp` 1/2, 2/3, 3/5, 5/6, 6/8, 8/9, 9/10, 10/11, 12/13, 14/15, 16/17 | stage, floor and fighters fill both margins at the retail scale, HUD at its 4:3 place (`warp_a.jpg`-`warp_d.jpg`) |

No defect was found outside issue 0035.

## Not reached

- Continue (arcade loss): needs an arcade fight lost to the CPU; not run.
- Practice, Tekken Force: on the title menu (Practice is two Up from Arcade); not run.
- Tekken Ball: an unlockable mode, absent from a blank card's menu; not run.
- `warp 0/1`: that run lost the GPU device at boot (radv rejected the command stream, ENOSPC, before the first
  guest frame), a host fault; it was not repeated.

Each needs one run with the same probe (control-channel taps only) and a look at its pictures.

## Survey 2026-12-15

Same settings, title-menu taps (`scratch/reports-1215/prac`, `force5`):

- Practice (two Up from Arcade): character select, the PRACTICE MODE card over the stage, MODE SELECT and the
  1P FREESTYLE panels; the stage fills both margins, the panels keep their 4:3 place. No defect.
- Tekken Force (three Up): the margins were black. `StageDraw` (`FUN_8006D7CC`) sends game type 8 to the overlay's
  `ScrollBackdrop` (`FUN_800B4914`), not the stage clipper, so the buffer was pillarboxed; the backdrop is rows of
  seven 64x64 sprites from the scroll position. Fixed in `game/widescreen/scroll_backdrop.*`: the branch marks the
  buffer as world, and at 16:9 the columns retail never reaches are drawn into its bucket as host packets, each on
  retail's slope and map column. Stage 1 shows the street and floor across the margins, tiles continuous at the
  4:3 edges, walking right and against Crow.

Left: Continue (an arcade loss) and Tekken Ball (game type 7, `StageDraw` calls the overlay's `FUN_800B5A48`;
unlockable, not on a blank card's menu).

## Survey 2026-12-16

Same settings; reached with the warp's new game level (`warp 0/4/7` arcade, `warp 2/4/7` Tekken Ball), which calls the
menu's own game start with that type and takes the select's own exit (`scratch/t3work/`).

- Continue: an arcade fight lost by an idle P1 (Yoshimitsu against Eddy in the jungle) runs mode 8 phase 9, then
  phase 10, the CONTINUE? 9..1 countdown over YOU LOSE for 808 fields, then the ranking. The jungle stage fills both
  margins; the text keeps its 4:3 place (`cont3/sheet.jpg`). No defect.
- Tekken Ball: the margins were black. `StageDraw` sends game type 7 to the overlay's `BallBackdrop`
  (`FUN_800B5A48`), not the stage clipper, so the buffer was pillarboxed. Marked as world, the 3D court fills the
  margins and the backdrop leaves them unfilled: retail draws 15 columns of 32x32 sprites from x in (-32, 0], from a
  32x8 map (`0x800B6660`..), and a 368-wide sky TILE above them. Fixed in `game/widescreen/stage_backdrop.*` (the
  renamed `scroll_backdrop.*`, now the one `StageDraw` owner): the columns left of retail's and the TILE's margins
  are drawn in their buckets as host packets, the scroll recomputed through the overlay's own `ApplyMatrixLV`
  and horizon calls; every frame the recomputed column 0 must equal retail's first sprite (xy and uv/CLUT) or the
  product stops. Standing, walking right and walking left show the beach, the sky and the court across the canvas
  (`ball5/sheet.jpg`).

Two findings:

- At the camera's leftmost angle (scroll 997) column -2 is map column 31, the panorama's east cliff, beside map
  column 0, its west jungle: the map is one 1,024-pixel strip whose ends do not join (`ball7/map.png`), and retail's
  own view stops at map column 1. That outer 22-pixel strip shows the art's own seam.
- Past the court floor's far edge a black wedge remains on some angles (issue 0037).
