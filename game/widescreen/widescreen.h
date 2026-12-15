// Widescreen projection policy: the plan latched at the view publication, the canvas-wide clippers and the ground grid.
#pragma once

#include "guest_widescreen_projection.h"
#include "widescreen/ground_grid.h"
#include "widescreen/scroll_backdrop.h"
#include "widescreen/stage_tile_wedge.h"

#include <cstdint>

class Core;

namespace tekken3::widescreen {

// The guest columns the presented canvas shows; on Record the canvas adds margins beside the retail draw width.
struct CanvasColumns {
  int left = 0;
  int right = 0;
};

CanvasColumns canvasColumns(const psx::present::GuestProjectionPlan &plan);

// Copies a projected vertex word with the unrounded place the GTE gave it, which a plain store would end.
void copyProjectedVertex(Core &core, std::uint32_t source, std::uint32_t destination);

// The runtime's projection policy; aborts if Core's runtime has none.
const WidescreenProjection &policyFrom(Core *core, const char *owner);

// The policy is immutable; the plan each call latches is the caller's (the Core's session).
class WidescreenProjection final : public psx::present::GuestWidescreenProjection {
public:
  using GuestBody = void (*)(Core *);
  using ProjectionLatch = psx::present::GuestProjectionPlan (*)(Core &, psx::present::GuestProjectionGeometry);

  WidescreenProjection();
  WidescreenProjection(ProjectionLatch latch, GuestBody retailDimensions);

  void install(Core &core) const;
  void publishDimensions(Core &core, psx::present::GuestProjectionPlan &plan) const;
  void clipStagePrimitives(Core &core, const psx::present::GuestProjectionPlan &plan) const;
  void clipEffectPrimitive(Core &core, const psx::present::GuestProjectionPlan &plan) const;

  [[nodiscard]] const StageTileWedge &stageWedge() const;
  psx::present::PictureBeyondBuffer pictureBeyondBuffer(Core &core) const override;

  static psx::present::GuestProjectionGeometry measuredGeometry(std::uint32_t viewWidth, std::uint32_t viewHeight);

private:
  static void publishDimensionsOverride(Core *core);
  static void stageClipOverride(Core *core);
  static void effectClipOverride(Core *core);

  ProjectionLatch latch_;
  GuestBody retailDimensions_;
  GuestBody retailStageClip_;
  GuestBody retailEffectClip_;
  StageTileWedge stageWedge_;
  GroundGrid groundGrid_;
  ScrollBackdrop scrollBackdrop_;
};

} // namespace tekken3::widescreen
