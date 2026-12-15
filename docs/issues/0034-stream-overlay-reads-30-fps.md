---
id: 34
title: The stream overlay reads 30 fps
symptom: playing on the Ally through a stream, the frame-rate overlay never went over 30 and read 18 at the fault dialog
state_items: S008
tags: tekken3,cadence,cost
status: resolved
created: 2026-12-10
updated: 2026-12-15
---

## Report

User, 2026-12-10, on the Ally through a stream: the stream overlay never read above 30 fps; it read 18 at the fault box
of issue 0033.

## Measured

Unpaced runs on Fedora at ires 0, fps60, 16:9, sink 3840x2160 with `PSXPORT_DEBUG=perf`
(`scratch/t3fix/cad1`, `after1`, `after2`), counting presents (`frame`), the guest's VBlank field word
`0x8009AC68` and the frame counter `0x800AFA4C` over a window in each scene:

| scene | presents | guest fields | logic frames |
|---|---|---|---|
| title menu (mode 4) | 245 | 245 | 245 |
| fight (mode 8 phase 8) | 484 | 484 | 484 |
| character select (mode 10) | 243 | 243 | 243 |

The port runs and presents one logic frame per field, a full 60. The run-end `[playcheck] cadence:` line plans
4,126 presents over 8,015 vblanks only because the boot movie's held fields (`native_fmv` `heldFor`) count into the
next planned present. The frame driver now meters its frames (`[perf] cpu`): game logic p50 21.0, p99 45.6 million
host instructions per frame, presenting 0.1. The GPU side spent 253 texture copies and 58 Mpx of copies per present
on interlace field selection (issue 0024), three times the 19.4 Mpx it shaded. psxport issue 0226 removed that:
11 copies and 35 Mpx per present, and render-thread work fell from 23.3k to 13.6k million instructions per run.

## Not established

The Ally's own presents were not measured: it was unreachable, and pacing needs the player's display. At the fault
dialog the game had stopped, so the 18 there measures the dialog. A swapchain with no free image skips that
field's sink (`render/present_sink.h` `acquireSink`, non-blocking); whether that halves the shown rate under the
Ally's compositor and stream is the next thing to read from a run there (`[playcheck] presents:`, `[sinkidle]`).

## Cause (2026-12-15): the host compositor, external

The stream ran from this Fedora PC to the Ally, with the PC's TV off. The desktop compositor stops pacing frames
for an output that is off, so every app on it runs slow there; Moonlight/Sunshine show the same. The user fixed it
in openSU 7339666b (2026-12-12, openSU issue 302): with the TV off KDE let openSU's window update at about 20 Hz, its held frames used up Gamescope's 4 capture buffers and capture fell to the window's pace; the stage now asks for 8. No psxport or title change. A stream still at 30 on a build with it is openSU's step-down or Quality-priority floor.

Checked on HEAD that psxport does not halve presents when its window gets no frame callbacks: a never-mapped
Wayland surface (MAILBOX) through a VS warp, 5,000 fields at ires 0, fps60, 16:9, sink 3840x2160, unpaced
(`scratch/reports-1215/cad2`), presented every field (`presentseq` `fields=1/1` throughout the fight) with 18
`[sinkidle]` skips over the run and `[playcheck] presents:` p50 4.25 ms; GPU 3.9-5.5 ms per fight present at 8x on
the RX 6700 (`gputime`). `acquireSink` skips only when SDL's in-flight fence is unsignalled; the pinned SDL fork's
`vkAcquireNextImageKHR` itself waits without timeout (`SDL_gpu_vulkan.c`), so a compositor that holds every image
would hold the guest thread, not halve the presents.
