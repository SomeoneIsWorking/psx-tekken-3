# Tekken 3

The measured target, startup structure and display/projection ownership moved to the decomp:
`external/tekken3-decomp/docs/notes/executable.md` and `docs/notes/display-projection.md` there.

## The executable's identity

`executable.json` holds the size, SHA-256 and header fields of `SLUS_004.02`. The product checks all of them against the
disc it opens and refuses another one. It takes the disc from its argument, then `PSXPORT_TEKKEN3_DISC` or
`PSXPORT_DISC` in the environment or `.env`, then the first screen's choice, then a disc image in the repository's top
folder. No disc-derived file belongs in git.
