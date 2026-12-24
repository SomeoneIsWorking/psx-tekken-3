#include "runtime/controls.h"

#include "core.h"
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
constexpr std::array kTouch{
    TouchButton{"left_punch", "attack", kLeftPunch, TouchCorner::BottomRight, 2.55F, 2.45F, 1.35F},
    TouchButton{"right_punch", "attack", kRightPunch, TouchCorner::BottomRight, 0.95F, 2.45F, 1.35F},
    TouchButton{"left_kick", "crouch", kLeftKick, TouchCorner::BottomRight, 2.55F, 0.9F, 1.35F},
    TouchButton{"right_kick", "crouch", kRightKick, TouchCorner::BottomRight, 0.95F, 0.9F, 1.35F},
    TouchButton{"left_throw", "use", kLeftPunch | kLeftKick, TouchCorner::BottomRight, 4.0F, 1.7F, 1.0F},
    TouchButton{"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"back", "back", kButtonSelect, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
};

// KEY CONFIG: a code for each button of a player, in the order L2, R2, L1, R1, Triangle, Circle, Cross, Square, among
// the saved options, and the masks PadParse 0x80029DC0 turns the held buttons into for the fighters.
constexpr std::uint32_t kConfigCodes = 0x80097F28u;
constexpr std::uint32_t kLimbMasks = 0x80097EB0u;
constexpr std::uint32_t kPlayers = 2;
constexpr std::array<std::uint8_t, 8> kRetailCodes{0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x01u, 0x03u, 0x02u, 0x00u};

} // namespace

KeyLayout keyLayout() {
  return kLayout;
}

TouchLayout touchLayout() {
  return {.buttons = kTouch};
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
