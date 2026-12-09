---
id: 28
title: The movie in the title/attract mode never plays; the screen is black for about 1,200 fields each time
status: resolved
symptom: from boot, fields ~250 to 1,442 are black, then the title menu shows before NAMCO PRESENTS; every attract cycle repeats a black stretch of the same length before the menu
state_items: S003,S008
tags: tekken3,fmv,mdec,cd-stream
created: 2026-10-29
updated: 2026-12-09
---

## Reproduction

`build/agent/bin/tekken3_port` hidden, unpaced, any aspect, `PSXPORT_DEBUG=mdecdma,fmv,cdc`, 1,500 fields. Mode 3
(`0x800DB1B8`) spans 1,219 host turns (684M guest cycles, `guest-call` line) and presents black throughout.

## Measured

Inside that call the guest sets mode `0xC0`, SetLoc 51:40:06 and ReadS (`0x1B`): a streamed movie. The drive delivers
7 sectors (`file=1 chan=1 submode=0x48`, video) and no more. MDEC DMA0 starts with 58,336 words and is deferred
("no decode command in flight"), DMA1 out waits with `canread=0`; about 3 s later both are force-stopped and abandoned,
the stream is paused and the mode continues to the menu.

## Not established

Whether the stream stops because a sector INT is lost under instant reads (the class the CD ready order in
`game/cd/sector_ready_order.cpp` handles for the loader, issues 0020, 0027) or because the MDEC decode command never
reaches the device. Retail order (movie, then title) is not confirmed against an independent emulator.

## Proper fix

Trace the stream's ready callback and the MDEC command writes from the 7th sector on, find the first divergence from the
retail order, and fix it at that owner (the title's CD order or psxport's MDEC/CD devices). No movie skip or stub.

## Update 2026-11-17

Still black from field 197 to 1,416 on HEAD (`scratch/t3pass/boot`), and Start at field 900 does nothing
(`scratch/t3pass/skipmovie`). Retail's step `0x800E1374` (phase `0x800EC528` = 2) decodes a frame (`0x800E1C48`),
shows it, parses the pad itself (`0x80029DC0(0)`) and only then tests Start in `0x800ADD68`/`0x800ADD6A` bit `0x800`;
on Start it stops the stream (`0x800E2054`, `0x800E22F0`, `0x80082B98`, `0x8006BC98(0,-1)`, CD Pause) and ends with
`0x800EC526` = -2. With no decoded frame the test is never reached, so the movie's Start skip waits on this issue.

The movie the title asks for (kind `0x800A05DC` = 3, table `0x800B9C70`, entry 0 → descriptor 21 of `0x800B981C`)
leaves its first sector in `0x800EC548` = 231,752; the drive's SetLoc is 51:40:06 (LBA 232,356), so the descriptor
is not a bare LBA. Toy Story 2 plays its guest-requested movie through psxport's native `Fmv`
(`psx-toy-story-2/game/fmv/movie_player.cpp`); doing the same here needs that mapping and the stream's channel.

## Transcripts (2026-12-05)

The 2026-11-17 Tekken 3 pass reported the movie still never decodes a frame and cannot be skipped. Its follow-up started a native movie owner (`game/movie/title_movie.*`, the `runtime.cpp` and `CMakeLists.txt` wiring), but that agent stopped mid-build the same evening; the work is uncommitted in the tree, never shown working and not on `main`. No user remark; it stays open.

## Fix (2026-12-09)

The guest's own stream path never decodes here, so the title movie is played by psxport's `Fmv` (`game/movie/title_movie.cpp`): the override takes `MovieStep` phase 1 (reads the first and last CdlLOC retail's setup wrote) and phase 2 (one `Fmv` frame per host turn); Start ends `Fmv`, and the retail stop path runs (decode callbacks, DMA callback, `DecDctReset`, `CdAudioFade`, flush, drive pause queued, phase 5, result, then the screen clear `0x800E0DFC` as the step's tail because it spans fields). The movie's frames were garbage because its bitstream is version 3, whose DC values are Huffman-coded differences; `Fmv` now decodes them (`runtime/psx/movie/fmv_decode.cpp`, version 2 unchanged).

Shown hidden at 16:9 (`ires` auto, 3840x2160): the movie from field 199, Start at field 300 skips at 324 and the title menu shows 20 fields later; unskipped it ends after 1,950 frames at field 2,150 and the same menu follows (`scratch/movie/skipfinal`, `scratch/movie/end3`, `scratch/movie/shots/e_sheet.png`).

## Movie clock (2026-12-09)

The first fix ended the movie after 1,950 frames at field 2,150, 104 s after it began, over 98.24 s of XA audio.
The stream (LBA 232,356, 14,736 sectors) holds 1,950 frames of 256x224 and 1,842 XA sectors (37.8 kHz stereo, one
every 8 sectors); at the double-speed drive's 150 sectors/s its frames come 15 sectors per 2, 20 fps, three fields
a frame. Retail's `MovieStep` phase 2 starts the MDEC on the frame it holds, spins on `StGetNext` (`0x800E1D0C`,
600-field timeout) for the next one, waits for the decode, then `VSync(0)` and swaps the display: each frame shows
on the first field after the stream has delivered it, and the read stops when `StGetNext` yields a frame number at
or past the descriptor's frame count (`+6`, `0x800EC53C` = 1,942), after which phase 3 stops the stream and
`CdAudioFade` cuts the audio. Two defects: psxport's `MovieClock` took an 8-sector frame slot from one pair of
frame ends (the stream has no whole-sector slot; psxport issue 0224), so the picture ran 8/7.5 slow; and each
movie frame was one guest field, with the guest's own display committed between movie frames.

Fixed: `Fmv` dues each frame when its last chunk has been read and ends at retail's frame count
(`Fmv::endAtFrame`); the frame driver, while `Fmv` presents, commits the step unpresented and delivers the fields
the step's frame was held for (`CoreMachine::commitMovieFields`), so guest time follows the movie.

Shown hidden, unpaced, `ires` auto, fps60, 3840x2160 (`scratch/t3clock/full1`..`full3`, `movie_report.py`,
`str_layout.py` for the stream): the movie begins at field 199; frames 1, 2, 3, 100, 500, 1,000, 1,500 and 1,941
show on movie fields 3, 6, 9, 300, 1,496, 2,991, 4,487 and 5,806, the fields each frame's last sector computes;
the audio playing at each is the XA sector beside that frame's sectors (frame 100: its last chunk sector 749, XA
sector 751); the movie ends on field 6,008 (199 + 5,809, frame 1,942 read at 97.1 s) after 1,941 frames and 97.0 s
of wall time.
Three unskipped runs give the same frame, time and hold for all 1,941 frames. Start held from step 300 skips at
frame 124 (field 570) and the title menu follows (`scratch/t3clock/skip`). Open: retail shows frame n only once
frame n+1 has been read (its MDEC decode runs while the next frame is fetched), about one frame (50 ms) later
against the audio than `Fmv`'s schedule.
