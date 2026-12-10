#include "frame/finite_frame.h"

#include <array>
#include <cstddef>

namespace tekken3::frame {
namespace {

constexpr std::uint32_t kFirstInitializer = 0x80079D10u;
constexpr std::uint32_t kSecondInitializer = 0x800B0548u;
constexpr std::uint32_t kFrameTimerSnapshot = 0x80029924u;
constexpr std::uint32_t kCompactOrderingTables = 0x80029A28u;
constexpr std::uint32_t kAdvanceWaitPrng = 0x8004CE54u;
constexpr std::uint32_t kCdXaState = 0x8006B6FCu;
constexpr std::uint32_t kRenderModeQuery = 0x80029628u;
constexpr std::uint32_t kSelectBuffer = 0x80080D98u;
constexpr std::uint32_t kSelectGeometry = 0x80081C38u;
constexpr std::uint32_t kClearMainOt = 0x800817F8u;
constexpr std::uint32_t kSelectOtRoots = 0x8004C684u;
constexpr std::uint32_t kSpliceOt = 0x8007BAB0u;

constexpr std::uint32_t kDisplayReset = 0x8007AED8u;
constexpr std::uint32_t kDisplayResetTail = 0x8007AF44u;
constexpr std::uint32_t kEventReset = 0x80079E08u;
constexpr std::uint32_t kDisplayEventInit = 0x800B09A0u;

constexpr std::uint32_t kFrameTimerEnabled = 0x8009542Cu;
constexpr std::uint32_t kFrameWaitDepth = 0x80095428u;
constexpr std::uint32_t kFrameEventCount = 0x8009BC5Cu;
constexpr std::uint32_t kWaitPrng = 0x800A912Cu;
constexpr std::uint32_t kFrameCounter = 0x800AFA4Cu;
constexpr std::uint32_t kActiveBufferIndex = 0x800ADEFCu;
constexpr std::uint32_t kRenderMode = 0x800AE204u;
constexpr std::uint32_t kCallbackRenderGuard = 0x800ADCA4u;
constexpr std::uint32_t kDisplayEventBase = 0x800ADF40u;
constexpr std::uint32_t kGeometryStates = 0x800AE040u;
constexpr std::uint32_t kMainOtRoot = 0x800A9218u;
constexpr std::uint32_t kSecondaryOtRoot = 0x800ADD54u;

constexpr std::uint32_t kWaitPrngMultiplier = 0x00010DCDu;

constexpr std::uint32_t kV0 = 2;
constexpr std::uint32_t kS0 = 16;
constexpr std::uint32_t kS1 = 17;
constexpr std::uint32_t kS2 = 18;
constexpr std::uint32_t kSp = 29;
constexpr std::uint32_t kRa = 31;

constexpr std::array<std::uint32_t, 20> kModeFunctions{
    0x800B0708u, 0x80052CC4u, 0x8004FA60u, 0x800DB1B8u, 0x800DB5B4u, 0x800DDE64u, 0x800D3228u,
    0x80050318u, 0x80050428u, 0x8010FF4Cu, 0x80055590u, 0x80052520u, 0x800EEE8Cu, 0x800EF92Cu,
    0x800F0458u, 0x800F18E8u, 0x800501C0u, 0x800C2434u, 0x8004FF74u, 0x800FF0C4u,
};

void finishFrame(Machine &machine, std::uint32_t buffer) {
  machine.writeRegister(kV0, 0x800B0000u);
  const std::uint32_t bufferPacketBase = machine.read32(buffer + 4u);
  const std::uint32_t mainOtRoot = machine.read32(kMainOtRoot);
  machine.tick(7);
  machine.call3({kSpliceOt, 0x80028DECu}, {bufferPacketBase + 0x20u, mainOtRoot, mainOtRoot + 0x20u});
  const std::uint32_t secondaryOtRoot = machine.read32(kSecondaryOtRoot);
  machine.tick(8);
  machine.call3({kSpliceOt, 0x80028E0Cu}, {bufferPacketBase + 0xFB8u, secondaryOtRoot, secondaryOtRoot + 0x20u});
  machine.tick(2);
}

} // namespace

std::optional<std::uint32_t> FiniteFrame::bufferIndex(std::uint32_t descriptor) {
  for (std::uint32_t index = 0; index < kBufferCount; ++index) {
    if (descriptor == kBufferDescriptors + index * kBufferDescriptorSize) {
      return index;
    }
  }
  return std::nullopt;
}

void FiniteFrame::runBootPrefix(Machine &machine) {
  // The non-returning 0x80028BA0 prologue; the frame stays resident across host-driven fields.
  const std::uint32_t stack = machine.readRegister(kSp) - 32u;
  machine.writeRegister(kSp, stack);
  machine.write32(stack + 28u, machine.readRegister(kRa));
  machine.write32(stack + 24u, machine.readRegister(kS2));
  machine.write32(stack + 20u, machine.readRegister(kS1));
  machine.write32(stack + 16u, machine.readRegister(kS0));
  machine.tick(6);
}

void FiniteFrame::stepBoot(Machine &machine, StepState &state) {
  machine.commitPresentation();
  machine.serviceAudioSink();
  for (;;) {
    bool returned = false;
    if (state.callPending) {
      returned = machine.resumeSpanningCall();
    } else if (state.stage == Stage::FirstInitializer) {
      returned = machine.beginSpanningCall({kFirstInitializer, 0x80028BB8u});
    } else {
      returned = machine.beginSpanningCall({kSecondInitializer, 0x80028BC0u});
    }
    state.callPending = !returned;
    if (!returned) {
      return;
    }
    if (state.stage == Stage::FirstInitializer) {
      machine.writeRegister(kS1, 0x800B0000u);
      machine.tick(2);
      state.stage = Stage::SecondInitializer;
      continue;
    }
    machine.writeRegister(kS0, 0x800B0000u);
    machine.writeRegister(kV0, 0x800B0000u);
    machine.writeRegister(kS2, 0x800AE040u);
    machine.tick(3);
    state.stage = Stage::Running;
    return;
  }
}

bool FiniteFrame::runBarrier(Machine &machine) {
  const std::uint32_t stack = machine.readRegister(kSp) - 32u;
  machine.writeRegister(kSp, stack);
  machine.write32(stack + 24u, machine.readRegister(kRa));
  machine.write32(stack + 20u, machine.readRegister(kS1));
  machine.write32(stack + 16u, machine.readRegister(kS0));

  machine.write32(kFrameWaitDepth, 0);
  machine.tick(8);
  machine.call1({kFrameTimerSnapshot, 0x800296E4u}, 1);
  machine.tick(5);
  if (machine.read32(kFrameTimerEnabled) != 0) {
    machine.tick(2);
    machine.call({kCompactOrderingTables, 0x80029700u});
    machine.write32(kPriorBuffer, machine.read32(kCurrentBuffer));
    machine.tick(5);
  }

  machine.write32(kFrameEventCount, 0);
  machine.writeRegister(kS0, 0x800B0000u);
  machine.writeRegister(kS1, 0x800A0000u);
  machine.tick(3);
  // One RCntCNT2 delivery per turn replaces the hardware wait; the wait body's PRNG iteration and
  // accumulator update still run once before the callback releases the barrier.
  machine.tick(2);
  machine.call({kAdvanceWaitPrng, 0x80029728u});
  machine.write32(kWaitPrng, (machine.read32(kWaitPrng) + 1u) * kWaitPrngMultiplier);
  machine.tick(15);
  // Libpad fills these buffers before the CNT2 callback parses them; publish this frame's packet.
  machine.servicePad();
  // 0x80029894 registers the RCntCNT2 event as EvMdINTR; deliver through the BIOS event owner.
  machine.deliverEvent(FiniteFrame::kFrameTimerEventClass, FiniteFrame::kFrameTimerEventSpec);
  const bool released = machine.read32(kFrameEventCount) != 0;
  machine.write32(kCallbackRenderGuard, 0);

  machine.writeRegister(kV0, 0x800B0000u);
  machine.writeRegister(kRa, machine.read32(stack + 24u));
  machine.writeRegister(kS1, machine.read32(stack + 20u));
  machine.writeRegister(kS0, machine.read32(stack + 16u));
  machine.writeRegister(kSp, stack + 32u);
  machine.tick(8);
  return released;
}

void FiniteFrame::runDisplayInit(Machine &machine) {
  const std::uint32_t stack = machine.readRegister(kSp) - 24u;
  machine.writeRegister(kSp, stack);
  machine.write32(stack + 16u, machine.readRegister(kRa));

  // The 0x800B0954 body minus its leading VSync(0), which would be a second cadence owner.
  machine.tick(4);
  machine.tick(2);
  machine.call1({kDisplayReset, 0x800B096Cu}, 0);
  machine.tick(2);
  machine.call({kDisplayResetTail, 0x800B0974u});
  machine.tick(2);
  machine.call({kEventReset, 0x800B097Cu});
  machine.tick(2);
  machine.call({kDisplayEventInit, 0x800B0984u});
  machine.write8(kDisplayEventBase + 0x20u, 0);
  machine.write8(kDisplayEventBase + 0x21u, 0);

  machine.writeRegister(kV0, kDisplayEventBase);
  machine.writeRegister(kRa, machine.read32(stack + 16u));
  machine.writeRegister(kSp, stack + 24u);
  machine.tick(7);
}

void FiniteFrame::step(Machine &machine, StepState &state) {
  if (state.stage != Stage::Running) {
    stepBoot(machine, state);
    return;
  }
  if (state.callPending) {
    machine.servicePad();
    if (machine.moviePresenting()) {
      // A movie frame per step: the fields it was held for elapse after it.
      const bool returned = machine.resumeSpanningCall();
      machine.commitMovieFields();
      if (!returned) {
        return;
      }
    } else {
      // Barrier not reached: repeat the held image, advance audio, resume the same call next field.
      machine.commitPresentation();
      machine.serviceAudioSink();
      if (!machine.resumeSpanningCall()) {
        return;
      }
    }
    state.callPending = false;
    machine.tick(2);
    finishFrame(machine, state.buffer);
    return;
  }
  // The barrier callback submits the prior buffer and advances sound; commit those in that order.
  machine.tick(2);
  machine.call({kFrameBarrier, 0x80028BD4u});
  machine.commitPresentation();
  machine.serviceAudioSink();

  machine.tick(2);
  machine.call({kCdXaState, 0x80028BDCu});
  machine.write32(kFrameCounter, machine.read32(kFrameCounter) + 1u);
  machine.tick(6);
  machine.call({kRenderModeQuery, 0x80028BF4u});
  machine.tick(2);
  if (machine.returnValue() == 0) {
    machine.tick(2);
    machine.call({kSelectBuffer, 0x80028C04u});
    machine.write32(kActiveBufferIndex, machine.returnValue());
    machine.tick(1);
  }

  const std::uint32_t active = machine.read32(kActiveBufferIndex);
  const std::uint32_t buffer = kBufferDescriptors + active * kBufferDescriptorSize;
  machine.write32(kCurrentBuffer, buffer);
  machine.tick(15);
  machine.call1({kSelectGeometry, 0x80028C44u}, machine.read32(kGeometryStates + active * 28u));
  machine.tick(4);
  machine.call3({kClearMainOt, 0x80028C54u}, {0, 0, buffer});
  machine.tick(3);
  machine.call1({kSelectOtRoots, 0x80028C60u}, active);

  const std::int16_t mode = static_cast<std::int16_t>(machine.read16(kRenderMode));
  machine.tick(6);
  if (mode >= 0 && static_cast<std::size_t>(mode) < kModeFunctions.size()) {
    machine.tick(7);
    machine.tick(2);
    const auto address = kModeFunctions[static_cast<std::size_t>(mode)];
    const auto returnPc = 0x80028C9Cu + static_cast<std::uint32_t>(mode) * 0x10u;
    // Every mode body may outlive a field (mode 2, 0x8004FA60, spins in FUN_8006BEA8 on 0x800A069E
    // until a later sector completion), so it enters through the spanning call.
    state.buffer = buffer;
    if (!machine.beginSpanningCall({address, returnPc})) {
      state.callPending = true;
      return;
    }
    machine.tick(mode == 19 ? 1u : 2u);
  } else {
    machine.tick(1);
  }

  finishFrame(machine, buffer);
}

} // namespace tekken3::frame
