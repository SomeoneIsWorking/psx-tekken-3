#include "ui/game_options.h"

#include "config.h"
#include "config_var.h"
#include "core.h"
#include "guest_call.h"
#include "ui/options_menu.h"

#include <lucent/log.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace tekken3::ui {
namespace {

// Each value is the game's own, and so is each default.
psx::config::Var<long> cvDifficulty("PSXPORT_TEKKEN3_DIFFICULTY", 1, psx::config::kSaved);
psx::config::Var<long> cvFightCount("PSXPORT_TEKKEN3_FIGHT_COUNT", 1, psx::config::kSaved);
psx::config::Var<long> cvRoundTime("PSXPORT_TEKKEN3_ROUND_TIME", 2, psx::config::kSaved);
psx::config::Var<long> cvChangeAtContinue("PSXPORT_TEKKEN3_CHANGE_AT_CONTINUE", 0, psx::config::kSaved);
psx::config::Var<long> cvGuardDamage("PSXPORT_TEKKEN3_GUARD_DAMAGE", 0, psx::config::kSaved);
psx::config::Var<long> cvCursorHold("PSXPORT_TEKKEN3_CURSOR_HOLD", 0, psx::config::kSaved);
psx::config::Var<long> cvQuickSelect("PSXPORT_TEKKEN3_QUICK_SELECT", 0, psx::config::kSaved);
psx::config::Var<long> cvMusic("PSXPORT_TEKKEN3_MUSIC", 0, psx::config::kSaved);
psx::config::Var<long> cvStereo("PSXPORT_TEKKEN3_STEREO", 1, psx::config::kSaved);
psx::config::Var<long> cvKeyboardPlayer("PSXPORT_TEKKEN3_KEYBOARD_PLAYER", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cvDifficulty,
                                              cvFightCount,
                                              cvRoundTime,
                                              cvChangeAtContinue,
                                              cvGuardDamage,
                                              cvCursorHold,
                                              cvQuickSelect,
                                              cvMusic,
                                              cvStereo,
                                              cvKeyboardPlayer};

constexpr std::array<const char *, 3> kDifficulties{"Easy", "Medium", "Hard"};
constexpr std::array<const char *, 5> kFightCounts{"1", "2", "3", "4", "5"};
constexpr std::array<const char *, 6> kRoundTimes{
    "20 seconds", "30 seconds", "40 seconds", "50 seconds", "60 seconds", "No limit"};
constexpr std::array<const char *, 2> kNoYes{"No", "Yes"};
constexpr std::array<const char *, 3> kMusic{"Remixed", "Arcade", "Off in fights"};
constexpr std::array<const char *, 2> kSpeakers{"Mono", "Stereo"};
constexpr std::array<const char *, 2> kKeyboardPlayers{"The first controller", "Nobody"};

constexpr psx::game::TitleIntSetting
choice(const char *id, const char *label, psx::config::Var<long> &var, std::span<const char *const> labels) {
  return {.id = id,
          .label = label,
          .unit = "",
          .var = &var,
          .range = {.min = 0, .max = static_cast<long>(labels.size()) - 1, .step = 1},
          .labels = labels};
}

const std::array<psx::game::TitleIntSetting, 11> kSettings{{
    choice("difficulty", "Difficulty", cvDifficulty, kDifficulties),
    choice("fight_count", "Rounds to win", cvFightCount, kFightCounts),
    choice("round_time", "Round time", cvRoundTime, kRoundTimes),
    choice("change_at_continue", "Change character on continue", cvChangeAtContinue, kNoYes),
    choice("guard_damage", "Damage through guard", cvGuardDamage, kNoYes),
    choice("cursor_hold", "Remember the last character", cvCursorHold, kNoYes),
    choice("quick_select", "Quick select", cvQuickSelect, kNoYes),
    choice("music", "Music", cvMusic, kMusic),
    choice("speakers", "Speakers", cvStereo, kSpeakers),
    recordsRow(),
    choice("keyboard_player", "Keyboard plays with", cvKeyboardPlayer, kKeyboardPlayers),
}};

// Where the game keeps each, in the order above.
constexpr std::size_t kFightOptions = 7;
constexpr std::size_t kMusicOption = 7;
constexpr std::size_t kSpeakersOption = 8;
constexpr std::size_t kOptions = 9;
constexpr std::array<std::uint32_t, kOptions> kAddresses{0x80097F06u,
                                                         0x80097F07u,
                                                         0x80097F08u,
                                                         0x80097F0Au,
                                                         0x80097F09u,
                                                         0x80097F19u,
                                                         0x80097F10u,
                                                         0x80097F05u,
                                                         0x80097F04u};

constexpr std::uint32_t kBootLoadDone = 0x80097F3Du; // mode 2 phase 7 has read the save
constexpr std::uint32_t kMode = 0x800AE204u;
constexpr std::uint16_t kFightMode = 8u;

// (volume): the disc music's volume, mixed for the speakers chosen.
constexpr std::uint32_t kSetMusicVolume = 0x8006B8BCu;
constexpr std::uint32_t kMusicVolume = 0x800A068Cu;

long chosen(std::size_t option) {
  return kSettings.at(option).range.clamp(kSettings.at(option).var->get());
}

// True when the game held something else.
bool give(Core &core, std::size_t option) {
  const auto wanted = static_cast<std::uint8_t>(chosen(option));
  if (core.mem_r8(kAddresses.at(option)) == wanted) {
    return false;
  }
  core.mem_w8(kAddresses.at(option), wanted);
  return true;
}

// A player from before the settings file held these keeps what the save has.
void adoptSave(Core &core) {
  bool adopted = false;
  for (std::size_t option = 0; option < kOptions; ++option) {
    const psx::game::TitleIntSetting &setting = kSettings.at(option);
    const long saved = core.mem_r8(kAddresses.at(option));
    if (setting.var->layer() != psx::config::Layer::Default || saved == setting.var->get() ||
        setting.range.clamp(saved) != saved) {
      continue;
    }
    setting.var->set(saved, psx::config::Layer::Value);
    lucent::info("tekken3-options", "{}: {} taken from the save", setting.label, setting.text());
    adopted = true;
  }
  if (adopted) {
    psx::config::save_settings();
  }
}

} // namespace

std::span<const psx::game::TitleIntSetting> gameOptionSettings() {
  return kSettings;
}

bool keyboardPlaysAlone() {
  return cvKeyboardPlayer.get() != 0;
}

void GameOptions::follow(Core &core) {
  if (core.mem_r8(kBootLoadDone) == 0u) {
    return;
  }
  if (!saveSeen_) {
    saveSeen_ = true;
    adoptSave(core);
  }
  // A fight keeps the rules it began with.
  if (core.mem_r16(kMode) != kFightMode) {
    for (std::size_t option = 0; option < kFightOptions; ++option) {
      give(core, option);
    }
  }
  give(core, kMusicOption);
  if (give(core, kSpeakersOption)) {
    const R3000 resume = core;
    psx::cpu::callGuestNow(core, "tekken3 speakers", kSetMusicVolume, std::uint32_t{core.mem_r16(kMusicVolume)});
    static_cast<R3000 &>(core) = resume;
  }
}

} // namespace tekken3::ui
