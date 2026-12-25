# Codemap

Where code lives in the Tekken 3 port. Capability state is in `docs/project-state.md`, feature hops in
`docs/features.md`, the evidence chain in `external/tekken3-decomp/docs/re-frontier.md`, atomic work in `docs/issues/`. The framework
side is `external/psxport/docs/codemap.md`.

Product path: `run.sh` → `cpp-build run` (Linux) or `tools/run.py` → the framework main (`psxport_add_product`, target
`tekken3_port`) → `psx::host::ProductHost` over `tekken3::createCatalog` → `TitleSession` → `tekken3::Runtime`
(`registerOverrides`, `startProgram`) → `tekken3::frame::FrameDriver::stepFrame` once per display field on
psxport's Lightrec executor.

Frame loop: owned. `FrameDriver` runs the main loop body (`FiniteFrame::step`, retail `0x80028BCC`) one field per step; the leading VSync(0) of `0x800B0954` is removed.

## Placement rules

- Everything is in namespace `tekken3` (sub-namespaces `frame`, `execution`, `cd`, `render`, `widescreen`,
  `field`, `loader`, `movie`). `game/` is the only first-party include root: `"frame/finite_frame.h"`; psxport headers
  are bare.
- Per-Core title state lives on `tekken3::Session`, reached through `session(core)`; the runtime holds only what
  is the same for every Core (stock VSync and pad bindings, the widescreen policy).
- Guest calls from the frame go through `frame::Machine`, so the frame sequence is tested on a recorder and
  shipped on `CoreMachine`. A guest call that must return goes through `execution::FiniteGuestCall`.
- A measured address enters the decomp's symbol map (`external/tekken3-decomp/config/symbols/`) first, then its
  owner's header under the same name until the constants are generated (`docs/plans/`).
- psxport (`external/psxport`, a link to the live checkout) owns the executor, override keys, the stock
  VSync/pad classes and presentation. This repository supplies addresses and title behaviour.
- `external/tekken3-decomp` (submodule, ours, MIT) is the decomp of `SLUS_004.02`: splat config, symbol map, RE
  notes. `external/tekken3-xport` (submodule, MIT) is the community non-matching C, a reading aid.

## Owners

| Owner | Path | What it owns |
|---|---|---|
| `createCatalog` | `game/product/catalog.*` | The one-title catalog over the `SLUS_004.02` identity (generated from `titles/tekken3/executable.json`), provisioned under `scratch/bin` |
| `tekken3::Runtime` | `game/runtime/runtime.*` | The `GameRuntime`: `StockVSync` at `0x800859A8` answering from `0x8009AC68`, `StockPadBuffers`, the frame/CD/GPU/projection natives, `startProgram` into the boot prefix, Record without interpolation, the `warp` command |
| `tekken3::Session`, `session(core)` | `game/runtime/session.*` | The per-Core projection plan the widescreen overrides latch and read |
| `frame::Machine`, `FiniteFrame` | `game/frame/finite_frame.*` | The guest main-loop bodies replaced natively: boot prefix `0x80028BA0`, the two retail initializers as spanning calls, frame barrier `0x800296C4`, display init `0x800B0954` without its VSync wait, and the field step |
| `ui::PromptIcons` | `game/ui/prompt_icons.*` | The command lists' limb pictures, the records page's buttons and the words that name a button, as the set keys |
| `keyLayout`, `touchLayout`, `keepRetailLimbs` | `game/runtime/controls.*` | The actions on keyboard, controller and touch screen (reasons: `docs/controls.md`); the game's KEY CONFIG kept at its defaults |
| `frame::FrameDriver`, `CoreMachine` | `game/frame/frame_driver.*` | One display field: logic frame, an armed warp at a boundary with no guest call in flight, then `FiniteFrame::step`; holds the `ResumableGuestCall` a mode body spans fields with |
| `tekken3::DebugMenu` | `game/debug/debug_menu.*` | The title debug menu (psxport `TitleDebugMenu`): the warp catalogue (game, p1, p2) |
| `frame::FightWarp` | `game/frame/fight_warp.*` | The fight arrival: the title menu's game start (`0x800DA910` with any game type that fights, then `0x8007C30C(1)`), then the select's own exit with the choices written: mode 10 phase 3 (VS, Tekken Ball) or mode 9 phase 2 (arcade) |
| `frame::ScreenSkip` | `game/frame/screen_skip.*` | Start on a held screen with no retail Start route, through its own terminal transition: the VS screen (mode 8 phase 4 to phase 5) |
| `execution::FiniteGuestCall` | `game/execution/finite_guest_call.*` | A guest call that must return within a field, and the account of one that did not |
| `tekken3::loader` facts | `game/cd/loader_lifecycle.h` | The decoded CD-read lifecycle: wait byte, chain record, callbacks |
| `cd::installOverrides` | `game/cd/sector_ready_order.*` | Selects at-once libds streams (`CdController::stream_timing`) and keeps their order: class-2 completion before the first sector, ISR before the INT flush |
| `movie::installOverrides` | `game/movie/title_movie.*` | `MovieStep` phase 2 of the title (overlay 05) and of the Theater and endings (overlay 08) on psxport's `Fmv`, then retail's stop path and phase-5 result |
| `render::MainTable` | `game/render/main_table.*` | The main ordering table: a clear (`FUN_800817F8`) drops its host packets; the end of a frame (`FUN_80029A28`) reorders it and keeps the empty entries host packets hang on |
| `render::FighterJoints` | `game/render/fighter_joints.*` | `FUN_80036CAC`, one body part: the vertices it averages between two parts get exact places (issue 0046) |
| `render::installOverrides` | `game/render/gpu_queue_timeout.*` | The libgpu queue timeout (`0x8007E8F0`, `0x8007E924`) on the guest field word |
| `widescreen::WidescreenProjection` | `game/widescreen/widescreen.*` | the guest keeps its retail view and `FUN_80080A40` only latches the plan; the stage and effect clippers cull at the canvas |
| `widescreen::GroundGrid` | `game/widescreen/ground_grid.*` | `FUN_80048FF8`, the tiled ground, culling at the canvas columns, and its copies one grid width to each side where they reach a margin; 4:3 runs the retail body |
| `widescreen::MarginPicture` | `game/widescreen/margin_picture.*` | Whether the table the frame callback draws (`g_PriorBuffer`) holds picture in the margins: one answer per buffer, set by a body that ran the stage clipper or drew anything; 2D screens pillarbox, an empty table keeps its buffer's answer (issue 0035) |
| `widescreen::StageBackdrop` | `game/widescreen/stage_backdrop.*` | `StageDraw` (`FUN_8006D7CC`): the overlay backdrops mark their buffer as world; at 16:9 the columns retail never reaches, as host packets in their buckets: game type 8's (`FUN_800B4914`) beyond its seven 64x64 columns, Tekken Ball's (`FUN_800B5A48`) beyond its fifteen 32x32 columns, mirrored past the panorama's ends, plus its sky TILE's margins |
| `widescreen::BallGauges` | `game/widescreen/ball_gauges.*` | Tekken Ball's two charge gauges (overlay `FUN_800B49A8`) at the wide picture's bottom corners; installed only while that overlay is resident. Every other fight display is one block around the timer and stays |
| `save::ProgressSave` | `game/save/progress_save.*` | The one save file through retail's `FUN_8004BEC0` and `FUN_8004C240`; replaces the autosave `FUN_8004C3B8`: always on, creates the file, saves changed options too, keeps the copies of psxport's `CardAutosave` |
| `ui::OptionsMenu` | `game/ui/options_menu.*`, `assets/menu/` | OPTION MODE opens the port's menu in the game's look; its Records row shows overlay 05's page |
| `ui::PauseMenu` | `game/ui/pause_menu.*` | A fight's pause menu, with an OPTIONS row that opens the port's menu |
| `ui::GameOptions` | `game/ui/game_options.*` | The game's own options, kept in the settings file and given to the game |
| `widescreen::StageTileWedge` | `game/widescreen/stage_tile_wedge.*` | `FUN_8006D95C`'s 6x6 stage-tile selection for a wedge widened in the tangent domain |
| `field::kEntry`, `kCounter`, `readCounter` | `game/fieldclock/field_clock.*` | libetc VSync and the field count a negative mode returns |
| tools | `bootstrap.py`, `tools/` | The `external/psxport` fetch (`bootstrap.py`) and launcher where `cpp-build` does not run, RE probes |

## The frame turn

| Hop | Owner |
|---|---|
| product spine | `ProductHost` → `TitleSession`: `admitExecutable` (framework default) → `registerOverrides` → `startProgram` → `FrameDriver::runBootPrefix` |
| field | `FrameDriver::stepFrame`: `logicFrame`, `otAttr.beginLogicFrame`, warp, Start skip, `FiniteFrame::step` |
| step | barrier (pad, RCntCNT2 event), presentation commit, audio, CD/XA state, buffer and geometry select, the mode body, OT splice |
| guest that spans fields | a mode body or initializer runs as a resumable call; held fields still service pad, presentation and audio |
| presentation | psxport's record path replays the guest's GP0 output; one commit per field at the game's native 60 fps |

## Input, CD, widescreen, debug

| Concern | Owner |
|---|---|
| host pad | psxport `Pad::serviceFrame` (from `Machine::servicePad` in the barrier), then `Runtime::deliverPad` |
| libds/libcd | the guest's own; each stream sector is due once the guest has read the last (`ReadTiming::AtOnce`); `sector_ready_order` keeps its completion order |
| title movie | `movie::installOverrides` → psxport `Fmv` over the sector range retail's setup wrote; Start is `Fmv`'s skip |
| widescreen | `Runtime::guestWidescreenProjection` → `WidescreenProjection` latches into `Session::projectionPlan`; clippers and the stage wedge read that plan; 4:3 runs the retail bodies; `pictureBeyondBuffer` answers from `Session::marginPicture` for `g_PriorBuffer`, each buffer's answer latched by `FrameDriver::stepFrame` |
| warp | `DebugMenu` (`game/debug/debug_menu.*`, psxport `TitleDebugMenu`) → `FrameDriver::armWarp` → `FightWarp::apply` at a field boundary |
| Start skip | `FrameDriver::stepFrame` → `ScreenSkip::apply` at a field boundary, on the pad edges the last body saw |

## Where does it go?

| Responsibility | Owner |
|---|---|
| Composition or identity | `game/product/` |
| Framework-facing title policy | `game/runtime/` |
| Anything once per field, boot, or the debug warp | `game/frame/` |
| A guest call that must return | `game/execution/` |
| CD order or loader facts | `game/cd/` |
| The title movie | `game/movie/` |
| GPU queue deadline, the main ordering table, a fighter's vertices | `game/render/` |
| Projection, clipping, stage-tile visibility, a display at a side | `game/widescreen/` |
| The save file and autosave | `game/save/` |
| The options menu and the game's options | `game/ui/`, `assets/menu/` |
| Guest field clock facts | `game/fieldclock/` |
| Instruction semantics, machine sync, invalidation, input, presentation | `external/psxport` |
| An executable fact | `titles/tekken3/executable.json` |
