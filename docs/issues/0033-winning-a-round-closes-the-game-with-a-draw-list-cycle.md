---
id: 33
title: Winning a round closes the game with "a draw list that never ends"
symptom: right after a KO the fault box reads "draw-list cycle at 0x800DC900 ... node 0x800DC918 links back to it after 383 nodes; no recorded writer of 0x800DC918" and the game closes
state_items: S008
tags: tekken3,rendering,ordering-table,fight
status: resolved
created: 2026-12-10
updated: 2026-12-10
---

## Report

User, 2026-12-10, on the Ally: the fault box above after winning a match.

## Reproduction

`warp 4/7` from the title, then `w16 800AAEAA 0` (player 2's health, the public GameShark word, read 140 at round
start) once the round runs (mode 8 phase 8). Every run faulted 146 fields after the KO, at 4:3 and at 16:9
(`scratch/t3fix/ko43`, `win1`, `step43`), on a node in buffer 1's shadow region `0x800DC068`-`0x800DCBD8`.

## Cause

Retail code builds the cycle. `FUN_8002AE58` (fight step) calls `FUN_8003CB84`, whose state 4 (`0x80096F2C`, the
KO slow motion has ended and the round resets) draws both fighters through `FUN_8003A818`. The step then draws them
again through `FUN_8002BA64` on every path. A fighter's shadow is a prelinked packet template, one per object and
buffer: `FUN_80037B28` writes only the template's first link, set to the OT entry's value, and returns the last
packet. `FUN_8003B4F8` stores that packet into OT entry `base+0xFBC` (`0x800A8544` for buffer 1). So the second
draw links the first packet to the first draw's last packet, and the template loops. A store watch on `0x800DC068`
(`scratch/t3fix/watch43`, `watchbt`) shows one write per buffer-1 frame (`040A8540`, the OT entry) and two in the
reset frame: `040A8540`, then `040DCBB8` (the template's last packet), the two from different stack depths.
RAM after that frame (`step43/ram1.bin`) walks `0x800DC858 -> ... -> 0x800DC068 -> 0x800DCBB8 -> ... -> 0x800DC858`,
128 packets. No native override of ours is on this path.

On a console DMA2 runs alongside the CPU. The GPU loops on the shadows until the game rebuilds buffer 1 two frames
later and rewrites `0x800DC068`, which ends the loop. psxport's DrawOTag walk ran at DMA start and treated any
revisit as a console hang (psxport issue 0192).

## Fix

psxport issue 0225: a revisit ends that walk with one `[gpu:warn]` line. Only a table whose previous walk also ended
at a revisit, a cycle the guest never repairs, is the fatal fault.

## Shown

Two runs of the fixed build, 16:9, ires 0, fps60, sink 3840x2160, unpaced (`scratch/t3fix/fixA`, `fixB`; reduced
`fixA_after_win.jpg`, `fixB_after_win.jpg`, `fix*_log.txt`): `warp 4/7`, player 2 knocked out in both rounds. Each
run logs one `[gpu:warn] draw-list cycle` per round reset (383 nodes, buffer 1 table `0x800A8584`, then buffer 0
`0x800A7584`), draws the PERFECT and win-pose frames through the old fault point (146 fields after the KO) with
both shadows, plays round 2 and leaves the match for VS BATTLE SELECT (mode 10 phase 2) with `faults=0`.
