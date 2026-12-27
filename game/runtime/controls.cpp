#include "runtime/controls.h"

#include "core.h"
#include "frame/screen_skip.h"
#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>
#include <cstdint>

namespace tekken3 {
namespace {

using namespace psx::input;

constexpr std::uint16_t kLeftPunch = kButtonSquare;
constexpr std::uint16_t kRightPunch = kButtonTriangle;
constexpr std::uint16_t kLeftKick = kButtonCross;
constexpr std::uint16_t kRightKick = kButtonCircle;

constexpr std::array kLayout{
    KeyBinding{"up", "Jump, Sidestep", kButtonUp, {SDL_SCANCODE_W, SDL_SCANCODE_UP}, {kPadUp}},
    KeyBinding{"down", "Crouch, Sidestep", kButtonDown, {SDL_SCANCODE_S, SDL_SCANCODE_DOWN}, {kPadDown}},
    KeyBinding{"left_punch", "Left Punch", kLeftPunch, {SDL_SCANCODE_U, SDL_SCANCODE_KP_7}, {kPadWest}},
    KeyBinding{"right_punch", "Right Punch", kRightPunch, {SDL_SCANCODE_I, SDL_SCANCODE_KP_8}, {kPadNorth}},
    KeyBinding{"left_kick", "Left Kick", kLeftKick, {SDL_SCANCODE_J, SDL_SCANCODE_KP_4}, {kPadSouth}},
    KeyBinding{"right_kick", "Right Kick", kRightKick, {SDL_SCANCODE_K, SDL_SCANCODE_KP_5}, {kPadEast}},
    KeyBinding{"both_punches",
               "Both Punches",
               kLeftPunch | kRightPunch,
               {SDL_SCANCODE_O, SDL_SCANCODE_KP_9},
               {kPadRightShoulder}},
    KeyBinding{
        "both_kicks", "Both Kicks", kLeftKick | kRightKick, {SDL_SCANCODE_L, SDL_SCANCODE_KP_6}, {kPadRightTrigger}},
    KeyBinding{"left_throw",
               "Throw (Left Punch, Left Kick)",
               kLeftPunch | kLeftKick,
               {SDL_SCANCODE_H, SDL_SCANCODE_KP_1},
               {kPadLeftShoulder}},
    KeyBinding{"right_throw",
               "Throw (Right Punch, Right Kick)",
               kRightPunch | kRightKick,
               {SDL_SCANCODE_SEMICOLON, SDL_SCANCODE_KP_2},
               {kPadLeftTrigger}},
    KeyBinding{"pause",
               "Pause, Confirm",
               kButtonStart,
               {SDL_SCANCODE_RETURN, SDL_SCANCODE_P, SDL_SCANCODE_KP_ENTER},
               {kPadStart}},
    KeyBinding{"back", "Back", kButtonSelect, {SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_TAB}, {kPadBack}},
};

// The limbs stand as they do on the fighter: punches above, kicks below, left on the left. The stick moves.
// All of them stand in the margin beside the 4:3 picture of a 20:9 phone, 2.5 units wide, where no gauge is.
constexpr std::array kTouch{
    TouchButton{"left_punch", "punch", kLeftPunch, TouchCorner::BottomRight, 1.85F, 1.9F, 1.2F},
    TouchButton{"right_punch", "punch", kRightPunch, TouchCorner::BottomRight, 0.62F, 1.9F, 1.2F},
    TouchButton{"left_kick", "kick", kLeftKick, TouchCorner::BottomRight, 1.85F, 0.66F, 1.2F},
    TouchButton{"right_kick", "kick", kRightKick, TouchCorner::BottomRight, 0.62F, 0.66F, 1.2F},
    TouchButton{
        "left_throw", "use", kLeftPunch | kLeftKick, TouchCorner::BottomRight, 1.85F, 3.0F, 0.95F, false, false, true},
    TouchButton{"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"back", "back", kButtonSelect, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
};

// KEY CONFIG: a code for each button of a player, in the order L2, R2, L1, R1, Triangle, Circle, Cross, Square, among
// the saved options, and the masks PadParse 0x80029DC0 turns the held buttons into for the fighters.
constexpr std::uint32_t kConfigCodes = 0x80097F28u;
constexpr std::uint32_t kLimbMasks = 0x80097EB0u;
constexpr std::uint32_t kPlayers = 2;
// g_Mode, where 8 is Mode8_Fight, and g_GameType, where 5 is practice.
constexpr std::uint32_t kMode = 0x800AE204u;
constexpr std::uint16_t kFightMode = 8u;
constexpr std::uint32_t kGameType = 0x800AFA88u;
constexpr std::uint32_t kPracticeType = 5u;
// The player who paused the fight, or 0, and what PauseMenu shows: 2 the command list, which every button closes.
constexpr std::uint32_t kPausedBy = 0x8009548Cu;
constexpr std::uint32_t kPauseTaken = 0x80098A41u;
constexpr std::uint8_t kCommandList = 2u;
constexpr std::array<std::uint8_t, 8> kRetailCodes{0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x01u, 0x03u, 0x02u, 0x00u};

} // namespace

KeyLayout keyLayout() {
  return kLayout;
}

TouchLayout touchLayout() {
  return {.buttons = kTouch};
}

std::uint32_t touchButtonsShown(Core &core) {
  constexpr std::uint32_t kAll = (1u << kTouch.size()) - 1u;
  constexpr std::uint32_t kBack = 1u << (kTouch.size() - 1u);
  // Select does nothing in a fight, and on a 16:9 screen its button would stand on the second fighter's name.
  const bool fights = core.mem_r16(kMode) == kFightMode && core.mem_r32(kGameType) != kPracticeType;
  return fights ? kAll & ~kBack : kAll;
}

EscapeStep escapeStep(Core &core) {
  if (core.mem_r16(kMode) != kFightMode) {
    return {};
  }
  switch (core.mem_r32(kPausedBy)) {
  case 0u:
    return EscapeStep::pause(kButtonStart);
  case 1u:
    return EscapeStep::back(core.mem_r8(kPauseTaken) == kCommandList ? kButtonStart : kButtonSelect);
  default:
    return {}; // the other player's menu
  }
}

bool skippable(Core &core) {
  return frame::ScreenSkip::vsCardUp(core);
}

void keepRetailLimbs(Core &core) {
  for (std::uint32_t player = 0; player < kPlayers; ++player) {
    const std::uint32_t codes = kConfigCodes + player * static_cast<std::uint32_t>(kRetailCodes.size());
    const std::uint32_t masks = kLimbMasks + player * 0x20u;
    for (std::uint32_t button = 0; button < kRetailCodes.size(); ++button) {
      if (core.mem_r8(codes + button) != kRetailCodes[button]) {
        core.mem_w8(codes + button, kRetailCodes[button]);
      }
      const auto mask = static_cast<std::uint16_t>(1u << button);
      if (core.mem_r16(masks + button * 2u) != mask) {
        core.mem_w16(masks + button * 2u, mask);
      }
    }
  }
}

} // namespace tekken3
