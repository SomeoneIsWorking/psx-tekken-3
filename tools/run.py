#!/usr/bin/env python3
"""Build and start Tekken 3 where cpp-build does not (run.sh). The game finds and checks its own disc."""

from __future__ import annotations

import os
from collections.abc import Sequence
from pathlib import Path

from port import launcher
from port.launch_environment import player_environment

ROOT = Path(__file__).resolve().parents[1]


def launch(disc: str | None, prepare_only: bool) -> None:
    launcher.preflight()
    program = launcher.build_product(ROOT, "tekken3_port", os.environ)
    if prepare_only:
        launcher.say("Tekken 3 is built and ready.")
        return
    arguments = [str(Path(disc).expanduser().resolve())] if disc else []
    launcher.exec_product(program, arguments, player_environment(os.environ, product="tekken3"), ROOT)


def main(argv: Sequence[str] | None = None) -> int:
    args = launcher.argument_parser(__doc__).parse_args(argv)
    return launcher.main(lambda: launch(args.disc, args.prepare_only))


if __name__ == "__main__":
    raise SystemExit(main())
