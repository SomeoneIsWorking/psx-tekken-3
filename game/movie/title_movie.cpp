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

constexpr std::uint32_t kMode = 0x800AE204u;

// The movie player is linked into two overlays: the same code and the same movie block at other addresses.
struct Player {
  std::uint16_t mode;                // the only mode that calls it
  std::uint32_t step;                // MovieStep
  std::uint32_t block;               // the movie block, whose first word is the CdlLOC of the first sector
  std::uint32_t stopDecodeCallbacks; // the retail stop path
  std::uint32_t stopDmaCallback;
  std::uint32_t clearScreen;
};
// Overlay 05, the title's movie (mode 3, 0x800DB1B8).
constexpr Player kTitle{3u, 0x800E1374u, 0x800EC4D8u, 0x800E2054u, 0x800E22F0u, 0x800E0DFCu};
// Overlay 08, the theater's films and the endings (mode 19, 0x800FF0C4).
constexpr Player kTheater{19u, 0x800FDFE4u, 0x801143F8u, 0x80105560u, 0x801057FCu, 0x800FDA2Cu};

// Offsets in the movie block, which the setup (0x800E1048 in overlay 05) writes.
constexpr std::uint32_t kLastLoc = 0x18u;
constexpr std::uint32_t kKeepsDrive = 0x3Cu; // nonzero: the stop leaves the drive running
constexpr std::uint32_t kExitFlagA = 0x44u;
constexpr std::uint32_t kExitFlagB = 0x46u;
constexpr std::uint32_t kResult = 0x4Eu;
constexpr std::uint32_t kPhase = 0x50u;
constexpr std::uint32_t kOpenDelay = 0x52u;
// Descriptor +6: MovieStep's next-frame read (0x800E1D0C) ends the movie on a stream frame number at or past it.
constexpr std::uint32_t kEndFrame = 0x64u;
constexpr std::uint32_t kDecodeContext = 0x80u;

constexpr std::uint16_t kPhaseOpening = 1u;
constexpr std::uint16_t kPhasePlaying = 2u;
constexpr std::uint16_t kPhaseClosing = 5u;
constexpr std::uint16_t kResultEnded = 0xFFFFu;
constexpr std::uint16_t kResultSkipped = 0xFFFEu;

// Resident calls of the stop path.
constexpr std::uint32_t kDecDctReset = 0x80082B98u;
constexpr std::uint32_t kCdAudioFade = 0x8006BC98u;
constexpr std::uint32_t kDsFlush = 0x8008F660u;
// DsControl (0x80090D88) without its sync spin: a call nested in a native cannot see the drive answer.
constexpr std::uint32_t kDsCommandQueue = 0x8008EE48u;
constexpr std::uint32_t kCdlPause = 9u;

std::int32_t lbaAt(Core &core, std::uint32_t loc) {
  return psx::cd::msfToLba(static_cast<std::uint8_t>(core.mem_r8(loc)),
                           static_cast<std::uint8_t>(core.mem_r8(loc + 1u)),
                           static_cast<std::uint8_t>(core.mem_r8(loc + 2u)));
}

bool open(Core &core, const Player &player) {
  const std::int32_t first = lbaAt(core, player.block);
  const std::int32_t last = lbaAt(core, player.block + kLastLoc);
  if (first < 0 || last < first) {
    lucent::error("tekken3-movie", "movie block holds no sector range ({}..{}); the movie is not played", first, last);
    return false;
  }
  const auto sectors = static_cast<std::uint32_t>(last - first + 1);
  const auto endFrame = static_cast<int>(core.mem_r32(player.block + kEndFrame));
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
void stop(Core &core, const Player &player, bool skipped) {
  psx::cpu::callGuestNow(core, "tekken3 movie stop StopDecodeCallbacks", player.stopDecodeCallbacks, 0u);
  psx::cpu::callGuestNow(core, "tekken3 movie stop StopDmaCallback", player.stopDmaCallback, 0u);
  psx::cpu::callGuestNow(core, "tekken3 movie stop DecDctReset", kDecDctReset);
  psx::cpu::callGuestNow(core, "tekken3 movie stop CdAudioFade", kCdAudioFade, 0u, 0xFFFFFFFFu);
  if (core.mem_r16(player.block + kKeepsDrive) == 0) {
    psx::cpu::callGuestNow(core, "tekken3 movie stop DsFlush", kDsFlush);
    psx::cpu::callGuestNow(core, "tekken3 movie stop DsCommandQueue", kDsCommandQueue, kCdlPause, 0u, 0u);
  }
  core.mem_w16(player.block + kPhase, kPhaseClosing);
  core.mem_w16(player.block + kExitFlagA, 0u);
  core.mem_w16(player.block + kExitFlagB, 0u);
  core.mem_w16(player.block + kResult, skipped ? kResultSkipped : kResultEnded);
  core.r[psx::cpu::kA0] = player.block + kDecodeContext;
  core.r[psx::cpu::kA1] = 0u;
  (void)psx::cpu::dispatchGuestOrPropagate(core, player.clearScreen, "tekken3 movie clear");
}

template <const Player &player> void movieStepOverride(Core *core) {
  const std::uint16_t phase = core->mem_r16(player.block + kPhase);
  const bool opening = phase == kPhaseOpening && core->mem_r16(player.block + kOpenDelay) == 1u;
  if (core->mem_r16(kMode) != player.mode || (!opening && phase != kPhasePlaying)) {
    (void)psx::cpu::callOriginalOrPropagate(*core, player.step);
    return;
  }
  Fmv &fmv = core->game->fmv;
  if (opening) {
    core->mem_w16(player.block + kOpenDelay, 0u);
    core->mem_w16(player.block + kPhase, kPhasePlaying);
    if (!open(*core, player)) {
      stop(*core, player, false);
      return;
    }
  } else {
    fmv.step();
  }
  if (!fmv.finished()) {
    // One movie frame per host turn; the spanning mode-3 call re-enters here.
    psx::cpu::requestExecutionExit(
        *core,
        psx::cpu::ExecutionResult{psx::cpu::ExecutionExitReason::CooperativeYield, player.step, 0, "movie frame"});
    return;
  }
  // The frame driver delivers the step's fields after this turn.
  lucent::info("tekken3-movie",
               "field {}: movie {} after {} frames",
               core->game->timing.displayField() + static_cast<std::uint64_t>(fmv.stepFields()),
               fmv.skipped() ? "skipped" : "ended",
               fmv.framesPlayed());
  stop(*core, player, fmv.skipped());
}

} // namespace

void installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kTitle.step, "Tekken3::titleMovieStep", movieStepOverride<kTitle>);
  psx::cpu::installNativeOverride(core, kTheater.step, "Tekken3::theaterMovieStep", movieStepOverride<kTheater>);
}

} // namespace tekken3::movie
