---
id: 29
title: recordcheck reports thousands of mismatched pixels on the 3D scenes and fights at 4:3
status: resolved
symptom: `recordcheck` mismatched > 0 on fields 1,442-1,926 (title menu), 2,610-6,151 (intro scenes) and every demo fight, at 4:3 and 16:9; issue 0024 had 0 on all of them
state_items: S005
tags: tekken3,record-path,recordcheck
created: 2026-10-29
updated: 2026-12-16
---

## Measured

Walk from boot at 4:3, `PSXPORT_DEBUG=recordcheck` (`scratch/readme-media/walk43b`). Title menu: 1,517-3,224 pixels,
first at (102,316), record `0x0C00` against device `0x1000`. Demo fight at 7,500: 89,042 pixels, first (3,20), record
`0x3CE4` against device `0x4126`. Every difference seen is one or two 5-bit steps per channel; the pictures look the
same to the eye.

## Cause

Dither. Since psxport `f977a8ca` (2026-10-20) the record raster does not dither and the device does, so `recordcheck`
counts every pixel of a dithered draw (E1 bit 9) as mismatched by design (psxport `docs/presentation.md`); issue 0024's
zero counts predate that change. Not psxport `e83b441c` or `131ee4db`: these presents are `composed=0`, the plain record
replay, which neither touches. Shown on HEAD with the same 1,700-field 4:3 boot (`scratch/review-fixes/{dith,nodith}`):
as shipped, 259 of 1,701 presents mismatch (title menu 3,264 pixels at (102,316)); with the device's dither switched off
under gdb (`set var psx_gpu_dither_mode = DITHER_OFF`), 11 of 1,701.

## The 11 left (2026-12-16, from the menu body)

The 11 left are title-menu presents 1,442-1,452 with 4-66 pixels on rows 360-361, the record one step darker in every
channel (`0x0000` against `0x0421`, `0x3def` against `0x4210`). The only draw on those rows is the main menu's
(`Mode4_MainMenu` `0x800DB5B4`, decompiled from a RAM image at mode 4) highlight line: two opaque `POLY_G4` quads at
y 360-362, x 0-184 from black to `uVar8` and 184-368 back to black, `uVar8` being `0xF8F8F8` scaled by `0x800EBFC4`.
That scale climbs `0x18` a field from 0 to `0x100` each time the menu settles: about eleven fields whose vertex
colours are not multiples of 8, the same count as the mismatched presents; at `0x100` every vertex colour is a
multiple of 8 and the presents match. So the step is how psxport's record raster turns an interpolated 8-bit gouraud
colour into 5 bits, against the device's truncation, on undithered gouraud draws: a framework rasterizer question,
not a Tekken draw.

Next, in psxport: the record raster's gouraud colour quantization against Beetle's for a `POLY_G4` whose vertex
colours are not multiples of 8 (this line is a ready case: `warp`-free, the title menu at field 1,442). A change
there touches presentation, so it is checked on Tomba 2 and Spyro as well.

## Transcripts (2026-12-05)

A 2026-10-29 review flagged this issue as filed without a trace while psxport present-path commits `e83b441c` and `131ee4db` landed in the same pass; no later trace or user remark appears in the transcripts. It stays open.

## Fix (2026-12-16)

The record raster took a gouraud colour by interpolating each corner's value (stored in 1/128 steps) in floats and
taking the whole part. The console steps an 8.24 sum one pixel at a time, so its value at a pixel is often exactly a
whole number, and on a multiple of 8 a float interpolation a hair below it lands one 5-bit step darker. That is this
line: at a fade scale of `0x18` its right end is 23, its slope 23/184 = 1/8 a pixel, and its value at x = 60 is exactly
8.0 (`0x0421`), which the record drew as 7.x (`0x0000`).

psxport now hands `record.frag` each triangle's colour as the console's integers (its value at the shape's first
pixel and its steps right and down, `runtime/psx/shaders_gpu/record_colour.glsl`) and sums them at the pixel as the
console does; a curved patch's sub-triangles still interpolate their corners' colours. Nothing else in the setup
changed (psxport `3a6ec93e`).

## Shown

The title menu's fade, hidden, 4:3, shot at each fade step (`scratch/gouraud/fade.py`, `check.py`, `check8.py`): at
1x every pixel of rows 360-361 equals the console's sum for the scale's colour (23, 69, 116, 162, 209), x = 60 at 23
reads 8; at `ires=0` (8x, 2944x3840) all 47,104 line pixels of each shot equal the console's sum at that scale, and
two runs give byte-identical shots of each fade step.

Other titles, hidden, `ires=0`, `fps60=1`, sink 3840x2160, two runs each. Spyro 1 paused at its first frame and
stepped 900 frames: both shots byte-identical, the picture sane. Tomba! 2 (`PSXPORT_AUTO_SKIP=1`, paused, stepped
1,000 fields, the field outside Tomba's house): the picture is sane and every static gouraud-lit surface is identical
between the runs. The runs differ only on moving things (Tomba, a seagull, a flower, a sign), because Tomba's pause
lands on a different field each run.
