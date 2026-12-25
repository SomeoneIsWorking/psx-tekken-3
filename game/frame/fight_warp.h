#pragma once

#include "frame/finite_frame.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace tekken3::frame {

// The warp catalogue's game/P1/P2 arrival: the chosen game type's first fight between two chosen characters.
// From the main menu the warp makes the menu's own game-start call (title overlay 0x800DA910 with the game type,
// which enters mode 7), and when a character select waits for its players it writes the choices and takes the
// select's own exit: VS's mode 10 (phase 3, FUN_80053FAC) or the one-player select of arcade and Tekken Force (mode 9,
// phase 2, FUN_8010E328), so mode 8 builds the fight from them.
class FightWarp {
public:
  // Frame mode word and its phase (FUN_8004F8F8, FUN_80052C30).
  static constexpr std::uint32_t kMode = 0x800AE204u;
  static constexpr std::uint32_t kPhase = 0x800AE224u;
  // Title overlay main menu (0x800DB5B4); phase 1 takes the player's choice, phase 2 starts the chosen game.
  static constexpr std::uint16_t kMenuMode = 4u;
  static constexpr std::uint16_t kMenuChoosing = 1u;
  // Mode 10 (0x80055590): phase 2 waits on both players' FUN_80053000, phase 3 copies the choices.
  static constexpr std::uint16_t kSelectMode = 10u;
  static constexpr std::uint16_t kSelectWaiting = 2u;
  static constexpr std::uint16_t kSelectExit = 3u;
  // Menu phase 2: title overlay game start (a0 game type, a1 the pads that chose it) at 0x800DBA88, then
  // 0x8007C30C(1).
  static constexpr std::uint32_t kGameStart = 0x800DA910u;
  static constexpr std::uint32_t kGameStartReturn = 0x800DBA90u;
  static constexpr std::uint32_t kMenuLeave = 0x8007C30Cu;
  static constexpr std::uint32_t kMenuLeaveReturn = 0x800DBA98u;
  // The choosing-pad bits phase 1 stores at 0x800EBFAC: bit 0 for pad 1, whose side the game start makes human.
  static constexpr std::uint32_t kPadOne = 1u;
  // The main menu's entries (0x800B8E44): ten {name, game type byte} pairs; phase 2 hands the type to kGameStart.
  static constexpr std::uint32_t kMenuEntries = 0x800B8E44u;
  static constexpr std::uint32_t kMenuEntryCount = 10u;
  static constexpr std::uint32_t kMenuEntryStride = 8u;
  // Game types (g_GameType 0x800AFA88) whose first fight follows character select: arcade, VS (both human), team
  // battle, time attack, survival, practice, Tekken Ball (menu-hidden until 0x80097F26 is set) and Tekken Force. The
  // type left out is the theater.
  static constexpr std::array<std::uint32_t, 8> kGameTypes = {0u, 1u, 2u, 3u, 4u, 5u, 7u, 8u};
  // Overlay mode 9 (0x8010FF4C): phase 1 waits on both players' FUN_8010DC30, phase 2 copies each human's choice.
  static constexpr std::uint16_t kOnePlayerSelectMode = 9u;
  static constexpr std::uint16_t kOnePlayerSelectWaiting = 1u;
  static constexpr std::uint16_t kOnePlayerSelectExit = 2u;
  // Mode 9's state block 0x80118628: per player, 0x7C bytes apart, the character at +0x60 and the costume at +0x64.
  static constexpr std::uint32_t kOnePlayerSelection = 0x80118688u;
  static constexpr std::uint32_t kOnePlayerSelectionStride = 0x7Cu;
  // Mode 10's selection block 0x800B8D58: per player, 0xAC bytes apart, character << 2 | costume at +0x50.
  static constexpr std::uint32_t kSelection = 0x800B8D58u;
  static constexpr std::uint32_t kSelectionStride = 0xACu;
  static constexpr std::uint32_t kSelectionChoice = 0x50u;
  // Characters 0..20 are fighters. 21 is the Tekken Force enemies (Crow, Falcon, Hawk), drawn by that mode alone.
  static constexpr std::uint32_t kCharacterCount = 21u;

  struct Request {
    std::uint32_t game = 0;
    std::uint32_t first = 0;
    std::uint32_t second = 0;
  };

  // Arms a game type from kGameTypes and characters below kCharacterCount; the returned text answers the client.
  std::string arm(std::uint32_t game, std::uint32_t first, std::uint32_t second);
  [[nodiscard]] bool armed() const {
    return request_.has_value();
  }
  // At a field boundary with no guest call in flight: starts VS from the menu, or completes character select.
  void apply(Machine &machine);

private:
  std::optional<Request> request_;
  bool started_ = false;
};

} // namespace tekken3::frame
