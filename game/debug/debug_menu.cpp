#include "debug/debug_menu.h"

#include "core.h"
#include "frame/fight_warp.h"
#include "frame/frame_driver.h"
#include "game.h"

#include <lucent/log.h>

#include <array>
#include <string>
#include <vector>

namespace tekken3 {

namespace {

// The main menu's name for a game type, from its own entry table.
std::string gameName(Core &core, std::uint32_t game) {
  using frame::FightWarp;
  for (std::uint32_t entry = 0; entry < FightWarp::kMenuEntryCount; ++entry) {
    const std::uint32_t address = FightWarp::kMenuEntries + entry * FightWarp::kMenuEntryStride;
    if (core.mem_r8(address + 4u) == game) {
      std::array<char, 32> name{};
      core.readCString(core.mem_r32(address), name.data(), name.size());
      return name.data();
    }
  }
  return lucent::format("game type {}", game);
}

} // namespace

DebugMenu::DebugMenu() {
  using frame::FightWarp;
  warp({
      .levels = {"game", "p1", "p2"},
      .places =
          [](Core &core) {
            std::vector<psx::game::WarpPlace> games;
            for (const std::uint32_t game : FightWarp::kGameTypes) {
              psx::game::WarpPlace gamePlace{.name = gameName(core, game)};
              for (std::uint32_t p1 = 0; p1 < FightWarp::kCharacterCount; ++p1) {
                psx::game::WarpPlace place{.name = lucent::format("character {}", p1)};
                for (std::uint32_t p2 = 0; p2 < FightWarp::kCharacterCount; ++p2) {
                  place.places.push_back({
                      .name = lucent::format("vs character {}", p2),
                      .arrive =
                          [game, p1, p2](Core &core) {
                            return core.game->frameDriverAs<frame::FrameDriver>().armWarp(game, p1, p2);
                          },
                  });
                }
                gamePlace.places.push_back(std::move(place));
              }
              games.push_back(std::move(gamePlace));
            }
            return games;
          },
      .refusal =
          [](Core &core) {
            return core.game->frameDriverIf<frame::FrameDriver>() != nullptr ? std::string()
                                                                             : "the game loop is not running";
          },
  });
}

} // namespace tekken3
