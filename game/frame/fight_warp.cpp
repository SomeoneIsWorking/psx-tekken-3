#include "frame/fight_warp.h"

#include <lucent/log.h>

namespace tekken3::frame {

std::string FightWarp::arm(std::uint32_t game, std::uint32_t first, std::uint32_t second) {
  request_ = Request{game, first, second};
  started_ = false;
  return lucent::format("ok: game type {} warp armed, characters {} and {}", game, first, second);
}

void FightWarp::apply(Machine &machine) {
  if (!request_) {
    return;
  }
  const std::uint16_t mode = machine.read16(kMode);
  if (!started_ && mode == kMenuMode && machine.read16(kPhase) == kMenuChoosing) {
    machine.call3({kGameStart, kGameStartReturn}, {request_->game, kPadOne, 0u});
    machine.call1({kMenuLeave, kMenuLeaveReturn}, 1u);
    started_ = true;
    lucent::info("tekken3-warp", "game type {} started from the main menu", request_->game);
    return;
  }
  if (started_ && mode == kSelectMode && machine.read16(kPhase) == kSelectWaiting) {
    for (std::uint32_t player = 0; player < 2u; ++player) {
      const std::uint32_t chosen = player == 0u ? request_->first : request_->second;
      machine.write32(kSelection + player * kSelectionStride + kSelectionChoice, chosen << 2u);
    }
    machine.write16(kPhase, kSelectExit);
    lucent::info("tekken3-warp", "character select taken: {} vs {}", request_->first, request_->second);
    request_.reset();
    started_ = false;
    return;
  }
  if (started_ && mode == kOnePlayerSelectMode && machine.read16(kPhase) == kOnePlayerSelectWaiting) {
    for (std::uint32_t player = 0; player < 2u; ++player) {
      const std::uint32_t record = kOnePlayerSelection + player * kOnePlayerSelectionStride;
      machine.write32(record, player == 0u ? request_->first : request_->second);
      machine.write32(record + 4u, 0u);
    }
    machine.write16(kPhase, kOnePlayerSelectExit);
    lucent::info("tekken3-warp", "one-player select taken: {} (other side {})", request_->first, request_->second);
    request_.reset();
    started_ = false;
  }
}

} // namespace tekken3::frame
