<!-- SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception -->

# Renderer and VR roadmap

`.#ef2000-modern` now draws with OpenGL, in stereo and in OpenXR headsets; see
[OpenGL renderer and VR](modern-renderer.md) for how it works and what is
missing. It captures the game's own render pass, so of the milestones below,
2 to 4 are done except for a check in a real headset. Milestone 1, a game loop
that separates simulation from drawing, is open: the world still moves at the
game's own frame rate.

The rest of this page is the plan from before that work.

First resolve the reported crashes and rendering discrepancies in the
standalone decompilation. The [current work order](decompilation-plan-rev5.md)
defines how to reproduce and verify them. A reliable original-resolution
frame gives us a reference when a new projection or renderer changes the
picture.

## Keep the faithful build independent

| Nix target | Role |
| --- | --- |
| `.#ef2000-native` | Run the original executable for comparison. |
| `.#ef2000-decomp` | Reproduce the original game in C, including its software renderer, timing and quirks. |
| `.#ef2000-modern` | The recovered game with OpenGL and VR. |

The faithful build must still build and pass its tests with the enhancement
sources and dependencies removed. Keep feature switches, extra state and
graphics or headset APIs out of `decomp/src/`. Preserve original structure
layouts and guest memory. Keep behavior-preserving refactors and corrections
in separate commits from enhancements.

Prefer selecting whole implementations at link time. The [standalone module
list](../runtime/decomp_host_sources.txt) is a starting point. Check both
direct calls and the [generated callback table](../tools/gen_native_callbacks.py)
when replacing a module. Keep shared host services in `runtime/`. Put new
independent port code in a proposed `modern/` tree and any enhanced code
derived from the game in a separate `decomp/modern/` tree under the
[derived-source notice](../decomp/LICENSE-NOTE.md).

## Milestones after stabilization

1. **Render one simulation state twice.** The recovered
   [mission loop](../decomp/src/mission_loop.c) interleaves drawing with
   camera updates, effect aging, sounds and timers. In the enhanced loop,
   advance these once and capture scene data before view-dependent culling
   and projection. Drawing the same view twice should produce identical
   frames and leave simulation state unchanged.
2. **Make projection independent of the display.** Give each view a pose,
   target dimensions and separate left, right, up and down angles. Check
   the original pixel aspect and framing first, then widen the horizontal
   field of view while holding the vertical field of view fixed. Check
   clipping, terrain and objects at the new edges. Keep menus, cockpit art,
   instruments and HUD separate from the world projection.
3. **Prove stereo on a monitor.** Add continuous head rotation and
   side-by-side views from the same scene. Test identical poses and
   projections first, then introduce eye separation and asymmetric
   projections. Check nearby cockpit geometry, distant terrain and HUD
   alignment. The [VFX1 path](vfx1-research.md) provides a reference for
   orientation only.
4. **Choose the rendering backend and integrate OpenXR.** An enhanced
   software backend is an option for testing resolution and field of view.
   Measure frame time at the intended per-eye resolution before investing
   in it. Evaluate a GLES2-compatible renderer against the target runtime's
   graphics support and performance needs. Keep the scene interface
   independent of that choice. Verify tracked eye poses and projections
   in the headset while preserving the simulation timestep.
