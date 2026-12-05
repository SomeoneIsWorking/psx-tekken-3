---
id: 13
title: Shared F1 menu exposes excluded fps60 interpolation to Tekken
status: resolved
symptom: Tekken's F1 overlay presents and accepts a 60fps Interpolation toggle although the title target explicitly excludes fps60 and lerp
tags: rendering,interpolation,configuration,framework,scope
state_items: S005
created: 2026-08-26
updated: 2026-12-05
---

## Resolution (2026-12-05)

Root cause: the shared menu always declared the `fps60` row. Fix (psxport `f6a954d0`, `661866fc`):
`Mods::reload` sets `fps60` only when `GameRuntime::interpolates()` is true and warns that it is refused otherwise,
and `runtime/ui/mod_row_model.cpp` makes the `fps60` row available only when
`temporalInterpolationSupported()`. Tekken's runtime keeps the default `interpolates() == false`; the state table
(S005, S008) records the refusal seen in the running title.

## Root cause

The original shared menu always declared the `fps60` row, bound it to `Mods::fps60`, and accepted
`cv_fps60`; `GameRuntime` had no typed capability declaring that Tekken is a non-temporal title.
Tekken received the neutral current-frame presenter, so the toggle changed no title-owned
interpolation behavior but remained a misleading accepted option.

The proper fix is a shared typed title capability consumed by configuration resolution, Mods, and menu row availability. A Tekken-only environment reset, ignored toggle, or local copy of the shared menu is rejected.

## What was tried / dead ends

Repository audit confirms Tekken owns no fps60 producer, interpolation/lerp, or temporal history. That absence does not remove the shared player-facing toggle.

## Resolution

`tekken3::Runtime::interpolates()` is false (the `GameRuntime` default), and shared configuration and
menu-row owners consult it; `tekken3_platform_bindings_contract` checks it.

The exact Clang build against recorded psxport `99a42aa3` passes CTest 11/11, full `verify`, and the
13/13 capability seam of the time (since replaced by `tekken3_platform_bindings_contract`) and a one-entry
player render-path cycle.

Pending: issue 0012's bounded real-window inspection produced no X11 window or first present before
the product reached its current IRQ/CD-init frontier. Therefore the absence of the 60fps
Interpolation row remains source-contract evidence and is not visually verified in the actual menu. The exact
product PID was terminated and confirmed gone.
