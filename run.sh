#!/bin/sh
cd "$(dirname "$0")" || exit 1
# macOS builds through CMake; so do the shortcuts that start build/player (PSXPORT_RUN_BUILT, set by psxport's tools).
if [ "$(uname)" = Linux ] && [ -z "${PSXPORT_RUN_BUILT:-}" ]; then
  exec uv run --frozen cpp-build run -- "$@"
fi
exec uv run --frozen python bootstrap.py "$@"
