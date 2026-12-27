#include "ui/pause_menu.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"

#include <lucent/log.h>

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

namespace tekken3::ui {
namespace {

constexpr std::string_view kOwner = "tekken3 pause menu";

constexpr std::uint32_t kPauseMenu = 0x800780BCu;    // (player)
constexpr std::uint32_t kPlaySound = 0x800753BCu;    // (0, sound, 0)
constexpr std::uint32_t kAddDrawArea = 0x8004DB28u;  // (OT entry, packet, rect) -> next packet
constexpr std::uint32_t kAddTile = 0x8004DA10u;      // (OT entry, packet, code and colour, xy, wh) -> next packet
constexpr std::uint32_t kAppendText = 0x8004CC08u;   // (end, text) -> new end
constexpr std::uint32_t kDrawText = 0x8004CE74u;     // (format, colour, 0, x, y, argument)
constexpr std::uint32_t kCountLetters = 0x8007A418u; // (text)
constexpr std::uint32_t kPlaceFormat = 0x80097D08u;  // "%c%f%H%V"
constexpr std::uint32_t kEndFormat = 0x80027BECu;    // "%p"
constexpr std::uint32_t kPausedFormat = 0x80027BF0u; // "%p%c%f%H%V%dP PAUSE"
constexpr std::uint32_t kGuestLabels = 0x80098A44u;  // CANCEL, COMMAND, RESET, RULES
constexpr std::uint32_t kOptionsLetters = 7u;

constexpr std::uint32_t kRenderGuard = 0x800ADCA4u;
constexpr std::uint32_t kInputDelay = 0x800A8672u;
constexpr std::uint32_t kCursor = 0x80098A40u;
constexpr std::uint32_t kTaken = 0x80098A41u; // the label taken, plus one
constexpr std::uint32_t kPadEdges = 0x800ADF08u;
constexpr std::uint32_t kGameType = 0x800AFA88u;
constexpr std::uint32_t kBallGameType = 7u;
constexpr std::uint32_t kModeField = 0x800AE218u;
constexpr std::uint32_t kBlink = 0x20u;

constexpr std::uint32_t kOverlayOt = 0x800A9218u;
constexpr std::uint32_t kPacket = 0x800ADF64u;
constexpr std::uint32_t kScreen = 0x800AE230u; // x, y, w, h
constexpr std::uint32_t kCurrentBuffer = 0x800A8C54u;

constexpr std::uint32_t kUp = 0x1000u;
constexpr std::uint32_t kDown = 0x4000u;
constexpr std::uint32_t kChoose = 0x8F0u;
constexpr std::uint32_t kLeave = 0x100u; // Select, which retail leaves unread: CANCEL from every row
constexpr std::uint32_t kMoveSound = 0x546Cu;
constexpr std::uint32_t kChooseSound = 0x50F4u;

constexpr std::uint32_t kRowHeight = 20u;
constexpr std::uint32_t kFirstRowY = 0x68u;
constexpr std::uint32_t kCentreX = 184u;
constexpr std::uint32_t kChosenColour = 2u;
constexpr std::uint32_t kRowColour = 6u;

// A row holds the guest's label, or kOptions.
constexpr std::uint32_t kOptions = 4u;
constexpr std::array<std::uint32_t, 4> kFightRows{0u, 1u, kOptions, 2u};
constexpr std::array<std::uint32_t, 5> kBallRows{0u, 1u, 3u, kOptions, 2u};

// The frame of the guest function: outgoing arguments, a rectangle, the row's text and the port's own label.
constexpr std::uint32_t kFrameBytes = 0x70u;
constexpr std::uint32_t kFifthArgument = 0x10u;
constexpr std::uint32_t kSixthArgument = 0x14u;
constexpr std::uint32_t kSeventhArgument = 0x18u;
constexpr std::uint32_t kRect = 0x20u;
constexpr std::uint32_t kText = 0x28u;
constexpr std::uint32_t kOptionsLabel = 0x60u;

class Drawing {
public:
  explicit Drawing(Core &core) : core_(core), resume_(core), frame_(core.r[psx::cpu::kSp] - kFrameBytes) {
    core.r[psx::cpu::kSp] = frame_;
    std::uint32_t at = frame_ + kOptionsLabel;
    for (const char letter : std::string_view("OPTIONS")) {
      core.mem_w8(at++, static_cast<std::uint8_t>(letter));
    }
    core.mem_w8(at, 0u);
  }
  ~Drawing() {
    static_cast<R3000 &>(core_) = resume_;
  }
  Drawing(const Drawing &) = delete;
  Drawing &operator=(const Drawing &) = delete;

  void drawArea(std::uint32_t entry, std::uint16_t x, std::uint16_t y, std::uint16_t w, std::uint16_t h) {
    const std::uint32_t rect = frame_ + kRect;
    core_.mem_w16(rect, x);
    core_.mem_w16(rect + 2u, y);
    core_.mem_w16(rect + 4u, w);
    core_.mem_w16(rect + 6u, h);
    core_.mem_w32(kPacket,
                  psx::cpu::callGuestNowResult(core_, kOwner, kAddDrawArea, entry, core_.mem_r32(kPacket), rect));
  }

  void tile(std::uint32_t colour, std::uint32_t xy, std::uint32_t wh) {
    core_.mem_w32(frame_ + kFifthArgument, wh);
    core_.mem_w32(kPacket,
                  psx::cpu::callGuestNowResult(
                      core_, kOwner, kAddTile, core_.mem_r32(kOverlayOt), core_.mem_r32(kPacket), colour, xy));
  }

  void row(std::uint32_t label, bool chosen, std::uint32_t y) {
    const std::uint32_t text = label == kOptions ? frame_ + kOptionsLabel : core_.mem_r32(kGuestLabels + label * 4u);
    const std::uint32_t letters =
        label == kOptions ? kOptionsLetters : psx::cpu::callGuestNowResult(core_, kOwner, kCountLetters, text);
    std::uint32_t end = psx::cpu::callGuestNowResult(core_, kOwner, kAppendText, frame_ + kText, kPlaceFormat);
    end = psx::cpu::callGuestNowResult(core_, kOwner, kAppendText, end, kEndFormat);
    (void)psx::cpu::callGuestNowResult(core_, kOwner, kAppendText, end, text);
    core_.mem_w32(frame_ + kFifthArgument, y);
    core_.mem_w32(frame_ + kSixthArgument, 0u);
    psx::cpu::callGuestNow(core_,
                           kOwner,
                           kDrawText,
                           frame_ + kText,
                           chosen ? kChosenColour : kRowColour,
                           0u,
                           kCentreX - letters * 9u / 2u);
  }

  void paused(std::uint32_t player, std::uint32_t x) {
    core_.mem_w32(frame_ + kFifthArgument, x);
    core_.mem_w32(frame_ + kSixthArgument, 0x78u);
    core_.mem_w32(frame_ + kSeventhArgument, player);
    psx::cpu::callGuestNow(core_, kOwner, kDrawText, kPausedFormat, 7u, 5u, 1u);
  }

  void sound(std::uint32_t id) {
    psx::cpu::callGuestNow(core_, kOwner, kPlaySound, 0u, id, 0u);
  }

private:
  Core &core_;
  R3000 resume_;
  std::uint32_t frame_;
};

void step(Core &core, Drawing &drawing, std::uint32_t player, std::span<const std::uint32_t> rows) {
  const std::uint32_t edges = core.mem_r16(kPadEdges + (player == 1u ? 0u : 2u));
  std::size_t cursor = core.mem_r8(kCursor) % rows.size();
  if ((edges & kUp) != 0u) {
    cursor = (cursor + rows.size() - 1u) % rows.size();
    drawing.sound(kMoveSound);
  }
  if ((edges & kDown) != 0u) {
    cursor = (cursor + 1u) % rows.size();
    drawing.sound(kMoveSound);
  }
  if ((edges & kLeave) != 0u) {
    cursor = 0u;
  }
  core.mem_w8(kCursor, static_cast<std::uint8_t>(cursor));
  if ((edges & (kChoose | kLeave)) == 0u) {
    return;
  }
  drawing.sound(kChooseSound);
  if (rows[cursor] == kOptions) {
    core.game->rml_overlay.setVisible(true);
    lucent::info("tekken3-options", "OPTIONS in the pause menu opens the port's menu");
    return;
  }
  core.mem_w8(kInputDelay, 2u);
  core.mem_w8(kTaken, static_cast<std::uint8_t>(rows[cursor] + 1u));
}

void draw(Core &core, Drawing &drawing, std::uint32_t player, std::span<const std::uint32_t> rows) {
  const std::size_t cursor = core.mem_r8(kCursor);
  std::uint32_t y = kFirstRowY;
  for (std::size_t i = 0; i < rows.size(); ++i, y += kRowHeight) {
    drawing.row(rows[i], i == cursor, y);
  }
  const auto height = static_cast<std::uint32_t>(rows.size()) * kRowHeight + 5u;
  drawing.tile(0x60301000u, 0x00640094u, height << 16u | 0x48u);
  drawing.tile(0x60E0E0E0u, 0x00620093u, (height + 4u) << 16u | 0x4Au);

  const std::uint16_t x = core.mem_r16(kScreen);
  const std::uint16_t top = core.mem_r16(kScreen + 2u);
  const std::uint16_t width = core.mem_r16(kScreen + 4u);
  if ((core.mem_r32(kModeField) & kBlink) != 0u) {
    drawing.paused(player, player == 1u ? 0x20u : static_cast<std::uint32_t>(x) + width - 0x88u);
  }
  drawing.drawArea(core.mem_r32(kOverlayOt), x, 0x62u, width, static_cast<std::uint16_t>(height + 4u));
  const std::uint32_t buffer = core.mem_r32(kCurrentBuffer);
  drawing.drawArea(core.mem_r32(buffer + 4u) + 8u, x, top, 0u, 0u);
  drawing.drawArea(core.mem_r32(buffer + 0x10u), x, top, width, 0xA2u);
}

} // namespace

void PauseMenu::drawOverride(Core *core) {
  if (core->mem_r32(kRenderGuard) != 0u) {
    return;
  }
  if (const std::uint8_t delay = core->mem_r8(kInputDelay); delay != 0u) {
    core->mem_w8(kInputDelay, static_cast<std::uint8_t>(delay - 1u));
    return;
  }
  const std::uint32_t player = core->r[psx::cpu::kA0];
  const std::span<const std::uint32_t> rows = core->mem_r32(kGameType) == kBallGameType
                                                  ? std::span<const std::uint32_t>(kBallRows)
                                                  : std::span<const std::uint32_t>(kFightRows);
  Drawing drawing(*core);
  drawing.drawArea(core->mem_r32(kOverlayOt),
                   core->mem_r16(kScreen),
                   core->mem_r16(kScreen + 2u),
                   core->mem_r16(kScreen + 4u),
                   static_cast<std::uint16_t>(core->mem_r16(kScreen + 6u) - 0x20u));
  step(*core, drawing, player, rows);
  draw(*core, drawing, player, rows);
}

void PauseMenu::installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kPauseMenu, "Tekken3::PauseMenu", drawOverride);
}

} // namespace tekken3::ui
