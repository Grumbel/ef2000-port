<!-- SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception -->

# OpenGL renderer and VR

`ef2000-modern` is the recovered game with the flight drawn by OpenGL 3.3 or
OpenGL ES 2.0, on a monitor or in an OpenXR headset:

```bash
nix run .#ef2000-modern -- /path/to/EF2000        # monitor
nix run .#ef2000-modern -- --vr /path/to/EF2000   # OpenXR headset
nix run .#ef2000-modern -- --help                 # all options
```

| Key / Button | Effect |
| --- | --- |
| F12 / Start / Guide | open or close the port menu (pauses gameplay) |
| F11 / Alt+Enter | toggle fullscreen |
| Alt+G | switch between OpenGL and the game's own renderer |
| Ctrl+R | the direction you look in becomes straight ahead (headset active) |
| F10 / Shift+F12 | passed through to EF2000 (padlock / screenshot) |

## Gamepad support and port menu

`ef2000-modern` supports full gamepad play across menus, briefings, and flight
without extra setup (connect or unplug at any time; unplugging during flight
opens the port menu to pause).

- **Port menu (`F12` / `Start` / `Guide`)**: navigable with D-pad, left stick,
  `A` (select), `B` (back), arrow keys, Enter/Space, Esc, or mouse. Changes to
  Graphics, Sound, and Controls apply immediately and save to
  `$XDG_CONFIG_HOME/ef2000/config`.
- **2D menu mouse emulation**: outside of 3D flight, the left stick and D-pad
  move EF2000's mouse cursor (`LB` slows for precision, `RB` speeds up, `L3`
  centers), `A` / `B` are left / right click, `X` = Enter, `Y` = Space, and
  `Back` = Esc. Real mouse and keyboard keep working alongside it.
- **4-layer flight profile**: `LB` and `RB` act as shift layers (holding `LB`
  or `RB` in flight shows an optional live help card with controller-matched
  button names). A button keeps its pressed layer even if `LB`/`RB` is released
  first, and the right stick keeps its mode until centered. Holding one shoulder
  button and tapping the other cycles views.

| Control | Alone | LB (Aircraft & Avionics) | RB (Weapons & Views) | LB + RB (Rare / Irreversible) |
| --- | --- | --- | --- | --- |
| Left stick | Roll / pitch | Roll / pitch | Roll / pitch | Roll / pitch |
| Right stick Y | Latched throttle (+ AB detent) | HUD brightness (`U`) / declutter (`Alt+H`) | Pan up / down (`Shift+Up/Down`) | Pan up / down |
| Right stick X | Rudder | MFD 1 (`KP 1`) / MFD 3 (`KP 3`) | Pan left / right (`Shift+Left/Right`) | Look left / right (`KP 7`/`9`) |
| LT / RT | Analog rudder L / R | Wheel brake (`W`) / AB toggle (`KP *`/`/`) | Zoom out / in (`Shift+KP 1`/`7`) | Left / right engine (`[`/`]`) |
| A | Fire (`Space`) | Autopilot (`A`) | Fire (`Space`) | Autopilot mode (`Alt+A`) |
| B | Next AA weapon (`Enter`) | Auto-level (`L`) | Next AG weapon (`Backspace`) | Deploy brake chute (`Shift+B`) |
| X | Next target (`C`) | Chaff (`Insert`) | TIALD (`T`) | Jettison tanks (`Shift+J`) |
| Y | Radar (`R`) | Flares (`Delete`) | Padlock view (`F10`) | Drop all stores (`Alt+J`) |
| D-pad Up / Down | Air brake (`B`) / Gear (`G`) | Night vision (`V`) / ECM (`E`) | HUD views (`F1`) / External (`F4`) | Time warp (`Shift+T`) / Skip (`Shift+S`) |
| D-pad Left / Right | ILS (`I`) / JTIDS (`J`) | DASS (`D`) / MFD 2 (`KP 2`) | Prev / next waypoint (`Alt+W`/`Shift+W`) | Refuel probe (`'`) / Briefing (`KP 0`) |
| L3 / R3 | Wingman (`Q`) / Look ahead or VR recenter | HUD overlay (`Shift+A`) / Warning panel (`KP 4`) | VR cockpit (`Shift+F1`) / Rear view (`F3`) | Release chute (`Alt+B`) / Satellite (`Shift+F4`) |
| Back | Map (`M`) | Pause (`P`) | Game `Esc` | **Eject** (`Shift+Esc`) |
| Start / Guide | Port menu | Port menu | Port menu | Port menu |

Use `--gamepad-raw` (or `Controls -> Gamepad mode -> Raw`) for raw axis/button
passthrough.

`--vr` needs a running OpenXR runtime (Monado, SteamVR) and OpenGL 3.3. Menus
appear on a flat screen 2 m away. The mouse uses the whole window.

## How it stays apart from the decompilation

No code in `decomp/src/` depends on this renderer. `ef2000-modern` links the
same objects as `ef2000-decomp`, and the other Nix targets build without the
two directories below. One thing in `decomp/src/` exists only for the renderer:
the native shape interpreter (`shape_stream.c`) remembers the scale of each
vertex, outside the game's memory.

- `modern/link_hooks.txt` lists the recovered functions that the renderer
  replaces. `tools/link_hooks.py` makes them weak in copies of the objects;
  the original stays callable as `ef_original_<name>`. The build stops if a
  listed function is missing, or if the compiler inlined or cloned it. After
  renaming one in `decomp/src/`, change the list too.
- `decomp/modern/scene_capture.c` holds these replacements. It is derived
  from the game and has the game's licence note.
- `modern/` is independent code: `scene_gl.c` draws a captured frame,
  `view.c` has the eye geometry, `vr.c` the OpenXR session and `video_gl.c`
  the window.
- `runtime/decomp_video.h` is the interface between the SDL frontend and
  either way of drawing.

## How a frame is made

1. The game runs its own render pass. The hooks record each polygon, line,
   point and disc in camera space instead of filling pixels. This includes the
   cockpit, which is part of the aircraft's mesh. The HUD and texts still go
   into the frame buffer, on a key colour.
2. For a wider or turned view, the hooks widen the clip window and turn the
   camera before the pass, so the game culls and sorts for that direction.
   They restore the game's values afterwards.
3. OpenGL draws the record in the game's order, without a depth buffer, then
   the frame buffer as a layer on top. In a headset, the newest head position
   is used here, so turning the head does not wait for the game.

Details that are easy to get wrong:

- **Scale.** One world unit is 16 feet. To gain precision, shape streams
  multiply an object's position by a number of their own (14, 210, 1100 and
  1500 occur) and use vertices as much larger. One eye cannot see that; two
  eyes or a moving head can. The number cannot be worked out from the vertices
  when the object is at the camera, as the own aircraft is in the cockpit
  view, so the interpreter keeps it for each vertex (`ef_shape_vertex_scale`)
  and the capture divides by it.
- **Texture tiles.** A shape can select a part of a texture page, which then
  repeats (runways do). Only some span routines apply that mask.
- **Points and dashes.** Both are measured in game pixels, centred on the
  projected position. Approach lights are dashed lines.
- **HUD and displays.** The game draws the HUD at 320x200 or 640x480 and the
  cockpit's displays into 256x192 texture pages. `decomp/modern/fine_layer.c`
  keeps a copy of each with 3 to 6 times the pixels each way. The hooks let
  the game draw, then repeat lines, text, rectangles and polygons in the copy.
  Pixels drawn any other way (maps, button art, camera pictures) are found by
  comparison and appear as squares, so a missing hook costs sharpness, not
  content. Letters are strokes through the middles of the font's pixels.
- **Rounding.** The game rounds projected points to its pixels.
  `fine_layer.c` remembers the fractions, so target boxes, pitch ladder,
  flight path marker and heading tape move smoothly. Symbols that share a
  pixel of the game share one position: formations otherwise look like
  several boxes.
- **Sky.** The game draws a flat panel for a level camera. The capture bends
  it into a dome.
- **Pacing.** `xrWaitFrame` runs in its own thread. In the game's thread it
  left the game one tick per picture and slowed it down.

## Limits

- Tested in Monado's simulated headset only, never in a real one.
- The HUD and messages are one flat picture. It is infinitely far away by
  default, which keeps the HUD on its targets; `--overlay-distance` brings
  all of it closer. The HUD is not cut off at the edge of its glass when the
  head moves aside.
- Bitmaps on the displays and the instruments' artwork keep the resolution of
  the game's files.
- The question after Shift+Q shows the HUD on plain grey, without the world.
- Not drawn: sun flare, water ripples, heat haze. HUD effects that read the
  picture behind them read the key colour.
- Cockpit art that uses the key colour (0xff) would become transparent. None
  has been seen, but nobody has searched for it.
- Two eyes share the painter's order of the middle of the head. Very close
  objects may sort wrongly in one eye.

## Testing without a headset

Use a private Xvfb display. Without a GPU, set `LIBGL_ALWAYS_SOFTWARE=1`; Mesa
then has no multisampled OpenGL 3.3 window, so add `--msaa 0` or the game
falls back to OpenGL ES.

- `--vr-sim Y,P,R` draws both eyes side by side without a runtime.
- `--stereo` shows both eyes. `--eye-distance 1000` exaggerates the depth and
  reveals objects at a wrong scale.
- `--head 70,0,0,110` looks 70 degrees right with a 110 degree field of view.
- `--original` starts with the game's own software renderer (Alt+G switches back).
- `--show-paths` prints resolved XDG / portable `userdata/` directories and exits.
- `--version` prints `ef2000-modern <version>` and exits.
- `--head-position 0.15,0.05,0.1` leans 15 cm right, 5 cm up and 10 cm forward.
  The cockpit must shift against the landscape, the HUD must not.
- `--vr` works with Monado's null compositor. The service needs a pipe as
  standard input, and both programs the same `XDG_RUNTIME_DIR`:

```bash
monado=$(nix build --no-link --print-out-paths nixpkgs#monado)
sleep 1000 | XRT_COMPOSITOR_NULL=1 "$monado/bin/monado-service" &
XR_RUNTIME_JSON=$monado/share/openxr/1/openxr_monado.json \
  nix run .#ef2000-modern -- --vr /path/to/EF2000
```

The Nix build runs `decomp/modern/tests/shape_scale.c`, which checks the scales
of an object at the camera with a made-up shape. `CHECK_SHAPE_SCALE=1` does the
same in `modern/build.sh`.

For quick rebuilds, `OPENXR=1 modern/build.sh OBJECTS BUILD_DIR OUTPUT` takes
the objects of `.#ef2000-decomp-objects` and compiles only what changed.
