# splitflap

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. The board's behaviour is
> *measured* off the rendered picture by an offline harness that drives the
> real plugin class in a headless GL context, at 640×360 and at 320×180. Each
> check comes with a negative control that has to fail, and all nine do. All 23
> controls change the picture at both rasters, and the bundle registers,
> instantiates and lights pixels under the fleet's oxbow host. **In Resolume on
> a Mac it's only been driven through Arena's REST API:** v0.1.1 loads in Arena
> 7.29, and its five presets are listed, recalled exactly and drawn there as
> stills on a test picture, never watched moving. On Windows, the v0.1.0
> candidate passed the fleet's gate in Resolume Arena 7.27.1, on software
> rendering; v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 5 presets exactly; the gate passed 9 checks and failed none (2 skipped). The flips, the fall and the
> rest are measured one by one under Status.

Your picture on a split-flap departures board, the clattery kind from old stations and
airports, as an FFGL **effect** for Resolume Arena and Avenue. Every cell is a drum of flaps
that can only turn forward, so the board ripples, churns and catches up with the clip the
way a real one does.

![A test card as a board of 32 by 18 flap cells, a ripple of half-flipped cells running across the gradient](docs/hero.png)

<sub>The harness's test card, a third of the way through a change. Rendered by
the plugin's offline harness (`sftest`) rather than captured from Resolume.</sub>

<!-- downloads:start -->

## Download

**[v0.1.0](https://github.com/stoatworks-labs/splitflap/releases/tag/v0.1.0)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`splitflap-0.1.0-macos-universal.dmg`](https://github.com/stoatworks-labs/splitflap/releases/download/v0.1.0/splitflap-0.1.0-macos-universal.dmg) | 236 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`splitflap-macos-universal.zip`](https://github.com/stoatworks-labs/splitflap/releases/latest/download/splitflap-macos-universal.zip) | 195 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`splitflap-0.1.0-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/splitflap/releases/download/v0.1.0/splitflap-0.1.0-windows-x86_64-setup.exe) | 229 KB |
| x64 · .zip archive | [`splitflap-windows-x86_64.zip`](https://github.com/stoatworks-labs/splitflap/releases/latest/download/splitflap-windows-x86_64.zip) | 123 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/splitflap/releases](https://github.com/stoatworks-labs/splitflap/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

A split-flap unit holds a drum of N flaps, each printed with one symbol, and
**it can only turn forward, one flap at a time, at the motor's rate.** To show a
new symbol it has to go through every flap between the one on show and the
target. Give every cell of a board a drum (greys, colours or characters),
point the board at the clip, and the look of a departures board changing falls
out of that one rule. Nothing's animated by hand.

### What falls out

- **A change ripples.** Each cell needs (target − current) mod N flips, so
  cells arrive at different times and a big change sweeps across the board as
  a clatter.
- **Asymmetry.** With the drum printed dark to light, brightening by one step
  is one flip and darkening by one step is N − 1 flips. A fade-up snaps; a
  fade-down churns through the whole drum.
- **A moving picture is never finished.** When the clip changes faster than
  the cells can flip, the board chases it, and every cell mid-flip shows the
  drum's in-between flaps.
- **The flap is a hinged plate.** The top half falls under gravity about the
  split line (an inverted pendulum let go, which hesitates and then slaps),
  lands on the stop with a bounce, and its shading follows its angle. That's
  the flicker you see on a real board, and it's solved from θ″ = (3g/2L) sin θ
  once, in double, on the CPU.

[![Splitflap — the picture on a split-flap departures board, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=72hGrIignmk)

*[Watch it](https://www.youtube.com/watch?v=72hGrIignmk) (62 seconds): the
board flipping up to the picture and chasing the clip, the tails a moving
shape drags when darkening means the whole drum, Flip Time slow and fast, the
fall on eight big cells at a second a flap, three palettes, a departures
listing on the Text drum latched and then scrambled, and Interval updates with
Stagger and Module Width. Rendered through `sftest --pipe`, and silent.*

![A 16 by 9 board of black flaps with GATE 9 lit in cream where the clip is bright](docs/text.png)

<sub>The Text drum: the message is the target where the clip is bright, and the
blank flap where it isn't. Every letter is a run of flips from the blank, and a cell lights at a quarter of full luma.</sub>

## Controls

- **Board:** Columns (4–96), Rows (2–54), Fit (stretch the cells to fill the
  frame; with it off, Cell Aspect is honoured and the board is centred with a
  transparent surround), Cell Aspect, Gap, Split Line.
- **Drum:** Drum (Tones / Colours / Text), Flaps (N, 2–64, for Tones and
  Colours; the Text drum is a fixed 45-character alphabet), Drum Order (Dark to
  Light / Light to Dark / Shuffled; the order is the asymmetry), Palette (six,
  for Colours), Text (the message, wrapping at Columns).
- **Motor:** Flip Time (30 ms to 1 s a flap), Stagger (up to a second of
  per-cell start delay, by a hash of the cell), Module Width (cells in a row
  that share one drive and so start together), Update (Continuous / Interval /
  Onset / Manual), Interval, Update Now, Audio (the host's spectrum, for Onset).
- **Look:** Flap Colour (the lightest tone; the plates are 6 % of it), Light
  Angle (±60° elevation, Lambert on every flap), Bounce (restitution at the
  stop, 0 lands dead), Mix.

Defaults: a 32×18 board of square cells filling the frame, twelve warm-white
tones from dark to light, 80 ms a flap with 150 ms of stagger, chasing the
clip continuously.

![A 32 by 18 board on the Airport palette, the ring in orange and the disc in cream](docs/colours.png)

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the effect's
panel) has five presets for SW Splitflap. Splitflap has no Preset control, so all
five are Arena-only:

- **Departures Board**: a 16 × 9 board on the Text drum in modules of four, amber
  flaps, a wider gap and split line, 60 ms a flap and 0.3 s of stagger. It shows
  whatever message is in Text, where the clip is bright.
- **Airport Colours**: the default 32 × 18 board on the Colours drum and the
  Airport palette: black, cream, yellow, orange and red flaps.
- **Slow Churn**: 48 × 27 cells of 24 tones in shuffled order, a quarter of a
  second a flap, half a second of stagger and a lot of bounce: a board that
  churns.
- **Fine Mosaic**: the largest board, 96 × 54, eight white tones at 40 ms a flap,
  a thin gap, no split line, lit straight on and no bounce: the closest it gets to
  the picture.
- **Night Board**: 32 × 18 cells of 16 ice-blue tones printed light to dark, in
  modules of eight, 0.12 s a flap, lit from below, full bounce.

`presets/arena.json` has the exact values; the
[user guide](https://stoatworks-labs.com/software/splitflap/guide/) says what each
control does. A preset that doesn't use a control leaves it as it is: Palette in
every preset but Airport Colours, Flaps on the Text drum, Flap Colour on the
Colours drum. No preset touches Fit or Cell Aspect (that's your framing), Text
(your message), Update or Interval (when the board reads the clip is a show
decision), Audio (your routing), Mix or Arena's Opacity.

There's nothing to install: the first time Arena or Avenue loads Splitflap, it
writes them into `Documents/Resolume Arena/Presets/Video Effects/SW Splitflap/`
(Avenue's own folders in Avenue) before Resolume reads that folder. Loaded
anywhere but Resolume, it writes nothing. Splitflap only replaces a preset it
wrote and you haven't changed: edit one and yours stays, delete one and it stays
gone. Delete the `SW Splitflap` folder to get them all back, or set
`STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

## Status

**v0.1.1, and still early days.** v0.1.0 came out on 24 September 2026. v0.1.1
adds the presets above, and:

- **One update an onset.** In Onset mode in Resolume, the board no longer updates
  a second time on the tail of a swell. It updates once per onset, and the preview
  and the output agree. Resolume draws each moment more than once (for its
  preview, its output and its thumbnails), and every extra draw used to step the
  onset detector again.
- **No jump when Resolume's clock takes over.** A moment after the effect starts
  in Resolume, the board no longer jumps a quarter of a second of flips ahead,
  Interval mode no longer updates early, and a quiet sound no longer triggers an
  Onset update.
- **Resolume's drawing state given back.** The effect gives Resolume's OpenGL
  state back exactly as it found it, and still draws correctly if the host left
  blending or culling on.
- **Quick to load.** Loading the effect no longer runs a shell command (5.5 ms to
  0.015 ms in the test harness), and the log is written even when your home
  folder's name contains a quote.
- **A cheaper Bounce.** Dragging or automating Bounce costs about 3 ms less a
  frame (9.1–9.4 to 5.9–6.2 ms an instant at 1080p, with Bounce moving every
  frame).
- An opaque clip draws the same bytes as v0.1.0 (three 720-frame films hashed
  identically).

**macOS, v0.1.1 in Resolume Arena 7.29**: Resolume has only driven it through
its REST API. It loads, and every one of the five presets is listed under SW
Splitflap and recalls exactly the values `presets/arena.json` asks for, read back
through the API. Each was drawn there as a still on a test picture; none was
watched moving, so the flips, and the fixes above, are proven by the harness, not
in Resolume.

Verified by measurement on this Mac (Apple Silicon, macOS 26.4), with
`tools/verify.sh` green:

- **The flips.** On an 8×4 board with an 8-flap drum, from one picture of
  distinct tones to another, every cell's top row changed tone exactly
  (t − c) mod 8 times over 94 frames and both halves settled on the target, at
  640×360 and 320×180 (32 of 32 cells each). With backward flips allowed, 8 of
  32 fail.
- **The asymmetry.** A 12-frame flip time: one step brighter is bit-identical
  from frame 11 after the change (the first flap lands on frame 12·1 − 1), one
  step darker from frame 83 (12·7 − 1). Backward, the darken settles on frame
  12.
- **The settle.** A 16×9 board of tones near but not on the flaps, 0.3 s of
  stagger, the default bounce: every cell on its nearest flap by frame 127
  (7 flips + stagger + the 0.38 s flutter), then bit-identical for 30 frames.
- **The fall.** A one-second flip on 90 px and 45 px half-cells: the drawn flap
  within **0.49 px** of L|cos θ(t)| on all 59 frames, against the harness's own
  velocity-Verlet solution of the same physics, and it lands on frame 59. The
  flutter after landing at full bounce (72° on the first rebound) within
  0.48 px over 40 frames. A constant angular acceleration fails on 6 of 6
  assertions; gravity 15 % high lands on frame 55 and fails on 6 of 6.
- **The state survives.** A 640×360 → 320×180 resize (and back) on frame 30 of a
  run, and 8 → 16 columns on frame 30: every cell, and every child cell, kept
  its flap and finished its count. With the state cleared on a resize, 28 of
  32 fail.
- **Frame one.** In Onset mode, all 64 bins at 0.5 from the first frame: no
  onset and no flip in 60 frames; a step to 1.0 fires on its frame and the
  board reaches its target. Unprimed, the detector fires on frame 0 and is
  then deaf to the real onset.
- **Repeat draws** (from v0.1.1). Four films, Continuous, Interval, Manual and
  Onset on a swell every 40 frames, each drawn once a frame and three times at the
  same host time: 0 frames differ, at both rasters. v0.1.0's code differed on 153
  of 160 Onset frames (152 at 320×180); its Continuous, Interval and Manual films
  already matched. `verify.sh` also films 360 frames through every Update mode
  once and three times a frame and hashes them: identical (v0.1.0: 192 of 360
  frames differed).
- **Resolume's clock** (from v0.1.1). SetTime in milliseconds from 499,000,000,
  the unit measured rather than forced, the first 12 frames paced in real time:
  the clock's worst step is 2.2 ms off one frame, the real-time pacing's jitter
  (v0.1.0: 499,000 s); three flips land on frame 36, against 35 on a forced clock
  (v0.1.0: 22); Interval at 2 s holds its first latch on all 70 frames watched
  (v0.1.0: none); and a small rise after the switch fires nothing (v0.1.0 fired
  once and moved the board on 57 frames).
- **The host's GL state** (from v0.1.1). A state that is none of the defaults
  (textures on eight units, unit 5 active, a program, a vertex array and a buffer
  bound, odd pixel-store alignments, a clear and a blend colour, additive
  blending, depth test, culling and scissor on) comes back unchanged from InitGL
  and 30 frames that change Text, Drum and Columns: 0 states changed over 31
  calls, and 0 bytes of the picture differ from a clean context's. v0.1.0 left
  269 changed, and under culling every byte was off (21 % with only blending on).
- **The constructor** (from v0.1.1). 0.015 ms and no disk in the harness; inside
  Resolume the first one also installs the bundled presets (v0.1.0: 5.5 ms, the log
  folder made through a shell); the first log line makes the folder, through a
  path with quotes in it, which v0.1.0 never made.
- **Bounce's table** (from v0.1.1) is bit-identical to v0.1.0's over 1,803 solves,
  on arm64 and x86_64.
- **No dead controls.** All 23 change the picture at 640×360 and 320×180.
- **The pipe.** Three 64×36 frames are 27,648 bytes; a reader that hangs up
  gets exit status 1, not SIGPIPE's 141.
- **Cost**, `sftest --bench` (60 frames after a 20-frame warm-up, glFinish both
  sides, the largest board the controls allow, 96×54, the universal build):
  **1.16 ms at 1280×720, 1.60 ms at 1920×1080, 4.21 ms at 3840×2160**, which is a
  quarter of a 60 fps frame at 4K on the biggest board. The machine was running
  seven other builds at the time: the same binary read 6.0, 7.4 and 11.6 ms with
  the load average at 13 (and 1.99, 3.01 and 5.53 ms during `verify.sh`), so
  the numbers above are the quietest of four runs rather than a promise. The board
  pass is one state fetch and a few branches per pixel, so it isn't free. From
  v0.1.1 the bench adds three lines at 1080p on the same board, a baseline and two
  habits of a real host: in `verify.sh`'s run, one draw an instant 1.50 ms, three draws an
  instant 1.81 ms, and Bounce moving every frame 5.7 ms (5.9–6.2 ms in the fix's
  own runs, 9.1–9.4 ms on v0.1.0's code).
- The bundle is universal (`lipo`: x86_64 arm64), exports `plugMain`, ad-hoc
  signs, and probes under oxbow as **SW Splitflap / SF01 / effect**.
- **Arena presets** (from v0.1.1): `verify.sh`'s "Arena presets" step finds the
  preset XML compiled in is what `presets/arena.json` says.
- **Windows, v0.1.1**: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 5 presets exactly; the gate passed 9 checks and failed none (2 skipped).
- **Windows, v0.1.0 in Resolume Arena 7.27.1** (win-lab, Mesa llvmpipe, no GPU, 2026-09-24): the v0.1.0 candidate DLL loads from Extra Effects and registers as `SW Splitflap` / `SF01` / effect. All 30 host controls match the declaration in name, order, type, range and default, it renders, and Arena's log stays clean: 9 of the fleet gate's 9 checks, with 15 controls moving the picture (Cell Aspect under Fit off, Palette under the Colours drum). Seven controls read inert on the gate's still carrier, as expected: Flip Time, Stagger, Module Width, Update, Interval, Bounce and Drum Order only act while cells are moving or settle to the same tone, and the harness measures each of them. Audio was skipped for want of a sound device. Software rendering says nothing about a GPU or about speed.

What isn't verified:

- **In Resolume on macOS, only driven through Arena's REST API** (above): it
  loads, and its presets list, recall and draw as stills. Everything else above
  but the Windows run is the offline harness driving the real plugin class in a
  headless GL context. How 23 controls in four groups look in the inspector,
  whether a Text parameter on an effect is comfortable to edit there, and the
  board moving in Arena's own window are untested. The v0.1.1 fixes are proven by
  the harness, not watched in Resolume, and whether Resolume ever leaves blending
  or culling on is unknown.
- **No real audio has reached it in a host.** The onset detector sums root
  magnitude over all 64 bins and only asks whether more of them just got
  louder, so it assumes nothing about the bins' layout. Its thresholds were
  set on synthetic spectra, not on programme material through Resolume's FFT.
- **The harness has only run on macOS.** That's this Mac's GPU and, in CI,
  GitHub's macOS runner, where the picture checks and the control sweep pass on
  software GL. The Windows CI job builds the DLL and runs no checks.
- No Preset control (the five presets are only in Resolume's own menu) and no
  OpenFX port. There's a [user guide](https://stoatworks-labs.com/software/splitflap/guide/)
  and a browser demo at [splitflap-demo.stoatworks-labs.com](https://splitflap-demo.stoatworks-labs.com)
  (a port of the shaders and the CPU half to a web page, rather than the plugin).
- **The Text drum lights a cell at a quarter of full luma**, lowered from a half before the
  tag: the release survey measured every bundled demo clip's cell means at the latch frame,
  and at 0.5 none lit more than 18 of 120 cells. Rainbow and Candy have no dark stop, so a
  dark cell takes their first swatch; the guide says which palettes to use on a dark clip.

## Installing

Build it (below) and run `cmake --install build`, which puts `Splitflap.bundle` into
`~/Documents/Resolume Arena/Extra Effects`; for Avenue pass
`--prefix "$HOME/Documents/Resolume Avenue/Extra Effects"`. On macOS, v0.1.1 has
loaded in Arena 7.29, driven through its REST API; on Windows, v0.1.0's release
DLL has, and v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 5 presets exactly; the gate passed 9 checks and failed none (2 skipped) (see Status).

## Building

It's C++17 and GLSL 4.10, CMake and FFGL 2.1 (the SDK is vendored as a submodule pinned to
`b1afaf9`). macOS builds are universal (arm64 + x86_64); Windows needs GLEW
via vcpkg.

    git clone --recursive https://github.com/stoatworks-labs/splitflap
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build

## Building and testing

The offline harness renders the real plugin class headlessly and reads the
picture back:

    ./build/sftest --out /tmp/frame.png              # the test card, 120 frames in
    ./build/sftest --out /tmp/f.png --drift 2        # with the card on the move
    ./build/sftest --flips                           # (t - c) mod N, off the picture
    ./build/sftest --asymmetry                       # one flip up, N - 1 down
    ./build/sftest --settle                          # nearest flap, then bit-identical
    ./build/sftest --fall                            # the plate against the physics
    ./build/sftest --resize                          # the state across a resize and a regrid
    ./build/sftest --prime                           # frame one fires nothing
    ./build/sftest --repeats                         # three draws an instant draw what one does
    ./build/sftest --hostclock                       # Resolume's clock, measured: no jump at the switch
    ./build/sftest --glstate                         # the host's GL state comes back as it was
    ./build/sftest --all                             # every check above
    ./build/sftest --construct                       # the constructor: microseconds, no disk (run alone)
    ./build/sftest --negative                        # every broken model must fail
    ./build/sftest --bench                           # 720p, 1080p, 4K on a 96 x 54 board
    python3 tools/sweep.py                           # no control is silently dead
    tools/verify.sh                                  # all of it (bash)

Frames for video, in the fleet's format:

    ffmpeg -i in.mov -f rawvideo -pix_fmt rgba - \
      | ./build/sftest --pipe --size 1920x1080 --fps 60 --script cues.txt \
      | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -r 60 -i - out.mov

`--repeat 3` draws every frame three times at one host time, as Resolume does, and
a cue script can carry an `Audio` track, which sets every spectrum bin, for Onset.

`tools/clips.sh` runs a few of Resolume's bundled demo clips through the
defaults and writes a still of each.

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under
`presets/arena/`, which is committed and compiled into the plugin, and
`tools/verify.sh` checks it is current.

## Diagnostics

`source/Diag.{h,cpp}` writes a log file and nothing else, with no crash handler, since
this runs inside Resolume. It records the GL driver, which shader failed if one did, the
host clock's unit, and whether audio ever reached the layer. From v0.1.1 the folder and
the file are made with the first line logged (InitGL's), never when the effect is created.

    ~/Library/Logs/splitflap/splitflap.YYYY-MM-DD.log

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT.

The mechanism is the split-flap display's own (a drum that turns one way),
and the flap's fall is the textbook rigid plate about an edge. No board's
typeface, artwork or sound was used: the font is graticule's, I made the palettes,
and there's no clatter because FFGL has no audio output. Which is a shame, as the
clatter is half the fun.

## The browser demo

[splitflap-demo.stoatworks-labs.com](https://splitflap-demo.stoatworks-labs.com)
runs the plugin's own shaders in WebGL2 on generated clips (the motor that
holds every cell's state in a float texel included), with the fall table, the
drum print, the font, the onset detector and the update decision ported to
JavaScript by hand. It's a port to a web page rather than the plugin: no audio
reaches it (so Onset mode never fires), Update Now is a button, the integer
controls are dropdowns, and the page says all of this.
`demo/tools/check_shaders.py` holds the page's copy of every shader and of the
font to the C++, and `tools/verify.sh` runs it.
