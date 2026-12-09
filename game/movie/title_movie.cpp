#include "movie/title_movie.h"

#include "cd_position.h"
#include "core.h"
#include "execution_control.h"
#include "execution_exit.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "native_fmv.h"

#include <lucent/log.h>

#include <cstdint>

namespace tekken3::movie {
namespace {

// Overlay 05 MovieStep; mode 3 (0x800DB1B8) is its only caller.
constexpr std::uint32_t kMovieStep = 0x800E1374u;
constexpr std::uint32_t kMode = 0x800AE204u;
constexpr std::uint16_t kTitleMode = 3u;

// The movie block 0x800EC4D8: CdlLOCs of the first and last sector, written by the setup 0x800E1048.
constexpr std::uint32_t kFirstLoc = 0x800EC4D8u;
constexpr std::uint32_t kLastLoc = 0x800EC4F0u;
// Descriptor +6: MovieStep's next-frame read (0x800E1D0C) ends the movie on a stream frame number at or past it.
constexpr std::uint32_t kEndFrame = 0x800EC53Cu;
constexpr std::uint32_t kKeepsDrive = 0x800EC514u; // nonzero: the stop leaves the drive running
constexpr std::uint32_t kExitFlagA = 0x800EC51Cu;
constexpr std::uint32_t kExitFlagB = 0x800EC51Eu;
constexpr std::uint32_t kResult = 0x800EC526u;
constexpr std::uint32_t kPhase = 0x800EC528u;
constexpr std::uint32_t kOpenDelay = 0x800EC52Au;
constexpr std::uint32_t kDecodeContext = 0x800EC558u;

constexpr std::uint16_t kPhaseOpening = 1u;
constexpr std::uint16_t kPhasePlaying = 2u;
constexpr std::uint16_t kPhaseClosing = 5u;
constexpr std::uint16_t kResultEnded = 0xFFFFu;
constexpr std::uint16_t kResultSkipped = 0xFFFEu;

// The retail stop path (0x800E14FC / 0x800E1648).
constexpr std::uint32_t kStopDecodeCallbacks = 0x800E2054u;
constexpr std::uint32_t kStopDmaCallback = 0x800E22F0u;
constexpr std::uint32_t kDecDctReset = 0x80082B98u;
constexpr std::uint32_t kCdAudioFade = 0x8006BC98u;
constexpr std::uint32_t kDsFlush = 0x8008F660u;
// DsControl (0x80090D88) without its sync spin: a call nested in a native cannot see the drive answer.
constexpr std::uint32_t kDsCommandQueue = 0x8008EE48u;
constexpr std::uint32_t kCdlPause = 9u;
constexpr std::uint32_t kClearMovieScreen = 0x800E0DFCu;

std::int32_t lbaAt(Core &core, std::uint32_t loc) {
  return psx::cd::msfToLba(static_cast<std::uint8_t>(core.mem_r8(loc)),
                           static_cast<std::uint8_t>(core.mem_r8(loc + 1u)),
                           static_cast<std::uint8_t>(core.mem_r8(loc + 2u)));
}

bool open(Core &core) {
  const std::int32_t first = lbaAt(core, kFirstLoc);
  const std::int32_t last = lbaAt(core, kLastLoc);
  if (first < 0 || last < first) {
    lucent::error("tekken3-movie", "movie block holds no sector range ({}..{}); the movie is not played", first, last);
    return false;
  }
  const auto sectors = static_cast<std::uint32_t>(last - first + 1);
  const auto endFrame = static_cast<int>(core.mem_r32(kEndFrame));
  lucent::info("tekken3-movie",
               "field {}: movie LBA {}..{} ({} sectors), ends at frame {}",
               core.game->timing.displayField(),
               first,
               last,
               sectors,
               endFrame);
  if (!core.game->fmv.begin(static_cast<std::uint32_t>(first), sectors * psx::cd::kDataSectorBytes)) {
    return false;
  }
  core.game->fmv.endAtFrame(endFrame);
  return true;
}

// Retail's stop path (0x800E14FC..0x800E155C): the calls that return in a turn, then the phase-5 state, then the
// screen clear last: it spans fields, so it is entered as the step's tail and returns to the step's caller.
void stop(Core &core, bool skipped) {
  psx::cpu::callGuestNow(core, "tekken3 movie stop StopDecodeCallbacks", kStopDecodeCallbacks, 0u);
  psx::cpu::callGuestNow(core, "tekken3 movie stop StopDmaCallback", kStopDmaCallback, 0u);
  psx::cpu::callGuestNow(core, "tekken3 movie stop DecDctReset", kDecDctReset);
  psx::cpu::callGuestNow(core, "tekken3 movie stop CdAudioFade", kCdAudioFade, 0u, 0xFFFFFFFFu);
  if (core.mem_r16(kKeepsDrive) == 0) {
    psx::cpu::callGuestNow(core, "tekken3 movie stop DsFlush", kDsFlush);
    psx::cpu::callGuestNow(core, "tekken3 movie stop DsCommandQueue", kDsCommandQueue, kCdlPause, 0u, 0u);
  }
  core.mem_w16(kPhase, kPhaseClosing);
  core.mem_w16(kExitFlagA, 0u);
  core.mem_w16(kExitFlagB, 0u);
  core.mem_w16(kResult, skipped ? kResultSkipped : kResultEnded);
  core.r[psx::cpu::kA0] = kDecodeContext;
  core.r[psx::cpu::kA1] = 0u;
  (void)psx::cpu::dispatchGuestOrPropagate(core, kClearMovieScreen, "tekken3 movie clear");
}

void movieStepOverride(Core *core) {
  const std::uint16_t phase = core->mem_r16(kPhase);
  const bool opening = phase == kPhaseOpening && core->mem_r16(kOpenDelay) == 1u;
  if (core->mem_r16(kMode) != kTitleMode || (!opening && phase != kPhasePlaying)) {
    (void)psx::cpu::callOriginalOrPropagate(*core, kMovieStep);
    return;
  }
  Fmv &fmv = core->game->fmv;
  if (opening) {
    core->mem_w16(kOpenDelay, 0u);
    core->mem_w16(kPhase, kPhasePlaying);
    if (!open(*core)) {
      stop(*core, false);
      return;
    }
  } else {
    fmv.step();
  }
  if (!fmv.finished()) {
    // One movie frame per host turn; the spanning mode-3 call re-enters here.
    psx::cpu::requestExecutionExit(
        *core,
        psx::cpu::ExecutionResult{psx::cpu::ExecutionExitReason::CooperativeYield, kMovieStep, 0, "movie frame"});
    return;
  }
  // The frame driver delivers the step's fields after this turn.
  lucent::info("tekken3-movie",
               "field {}: movie {} after {} frames",
               core->game->timing.displayField() + static_cast<std::uint64_t>(fmv.stepFields()),
               fmv.skipped() ? "skipped" : "ended",
               fmv.framesPlayed());
  stop(*core, fmv.skipped());
}

} // namespace

void installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kMovieStep, "Tekken3::movieStep", movieStepOverride);
}

} // namespace tekken3::movie
