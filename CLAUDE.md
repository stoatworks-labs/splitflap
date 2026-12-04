# splitflap

The picture on a split-flap departures board, as an FFGL **effect** for
Resolume Arena/Avenue. C++/GLSL, CMake MODULE → universal `.bundle` (macOS) +
Windows `.dll`. MIT. Intended home `github.com/stoatworks-labs/splitflap`.

Read `AGENTS.md` before changing the motor, the state encoding, the flap curve
or the parameter list.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64` (use a different
  directory, e.g. `build-dev`; `tools/verify.sh` deletes and rebuilds `build`)
- Build: `cmake --build build`
- Install into Arena: `cmake --install build` → `~/Documents/Resolume Arena/Extra Effects`
  (untested; never run by this repo's own workflow)
- Render a frame offline: `./build/sftest --out /tmp/f.png --size 1920x1080 --frames 120`
  (`--drift 2` walks the test card sideways so the board has something to chase)
- Set anything by name: `--set "Columns=16" --set "Drum=2" --set "Text=GATE 9"`
  (options by index: Drum 0 Tones, 1 Colours, 2 Text; Drum Order 0 Dark to
  Light, 1 Light to Dark, 2 Shuffled; Update 0 Continuous, 1 Interval, 2 Onset,
  3 Manual; Palette 0 Amber, 1 Airport, 2 Rainbow, 3 Ocean, 4 Ember, 5 Candy)
- Frames for video: `./build/sftest --pipe --size 1920x1080 --fps 60 --script cues.txt | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -r 60 -i - out.mov`
  — a cue script is `frame  Parameter Name  value`; standard parameters ramp
  between keys, options/booleans/integers/events STEP. An `Audio` track sets
  every spectrum bin, ramped (for Onset). A reader that hangs up gets exit 1
  (SIGPIPE is ignored). With nothing on stdin and `--frames N` it films the test
  card (moving with `--drift PX`). `--repeat N` (with `--out` or `--pipe`) draws
  every frame N times at one SetTime, as Resolume does.
- List parameters: `./build/sftest --list` (prints the real range of an option)
- Demo clips: `tools/clips.sh [out-dir]` (needs ffmpeg and a Resolume install)

## Verify
- Everything: `tools/verify.sh` (fresh universal build + every check + the
  negatives + `--construct` + the repeat-draws film + the pipe + the demo's
  shaders + two sweeps + the bundle and oxbow + the bench + the Arena presets,
  ~3 min; bash, not zsh)
- **The checks, each read off the rendered picture at 640x360 and 320x180:**
  - `./build/sftest --flips` — every cell makes (t − c) mod N flips, as tone changes on its top row
  - `./build/sftest --asymmetry` — one step brighter is one flip time, one darker N − 1
  - `./build/sftest --settle` — a still input lands on the nearest flap within the bound, then bit-identical
  - `./build/sftest --fall` — the flap's projected height against the harness's own rigid-body solution; lands on frame 59 of a one-second flip
  - `./build/sftest --resize` — a picture resize and an 8 → 16 column regrid mid-flip keep every flap
  - `./build/sftest --prime` — loud audio on frame one fires nothing; a real onset fires
  - `./build/sftest --repeats` — four films (Continuous, Interval, Manual, Onset on a swell) drawn three times an instant = drawn once, byte for byte
  - `./build/sftest --hostclock` — Resolume's clock (ms from 499,000,000, unit measured not forced, first 12 frames paced in real time): no jump at the switch, flips on time, Interval holds, a quiet rise fires nothing
  - `./build/sftest --glstate` — a dirtied host GL state comes back unchanged from InitGL and 30 frames; the picture is a clean context's
  - `./build/sftest --all` — those nine
  - `./build/sftest --construct` — the first constructor under 1 ms and diskless; the first log line makes the folder through a quoted path. Its own process: run it alone (not in `--all`)
  - `./build/sftest --negative` — every check against its broken model; each must fail (9 of 9)
  - `./build/sftest --names` — no name over 16 characters, none duplicated
  - `./build/sftest --font` — the Text drum's alphabet, as glyphs
- Cost: `./build/sftest --bench` (720p, 1080p, 4K; then at 1080p one draw an
  instant, three draws an instant, and Bounce moving every frame)
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`, `--binary PATH`)
- The mutation test: `tools/mutate.sh` (one character of the shipped GLSL; a few minutes)
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with
  `ARENA_PRESETS_KIT`; skipped loudly without the backend checkout)

## Arena presets
- SW Splitflap (`presets/arena/Video Effects/SW Splitflap/`) has five, all
  Arena-only (there is no Preset control): Departures Board, Airport Colours,
  Slow Churn, Fine Mosaic, Night Board. Ledger `SF01`
  (`arena_presets_embed(splitflap_core … SF01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit
  both: the build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Fit, Cell Aspect, Update, Interval, Audio, Mix, Opacity. Text isn't in
  the harvested schema, so no preset carries it. Per-preset `leave`: Palette
  (all but Airport Colours), Flaps (Departures Board), Flap Colour (Airport
  Colours). The About block is never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by
  the kit's `sync.sh`; edit the master. The constructor calls `installBundled`,
  which writes only inside Arena/Avenue, once per process, and never deletes:
  keep preset names stable once shipped.

## Notes
- **The motor shader is the plugin.** One fragment per cell holds the state
  (flap, phase, target, timer) in an RGBA32F texel, latches a target when the
  update fires, and advances by the frame's `Dt`. A cell only ever moves
  forward, one flap at a time. A wrong count is a motor fix; a wrong pixel is
  a board-shader fix.
- **Time never reaches the shader as an absolute.** The CPU's `Clock` settles
  the host's unit and hands the motor a clamped frame delta. Resolume's clock
  is ~499 million ms; a float phase from it would step by 0.03 s.
- **The state's size is the grid's, not the picture's.** A picture resize does
  not touch it; a Columns/Rows change re-maps the old state onto the new grid
  in the motor pass (the buffer being written is sized to the new grid, the one
  being read is whatever the last frame's grid was).
- **Frame one primes the onset detector.** Previous spectrum = current, floor
  seeded from the level; the floor only moves when `dt > 0`.
- **Repeat draws:** Resolume draws every instant 2+ times at one SetTime. At the
  top of ProcessOpenGL a step under `kRepeatSeconds` (0.0005; raw host units
  until the unit is known) is a repeat for up to `kMaxRepeats` (8) in a row: it
  draws the board and steps nothing (clock, detector, update decision, motor).
  **The motor is the identity at dt = 0, so only Onset with a falling-flux tail
  shows a repeat bug**; any Continuous, Interval or Manual check passes anyway.
- **The unit switch carries on by the frame's own host step** and keeps the
  offset (`Clock::mOffset`), never a step across the two clocks. The harness's
  forced clock never meets the vote: anything about the vote or the switch
  needs `--hostclock`. `Clock::debugStepAcross` is its negative control.
- **`HostGLState` (`GLState.h`)** wraps InitGL and ProcessOpenGL: viewport,
  clear and blend colours, blend/depth/cull/scissor and the blend functions,
  program, VAO, array buffer, pack/unpack buffers, framebuffers, pixel-store
  alignments, active unit and units 0-7, saved on entry and restored on every
  return; blend, depth, cull and scissor off for the passes. **The screen quad
  is culled under GL_BACK culling**, and five interleaved
  `ScopedSamplerActivation` / `Scoped2DTextureBinding` pairs leave units 1 to 3
  bound. `--glstate` dirties all of it first.
- **Never make `diag::init` touch the disk** (the constructor calls it): it sets
  a flag, and the folder (mkdir(2), never a shell) and the build line wait for
  the first line logged, InitGL's. The preset installer's logger calls
  `diag::init` itself.
- **The fall to the first impact is cached** (`SolveFlap`, process-wide, under
  a mutex): a Bounce change integrates only the flutter. The table must stay
  bit-identical; a coarser flutter step would break that.
- **A cell's mean is sixteen taps at a whole mip level** whose texel is at most
  an eighth of the cell, so the taps' footprints stop at the cell's edge.
  Trilinear at the cell's own level bleeds the neighbours in.
- **Options map by index in `Controls.cpp` (`OptionIndex`)**; the SDK's range
  for an option reads back 0..1 whatever the element count, and `--list`
  prints the real one for the sweep.
- **GLSL reserved words**: `patch sample input output filter common active half
  layout flat`. The plate's rest shade is `plateShade`, not `flat`.
- `SetParamInfo` clamps a STANDARD default into 0..1; Columns, Rows, Flaps and
  Module Width are `FF_TYPE_INTEGER`, which is exempt.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no
  host can instantiate the plugin. Here it also stores `Text`.
- `splitflap_core` is an OBJECT library, not STATIC.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `SF01`. Display name `SW Splitflap`. Bundle id `com.stoatworks.ffgl.splitflap`.
- Released v0.1.0 (2026-09-24); v0.1.1 next (the Arena presets and the host fixes).
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are GENERATED by stoatworks-backend
  (`scripts/sync-about.py` from the website's projects.json, and
  `scripts/sync-attributions.py`); never edit them here. The About block is five
  entries (text plus four buttons, `PT_ABOUT_BUTTON_4`), and `Splitflap.cpp`'s
  `static_assert` holds the count to `about::kParamCount`.
- The Text drum's threshold is a quarter of full luma (`targetFor` in the motor
  shader); it was a half until the release survey showed no bundled demo clip
  cleared it on more than 18 of 120 cells.
- `docs/USER-GUIDE.md` is the user guide's only source; the site page and
  `docs/USER-GUIDE.pdf` are built from it by the website's `build_guides.py`.

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.1 loaded in Arena
  7.29, all five presets listed and recalled exactly (`arena_presets.py check`)
  and drawn as stills (`shots`), never checked moving. The v0.1.1 fixes are
  proven by the harness, not in Arena; whether Resolume ever leaves blending or
  culling on is unknown. No real audio has reached it in a host. On Windows,
  v0.1.0 met Arena 7.27.1 in the fleet gate (software rendering); v0.1.1 on
  Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 5 presets exactly; the gate passed 9 checks and failed none (2 skipped). CI runs the checks and the sweep on GitHub's macOS
  runner (software GL) and builds the Windows DLL.
- No Preset control (the five presets are Arena-only), no OpenFX port. The user
  guide is `docs/USER-GUIDE.md`; the browser demo is `demo/` (see the section at
  the end of this file). v0.1.1 changed nothing the demo copies.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside
Resolume). It records the GL driver, which shader failed, the host clock's unit
and whether audio reached the layer. The folder and file are made on the first
line logged (InitGL's), never by the constructor; `SPLITFLAP_LOG_DIR` moves them
(`--construct` uses it).

    ~/Library/Logs/splitflap/splitflap.YYYY-MM-DD.log

## The browser demo
- `demo/` is the page at splitflap-demo.stoatworks-labs.com: the four shaders
  and the font table verbatim in `demo/plugin.js` (written by
  `demo/tools/splice_shaders.py`), over a JS port of `Flap.cpp`, `Drum.cpp`,
  `Font.cpp`, `Onset.cpp`, `Controls.cpp` and `ProcessOpenGL`'s sequence. No
  audio; Update Now is a button; the integer controls are dropdowns.
- `python3 demo/tools/check_shaders.py` holds every shader and the font to the
  C++; `tools/verify.sh` runs it. Change a shader: run the splice, never edit
  the JS copy.
- `demo/vendor/` is the shared kit, vendored by stoatworks-backend's
  `resolume-demo/sync.sh`; never edit it.
- Deploys on push to main (`.github/workflows/deploy.yml`), or by hand with
  `cf-run npx wrangler deploy`. The host is a Worker ROUTE behind a proxied
  AAAA record, not a custom domain (the zone is at Cloudflare's 100-domain
  limit).
