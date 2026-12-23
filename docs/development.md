# Building and working on Tekken 3 Revamped

## How it works

The port runs the original game's program from the player's disc. The parts it owns (the frame loop, loading, the wide
picture, the frames in between, saves, options) are C++ that replaces the game's own functions; everything else is
translated to the computer's own instructions as it runs, by [psxport](https://github.com/SomeoneIsWorking/psxport).
Nothing from the game is translated ahead of time or shipped.

`game/` holds everything that belongs to Tekken 3. psxport is the live checkout at `external/psxport`; `run.sh`
fetches it when it is missing.

## Run from source

`./run.sh` fetches psxport, builds the game and starts it; on Linux that is `cpp-build run`, which builds into
`build/run`. It needs `uv`, Git, CMake, Ninja and a C++20 compiler. `./run.sh /path/to/disc.chd` plays that disc. The disc comes from the game's first
screen, the environment, `.env` (see `.env.example` where there is one) or a `.chd` in the repository's top folder.

## Build

```sh
CC=clang CXX=clang++ uv run --frozen python external/psxport/tools/port/consumer_build.py --build build/agent --target tekken3_port
```

There are no unit tests: a change is checked in the running game.

On Linux, `uv run --frozen cpp-build build --build build/cpp` builds from `build.toml` instead. A new source file goes in
both `build.toml` and `CMakeLists.txt`, which every other host and CI use.

## Where things are

- [project-goals.md](project-goals.md): what the port is for
- [project-state.md](project-state.md): what works, feature by feature, with the evidence
- [codemap.md](codemap.md): which file owns what
- [features.md](features.md): where the game joins psxport's features
- [re-frontier.md](re-frontier.md): the reverse-engineering steps and their evidence
- [issues/](issues/): open and closed problems
- [plans/](plans/): planned and finished features
- [`external/tekken3-decomp`](../external/tekken3-decomp): Reverse-engineering notes
