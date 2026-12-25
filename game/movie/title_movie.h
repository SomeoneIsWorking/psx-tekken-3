// The title's movie, the theater's films and the endings, played by psxport's native Fmv; retail's libds/MDEC stream
// stalls (issue 0028).
#pragma once

class Core;

namespace tekken3::movie {

// Replaces phase 2 of MovieStep in both overlays that hold it (0x800E1374 for mode 3, 0x800FDFE4 for mode 19): one
// movie frame per host turn, each on the field the stream's read delivers it, ending where retail does (the
// descriptor's frame count), then retail's own stop path and phase-5 result (-1 at the end, -2 when Start skipped it).
void installOverrides(Core &core);

} // namespace tekken3::movie
