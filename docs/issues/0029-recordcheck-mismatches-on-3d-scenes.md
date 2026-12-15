---
id: 29
title: recordcheck reports thousands of mismatched pixels on the 3D scenes and fights at 4:3
status: open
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
