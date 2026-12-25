#include "ui/prompt_icons.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "host_input.h"
#include "native_dispatch.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>

namespace tekken3::ui {
namespace {

using psx::present::OutlineFont;
using psx::present::OutlineGlyph;

constexpr std::uint32_t kCommandListText = 0x80077724u; // (text, arguments): draws one text of the command list
constexpr std::uint32_t kPacket = 0x800ADF64u;

// The limbs in the order of a cluster's bits.
constexpr std::array<std::uint16_t, 4> kLimbs{
    psx::input::kButtonSquare, psx::input::kButtonTriangle, psx::input::kButtonCross, psx::input::kButtonCircle};

constexpr OutlineGlyph button(int u, int v, std::uint16_t mask, bool padArt = true) {
  return {.u = static_cast<std::uint16_t>(u),
          .v = static_cast<std::uint16_t>(v),
          .width = 12,
          .height = 20,
          .face = psx::present::OutlineFace::Prompt,
          .button = mask,
          .padArt = padArt};
}

constexpr std::array<OutlineGlyph, 4> kPageGlyphs{
    button(96, 224, kLimbs[0]), button(108, 224, kLimbs[1]), button(120, 224, kLimbs[2]), button(132, 224, kLimbs[3])};
// The command list's own pictures lie on another page, which has none of single buttons: these are four pieces of its
// clusters, never drawn as they are.
constexpr int kPieceV = 230;
constexpr std::array<OutlineGlyph, 4> kListGlyphs{button(0, kPieceV, kLimbs[0], false),
                                                  button(12, kPieceV, kLimbs[1], false),
                                                  button(24, kPieceV, kLimbs[2], false),
                                                  button(36, kPieceV, kLimbs[3], false)};
constexpr int kListWhite = 1; // of the outline CLUT, 0x7FB1
constexpr const char *kFace = "FiraSans-Regular.ttf";
constexpr std::array<OutlineFont, 2> kFonts{
    OutlineFont{.page = {.x = 960, .y = 256, .depth = psx::gpu::TexDepth::Indexed4},
                .glyphs = kPageGlyphs,
                .textFace = kFace,
                .symbolFace = kFace},
    OutlineFont{.page = {.x = 384, .y = 0, .depth = psx::gpu::TexDepth::Indexed4},
                .glyphs = kListGlyphs,
                .textFace = kFace,
                .symbolFace = kFace,
                .buttonInk = kListWhite},
};

// A sprite of the game: its tag, colour, place, first texel with CLUT, and size.
constexpr std::uint32_t kSpriteWords = 4u;
constexpr std::uint32_t kPlace = 8u;
constexpr std::uint32_t kTexel = 12u;
constexpr std::uint32_t kSize = 16u;
constexpr std::uint32_t kSpriteBytes = 20u;
constexpr std::uint32_t kRawSprite = 0x65000000u;
constexpr std::uint32_t kIconSize = 0x0014000Cu;

// A cluster: the discs, whose CLUT holds the limbs to press, and the white outline over them.
constexpr std::uint32_t kClusterSize = 0x00200014u;
constexpr std::uint32_t kDiscs = 0xE000u;
constexpr std::uint32_t kDiscsClut = 0x7F30u; // plus the limbs' lower three bits, plus 40h for the fourth
constexpr std::uint32_t kOutline = 0x7FB1E014u;

constexpr std::uint32_t pieceTexel(std::size_t limb) {
  return (kOutline & 0xFFFF0000u) | static_cast<std::uint32_t>(kPieceV << 8) | static_cast<std::uint32_t>(limb * 12u);
}

// The limbs of the cluster whose two sprites begin at `packet`; none for anything else.
std::uint32_t limbsAt(Core &core, std::uint32_t packet) {
  const std::uint32_t texel = core.mem_r32(packet + kTexel);
  const std::uint32_t clut = (texel >> 16) - kDiscsClut;
  if (core.mem_r32(packet) >> 24 != kSpriteWords || (texel & 0xFFFFu) != kDiscs || (clut & ~0x47u) != 0u ||
      core.mem_r32(packet + kSize) != kClusterSize || core.mem_r32(packet + kSpriteBytes + kTexel) != kOutline) {
    return 0u;
  }
  return (clut & 7u) | (clut & 0x40u) >> 3;
}

// Where picture `index` of `count` stands from the cluster's corner: alone in the middle, two one above the other, so
// that a column is what is pressed together and a row what follows, more in the places the limbs have in a cluster.
constexpr std::array<int, 2> placeOf(std::size_t index, std::size_t count, std::size_t limb) {
  if (count == 1) {
    return {4, 6};
  }
  if (count == 2) {
    return {4, index == 0 ? -2 : 14};
  }
  return {limb % 2 == 0 ? -1 : 9, limb < 2 ? -2 : 14};
}

void drawLimbs(Core &core, std::uint32_t cluster, std::uint32_t limbs) {
  const std::uint32_t corner = core.mem_r32(cluster + kPlace);
  const auto count = static_cast<std::size_t>(std::popcount(limbs));
  std::size_t index = 0;
  std::uint32_t last = cluster;
  for (std::size_t limb = 0; limb < kLimbs.size(); ++limb) {
    if ((limbs >> limb & 1u) == 0u) {
      continue;
    }
    std::uint32_t sprite = cluster + static_cast<std::uint32_t>(index) * kSpriteBytes;
    if (index >= 2) {
      // Linked right behind the last one, so it draws with the same texture page.
      sprite = core.mem_r32(kPacket);
      core.mem_w32(kPacket, sprite + kSpriteBytes);
      core.mem_w32(sprite, kSpriteWords << 24 | (core.mem_r32(last) & 0xFFFFFFu));
      core.mem_w32(last, (core.mem_r32(last) & 0xFF000000u) | (sprite & 0xFFFFFFu));
    }
    const std::array<int, 2> place = placeOf(index, count, limb);
    const auto x = static_cast<std::uint16_t>(static_cast<int>(corner & 0xFFFFu) + place[0]);
    const auto y = static_cast<std::uint16_t>(static_cast<int>(corner >> 16) + place[1]);
    core.mem_w32(sprite + 4u, kRawSprite);
    core.mem_w32(sprite + kPlace, static_cast<std::uint32_t>(y) << 16 | x);
    core.mem_w32(sprite + kTexel, pieceTexel(limb));
    core.mem_w32(sprite + kSize, kIconSize);
    last = sprite;
    ++index;
  }
  if (count == 1) {
    core.mem_w32(cluster + kSpriteBytes + kSize, 0u);
  }
}

// Whether the player's touch buttons show the limbs: both punches have one picture and both kicks another, so the
// game's own pictures stay, whose places in a cluster are the touch buttons'.
bool byTouch(const Core &core) {
  return core.game->hostInput.glyphs().family() == psx::input::PadFamily::Touch;
}

// Whether the prompts show the player's own keys: each limb has one, and the game's own pictures are not already the
// right ones.
bool drawsKeys(Core &core) {
  const psx::input::GlyphSet &glyphs = core.game->hostInput.glyphs();
  return !byTouch(core) && !std::ranges::all_of(kLimbs, [&](std::uint16_t limb) {
    return glyphs.ownPicture(limb);
  }) && std::ranges::all_of(kLimbs, [&](std::uint16_t limb) {
    return glyphs.glyph(limb) != psx::input::kNoGlyph;
  });
}

// In the capitals the game's letters have; empty when the button has no key.
std::string controlName(Core &core, std::uint16_t mask) {
  std::string name;
  for (const char letter : core.game->hostInput.glyphs().controlName(mask)) {
    if (letter == ' ' || std::isalnum(static_cast<unsigned char>(letter)) != 0) {
      name += static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    }
  }
  return name;
}

// Two texts name the first player's START, and the tables that show them hold half their width.
constexpr std::array<std::uint32_t, 2> kStartTexts{0x80022110u, 0x8002215Cu};
constexpr std::array<std::uint32_t, 2> kStartWidths{0x800220C8u, 0x80022140u};
constexpr std::array<std::string_view, 2> kStartRetail{"PUSH P1 START BUTTON", "PUSH P1 START"};
constexpr std::array<std::size_t, 2> kStartRoom{23, 15};
constexpr std::uint32_t kHalfLetters = 9u; // twice a letter's half width

// The way out of the character select, centred on its letters: ten blanks stand before it in the original.
constexpr std::uint32_t kExitText = 0x80022A24u;
constexpr std::size_t kExitRoom = 47;
constexpr std::size_t kExitBlanks = 10;

void writeText(Core &core, std::uint32_t address, std::string_view text) {
  bool same = core.mem_r8(address + static_cast<std::uint32_t>(text.size())) == 0u;
  for (std::size_t i = 0; same && i < text.size(); ++i) {
    same = core.mem_r8(address + static_cast<std::uint32_t>(i)) == static_cast<std::uint8_t>(text[i]);
  }
  if (same) {
    return;
  }
  for (std::size_t i = 0; i <= text.size(); ++i) {
    core.mem_w8(address + static_cast<std::uint32_t>(i),
                i < text.size() ? static_cast<std::uint8_t>(text[i]) : std::uint8_t{0});
  }
}

} // namespace

std::span<const OutlineFont> PromptIcons::fonts() {
  return kFonts;
}

std::optional<std::uint8_t> PromptIcons::glyphFont(std::uint32_t packet) const {
  if (byTouch(core_) || (core_.mem_r32(packet + 4u) & 0xFF000000u) != kRawSprite ||
      core_.mem_r32(packet + kSize) != kIconSize) {
    return std::nullopt;
  }
  const std::uint32_t texel = core_.mem_r32(packet + kTexel);
  for (std::size_t limb = 0; limb < kLimbs.size(); ++limb) {
    const auto step = static_cast<std::uint32_t>(limb);
    if (texel == ((0x7ED4u + step) << 16 | (0xE060u + step * 12u))) {
      return 0;
    }
    if (texel == pieceTexel(limb)) {
      return 1;
    }
  }
  return std::nullopt;
}

void PromptIcons::commandListText(Core *core) {
  const std::uint32_t begin = core->mem_r32(kPacket);
  psx::cpu::callOriginalToReturn(
      *core, kCommandListText, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3 command list text");
  const std::uint32_t end = core->mem_r32(kPacket);
  if (end == begin || !drawsKeys(*core)) {
    return;
  }
  for (std::uint32_t packet = begin; packet < end; packet += (core->mem_r32(packet) >> 24) * 4u + 4u) {
    if (const std::uint32_t limbs = limbsAt(*core, packet); limbs != 0u) {
      drawLimbs(*core, packet, limbs);
    }
  }
}

void PromptIcons::installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kCommandListText, "Tekken3::PromptIcons::commandListText", commandListText);
}

void namePromptWords(Core &core) {
  const std::string start = controlName(core, psx::input::kButtonStart);
  for (std::size_t i = 0; i < kStartTexts.size(); ++i) {
    std::string text = "PUSH " + start;
    if (start.empty() || text.size() > kStartRoom.at(i)) {
      text = kStartRetail.at(i);
    }
    writeText(core, kStartTexts.at(i), text);
    const auto width = static_cast<std::uint32_t>(text.size()) * kHalfLetters / 2u;
    if (core.mem_r32(kStartWidths.at(i)) != width) {
      core.mem_w32(kStartWidths.at(i), width);
    }
  }
  const std::string select = controlName(core, psx::input::kButtonSelect);
  std::string text = "PUSH %c" + start + "%c+%c" + select + " %cTO %cEXIT";
  if (start.empty() || select.empty() || text.size() > kExitRoom) {
    text = "PUSH %cSTART%c+%cSELECT %cTO %cEXIT";
  }
  text.insert(0, std::min(kExitBlanks, kExitRoom - text.size()), ' ');
  writeText(core, kExitText, text);
}

} // namespace tekken3::ui
