# splitflap — orientation for another LLM (or a newcomer)

**What it is:** an FFGL 2.1 **effect** for Resolume Arena/Avenue that shows
the clip on a split-flap departures board: every cell a drum of flaps that can
only turn forward, one flap at a time, at the motor's rate, and every flap in
the air a hinged plate falling under gravity. C++17 + GLSL 4.10, CMake,
universal macOS `.bundle` and a Windows `.dll`. MIT. Home
`github.com/stoatworks-labs/splitflap`; built and released 2026-09-24 as v0.1.0.
**v0.1.1** adds five Arena-native presets (*Arena-native presets*, near the end)
and the fixes under *Resolume's habits, found for v0.1.1* in the traps. On macOS
Resolume has only driven it through its REST API: v0.1.1 in Arena 7.29, the
presets listed, recalled exactly and drawn as stills. v0.1.0's Windows build met
the fleet's Arena gate (see *What is genuinely verified*); v0.1.1 on Windows:
Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 5 presets exactly; the gate passed 9 checks and failed none (2 skipped).

`CLAUDE.md` is the command reference. This file is the *why*: the idea, every
number in the harness and where its tolerance comes from, whether each would
hold on another rasteriser, the negative controls, the mutation test, the traps
this build actually hit, the decisions taken without asking, what is verified
and what is assumed.

---

## The one idea

**A drum can only turn forward.** A split-flap unit holds N flaps, each printed
with one symbol, and to show a new one it passes through every flap between
the one on show and the target. Point a board of such cells at the clip and
the look of a departures board changing falls out of that one constraint:

- **A change ripples**, because each cell needs (target − current) mod N flips
  and they arrive at different times.
- **Asymmetry**, because with the drum printed dark to light a step brighter is
  one flip and a step darker is N − 1.
- **A moving picture is never finished**, because the board chases a clip that
  changes faster than the cells can flip, and a cell mid-flip shows the drum's
  intermediate flaps.
- **The flap is a hinged plate**: θ″ = (3g/2L) sin θ from three degrees past
  vertical, an inverted pendulum let go, which hesitates and then slaps on to
  the stop, where restitution e lets it flutter. Its Lambert shading follows
  its angle. `Flip Time` is the only knob: it scales g so the fall takes one
  flip time.

Nothing is animated. The motor is a state machine per cell in a float texel;
the board is drawn from that state and a table of the fall.

---

## Shape of the code

    source/Controls.*      parameter ids, 0..1 to engineering units, OptionIndex.
    source/Flap.*          the rigid plate solved in double: RK4, impacts
                           interpolated inside the step, sampled to a table in
                           flip units. angleAt() is the shader's arithmetic.
                           From v0.1.1 the fall to the first impact (which
                           Bounce does not touch) is solved once and cached,
                           process-wide, under a mutex.
    source/Drum.*          what the flaps are printed with: tones, palettes, the
                           Text alphabet, the three orders, the message layout.
    source/Onset.*         spectral flux over the 64 bins, primed on frame one.
    source/Shaders.cpp     copy (mip chain); motor (one fragment per cell, the
                           state machine); board (halves, flaps, flutter, shade).
    source/Splitflap.*     the plugin: parameters, the clock, the update
                           decision, the three passes, the tables, test hooks;
                           from v0.1.1 the repeat guard (kRepeatSeconds,
                           kMaxRepeats) at the top of ProcessOpenGL.
    source/GLState.h       HostGLState (v0.1.1): the host's GL state saved in
                           InitGL and ProcessOpenGL and put back on every
                           return; blend, depth, cull and scissor off meanwhile.
    source/ArenaPresets.*  the fleet kit's preset installer, vendored.
    presets/arena.json     the five Arena presets, by hand (no Preset control).
    presets/arena/         their XML, built by the kit, committed, compiled in
                           by cmake/ArenaPresets.cmake.
    presets/arena-schema.json  Arena's own control list, from `harvest`.
    source/PassBuffer.*    tinsel's FFGLFBO with the leak fixed.
    source/{Clock,Diag,Font}  carried from graticule via pattern. From v0.1.1
                           Clock carries on by the frame's own host step at the
                           unit switch (pattern's fix), and Diag makes its
                           folder with mkdir(2) on the first line logged.
    tools/sftest/main.cpp  the harness: the nine checks, --construct,
                           negatives, --out, --pipe (both with --repeat N),
                           --bench, --list, --names, --font.
    tools/sweep.py         no control is silently dead, at two rasters.
    tools/verify.sh        all of it. Bash: the pipe step reads PIPESTATUS.
    tools/mutate.sh        one character of the shipped GLSL, per check.
    tools/clips.sh         Resolume's demo clips through the defaults, for a look.

### The state texel

RGBA32F, one per cell, ping-ponged between two `PassBuffer`s sized to the grid:

    r  c   the flap on show, 0..N-1
    g  p   the fall phase of the flap in the air, 0 < p < 1; 0 when none is
    b  t   the latched target
    a  a   seconds: > 0 the stagger still to wait; <= 0 minus the seconds since
           the last flap landed, which drives the flutter

    idle      t == c && p == 0        waiting   t != c && p == 0 && a > 0
    falling   p > 0                   armed     t != c && p == 0 && a <= 0

Advancing is closed-form: `np = p + dt / FlipTime`, `steps = floor( np )`,
compared with `remaining = ( t − c ) mod N` (N if that is 0 while a flap is
in the air: a target equal to the flap on show means the whole drum round).
No loop, no sampled comparator.

---

## Every number in the harness

All nine checks read the rendered picture — never the state texture — through
the real plugin class, at 640×360 and 320×180, with a synthetic 60 fps clock
and, in all but `--hostclock`, the plugin's clock forced to seconds
(`--hostclock` also reads the clock, `--glstate` the GL state). The six
v0.1.0 checks and `--hostclock` use one measurement board; `--repeats` and
`--glstate` run the defaults on the drifting test card. The measurement board: full frame,
no gap, no split line, white flaps lit straight on (so a tone k of N draws as
0.06 + 0.94 k/(N−1), at least 34 levels apart for N ≤ 8), Tones dark to light,
no stagger, no bounce, updating continuously, 0.2 s a flap (12 frames).

| Check | The number | Where it comes from |
| --- | --- | --- |
| `--flips` | **0 of 32** cells wrong, both rasters | An 8×4 board of an 8-flap drum, picture A (tone (col+row) mod 8) then B ((3col+5row+2) mod 8). The count is the number of changes of the tone at the centre column of the top row of each cell's top half. The flap in the air uncovers that row once cos θ < 1 − 0.5/L, at u ≈ 0.3 of its fall, and the next flap covers it only once it has itself left, so every flap on the drum shows there for one flip time (12 frames) and cannot be missed. Tone reading is exact: 8-bit rounding of levels 34 apart. Run for 7×12 + 10 frames. |
| `--asymmetry` | up settles on frame **11**, down on **83**, ±1 | A 4×3 board, tone 3 → 4 → 3. "Settled" is the first frame from which every later frame of the run is bit-identical and shows the target; with e = 0 the landed flap is at exactly π, so the picture stops the frame it lands. The flap in the air has phase (j+1)/12 on the j-th frame after the change, so the d-th flap lands on frame 12d − 1: 11 and 83. The ±1 is the float accumulation of 1/12 twelve times, which need not reach 1.0 exactly. |
| `--settle` | **0 of 144** wrong after **127** frames, then **0 of 30** frames differ | A 16×9 board, tones k/7 + δ with δ within ±0.03 (never within 0.04 of a midpoint), 0.3 s stagger, e = 0.24. The bound is 7 flips × 0.2 s + 0.3 s + the flutter's tail, read from the plugin's own curve (`bounceEnd` = 2.9 flip units → 0.38 s), plus two frames. Nearest is unambiguous against the sixteen-tap mean because the taps stop at the cell's edge. |
| `--fall` | worst **0.49 px** over 59 frames; lands on frame **59**; flutter worst **0.48 px** over 40 frames | The smallest board (4×2), three flaps (0.06, 0.53, 1.0), a one-second flip from the middle one to the white one, light 60° from above, top-left cell. Height in the top half: rows from the hinge up that are not the white next symbol (≤ 127); in the bottom half: rows from the hinge down that are white (> 127) — at that light the white back is lit ≥ 0.65 to the stop, the plate at rest 0.65, the mid-grey front ≤ 0.34. A row's centre is covered when r + 0.5 < L|cos θ|, so the count is floor( L|cos θ| + 0.5 ): half a pixel from the centre rule, and the tolerance is **1 px** with the rest for the rasteriser. θ(t) is the **harness's own** velocity-Verlet solution (step 2e-5, a fifth of Flap.cpp's RK4 step), not the plugin's table. Landing on frame 59 is the (j+1)/60 phase convention reaching 1; ±1 frame for float accumulation. The flutter is measured from the landing frame the check itself observed. |
| `--resize` | **0 of 32** wrong (picture resize), **0 of 64** wrong (regrid) | As `--flips`, with the count carried across a 640×360 ↔ 320×180 resize on frame 30 of a 7-flip run, and across 8 → 16 columns on frame 30 where every child cell's count is its parent's (t − c) mod N. |
| `--prime` | fired **0**, moved on **0** of 60 frames; the real onset fires on frame **0** of its step | Onset mode, all 64 bins at 0.5 from frame 0, picture A latched on frame 0 and B from frame 1. A fire on frame 0 counts. Then bins to 1.0: flux 64(1 − √0.5) = 18.7 against a floor of ⅛ × 64 × 0.707 = 5.7 × 2.5. |
| `--repeats` (v0.1.1) | **0** frames differ, four films, both rasters | Continuous on the drifting card (90 frames), Interval 0.25 s (90), Manual with Update Now on frames 20 and 50 (90), Onset on a swell every 40 frames (160): each filmed drawing every frame once and three times at one SetTime, compared byte for byte. The swell's root magnitude rises fast then ever more slowly for 25 frames, so its flux falls but stays over 2.5 × the floor past the 100 ms refractory: the frames a repeat re-fired on. v0.1.0's code: Onset **153 of 160** differ (152 at 320×180), the other three 0. |
| `--hostclock` (v0.1.1) | worst step **2.2 ms** off one frame (bound 5 ms); three flips land on frame **36** (forced clock 35, ±2); Interval 2 s holds its first latch on **70 of 70** frames; a small rise fires **0** | SetTime in milliseconds from 499,000,000, the unit NOT forced, the first 12 frames paced in real time with `sleep_until` so the vote measures the unit; a 4×3 board of 8 flaps. The 5 ms bound is the pacing's jitter (the reading follows the wall clock until the vote settles) with room; the switch's old error was the whole host time. Interval: flap 2 latched on frame 0, flap 6 from frame 1, watched on frames 30–99 (all inside 2 s). Onset: all bins 0.5 from frame 0, 0.53 from frame 40, far under 2.5 × the primed floor. v0.1.0's code: **499,000 s**, frame **22**, off the latch on **70 of 70**, fired **1** and moved the board on **57** frames (56 at 320×180). |
| `--glstate` (v0.1.1) | **0** states changed over **31** calls; **0** bytes differ | Before InitGL and every ProcessOpenGL: a texture on each of units 0–7, unit 5 active, a program, VAO and array buffer bound, pack and unpack alignment 8 and 2, a clear and a blend colour, additive blending with its own equations, depth test, culling and a full-frame scissor on; after, each must read back the same. 30 frames that set Text (frame 10), the Text drum (12) and 24 columns (20), so the message upload and a regrid's allocation run inside ProcessOpenGL; the picture against the same run under default state. v0.1.0's code: **269** changed (vertex array, array buffer, unpack alignment, clear colour, program, active texture, units 0–5), and under culling **every byte** off (21 % with only blending on). |
| `--construct` (v0.1.1) | **0.015 ms** (bound 1 ms); no log folder; the first line makes one through a quoted path | Its own process, so the constructor timed is the process's first; `SPLITFLAP_LOG_DIR` names a plain folder for the constructor (which must not be made) and then one whose path holds an apostrophe and double quotes for InitGL's first line (which must be, with the build line in it). A shell's fork and exec is milliseconds; the parameter table is microseconds. v0.1.0's code: **5.5 ms**, the folder made, the quoted folder never. Not in `--all`. |
| repeat film (verify.sh, v0.1.1) | **identical** hashes | 360 frames at 320×180 through `--pipe` with `--drift 2` and a cue sheet: Onset on the swell for 200 frames (an `Audio` track), Interval 0.2 s, Drum to Colours at 250, Manual at 280 with presses at 300 and 330; once against `--repeat 3`, SHA-256 of the whole stream. v0.1.0's code: **192 of 360** frames differ. |
| sweep | **23 of 23** change the picture at both rasters | Two renders per control, low and high of its real range, against a context per control (`tools/sweep.py`). |
| pipe | **27,648** bytes for three 64×36 frames; exit **1** on hang-up | 64 × 36 × 4 × 3. `head -c 1` closes the pipe under a 4.6 MB write. |

## Would this hold on another rasteriser, at another raster?

- **`--flips`, `--asymmetry`, `--resize`, `--prime`, `--settle`** read whole
  pixels at whole-pixel positions on boards whose cells divide both rasters
  exactly (320 = 8 × 40 = 4 × 80 = 16 × 20; 180 = 4 × 45 = 3 × 60 = 9 × 20;
  640×360 likewise). The tones are ≥ 34 levels apart and every static plate
  is a flat fill, so no coverage, filtering or gamma is involved. They hold
  anywhere GL draws a flat quad.
- **`--fall`** measures a fractional edge (the flap's projected height) and
  says so: 1 px, of which 0.5 is the pixel-centre rule, and the rest is the
  rasteriser's. It held at 0.49 px here, i.e. the centre rule and nothing
  else; a rasteriser that samples elsewhere in the pixel has 0.5 px in hand.
  At 320×180 L is 45 px, so the 1 px tolerance is 2.2 % of L there and 1.1 %
  at 640×360 — both far under what the negative controls move (constant
  acceleration is 30 frames early; 15 % gravity is 4 frames early).
- **The float phase.** `p` accumulates 1/60 in float; twelve steps need not
  sum to 1.0 exactly, so every landing frame carries ±1. Nothing compares `p`
  against an exact multiple.
- **Nothing relies on exact cancellation.** The settled plate is bit-identical
  because the curve's table is pinned to exactly π past the last bounce and
  the idle timer is clamped, not because two floats cancel.
- **`--repeats` and the repeat film** compare a run with itself drawn three
  times, so they hold on any rasteriser that is deterministic run to run; the
  guard is on host time, not pixels.
- **`--hostclock`** reads whole tones on flat cells, like `--flips`; its one
  timing bound (5 ms) is the machine's sleep jitter, not the GPU's. A loaded
  machine that oversleeps the paced frames by more would fail it.
- **`--glstate`** compares GL state through the API (raster-free) and the
  picture against the same run in a clean context, on the same driver.
- **The cell mean** is sixteen taps at a whole mip level; a driver's mip
  generation (box) and bilinear weights (8-bit on some GPUs) can move a cell's
  mean by a level or two on a real picture. The checks feed flat cells, where
  every tap reads the same value.

## Negative controls

Shipped in `sftest --negative`, each through a `SplitflapPlugin::Debug` flag
the harness sets on the real plugin; **9 of 9 caught** (6 of 6 in v0.1.0):

| Broken model | Check | What failed |
| --- | --- | --- |
| backward flips allowed (the shorter way round) | `--flips` | 8 of 32 cells (those more than half a drum away) |
| backward flips allowed | `--asymmetry` | the darken settled on frame 12, not 83 |
| state cleared on a picture resize (the photofinish bug) | `--resize` | 28 of 32 cells |
| detector unprimed | `--prime` | a fire on frame 0, then deaf to the real onset (the snapped floor) |
| θ″ = constant | `--fall` | 6 of 6: lands on frame 29, shape off by up to 60 px |
| gravity 15 % high, flip time not following | `--fall` | 6 of 6: lands on frame 55 |
| every draw advances, as up to v0.1.0 (v0.1.1, `noRepeatGuard`) | `--repeats` | the Onset film, 153 of 160 frames (152 at 320×180); Continuous, Interval and Manual still pass |
| the clock steps across at the unit switch, as up to v0.1.0 (v0.1.1, `stepAcross` → `Clock::debugStepAcross`) | `--hostclock` | 8 of 10 (the unit is still measured right): a 499,000 s step, three flips on frame 22, Interval off its latch on 70 of 70, a small rise fired once and moved the board on 57 frames (56 at 320×180) |
| no `HostGLState` (v0.1.1, `noStateGuard`) | `--glstate` | 4 of 4: 269 states changed over 31 calls, every byte of the picture off |

The prime negative was **missed** the first time: an unprimed detector fires on
frame 0, and frame 0 is where the board latches anyway, so nothing visible
happened. The check now counts a fire on frame 0 (it is the trap itself), and
the second half — the real onset later — catches the snapped floor.

## Mutation test

**Run on the committed tree (2026-09-24, 4514a41), two ways.** First by hand,
the brief's way: one character of the shipped GLSL, in the board shader's top
half, `float h = 0.5 * cos( theta )` became `0.6 * cos( theta )` — the flap in
the air drawn 20 % too tall while it is above the horizontal. `--fall` failed
its height comparison at both rasters (worst 14.67 px against L = 90 at
640×360, 7.60 px against 45 at 320×180); the landing and flutter assertions
held, as they should — the mutant touches neither. **`--flips` failed too**,
15 of 32 cells at each raster, every one over-counted by one or two: the
taller flap keeps the top row covered into angles where its Lambert shade has
moved the read tone a step, and each step counts as a transition. That is a
fact about the count worth having: it relies on the top row being uncovered
(u ≈ 0.3) before the shade moves a tone, which the correct height gives with
room to spare and 20 % more does not. `--asymmetry` and `--settle` were not
affected. Reverted with `git checkout -- source/Shaders.cpp`; `git diff
--stat -- source` read empty, and after the rebuild `--flips` and `--fall`
passed again.

Then `tools/mutate.sh`, which builds each mutant in its own copy of the tree
and never touches the working tree: the same height mutant (caught by
`--fall`); `( c + dir * steps ) % N + N` with the `+ N` made `- N`, a flap
index that goes negative, caught by `--flips` on every cell that wraps (6
assertions); `remaining = ( ( t - c ) % N + N ) % N` with the last `N` made
`9`, the flaps still to pass counted off the drum, caught by `--asymmetry` on
the darken at both rasters (4 assertions); and a control for the controls, a
whitespace-only edit to `Flap.cpp`, which builds and passes `--fall` as it
must. 4 of 4 behaved as expected.

---

## The traps

Ordered by how much time they cost.

**Comparing the picture against the plugin's own table proves only that a
texture can be read.** The first `--fall` used `CurveForTest()` — the table
the shader draws from — and passed to 0.49 px. Both negative controls (a
constant acceleration, gravity detuned) perturbed that same table, the picture
followed it, and the shape comparison *still passed*; only the landing-frame
assertion caught them. The harness now integrates the physics itself, with a
different method, and compares against that. The addendum's "a second copy of
the same formula" trap, met exactly as described.

**The controls' minima.** The fall check asked for a 1×1 board and got 4×2:
Columns clamps at 4 and Rows at 2, so the picture had two cells stacked and
every height read double. It looked like the shader drawing the cell twice.
Checks now use `kColumnsMin × kRowsMin` and say so.

**A shaded flap can match the plate it is over.** Lit straight on, the white
back of the flap at 100° is 0.3 + 0.7 cos(80°) = 0.42, and the mid-grey plate
under it is 0.53: the measurement read 0 rows for five frames. The check lights
the board 60° from above, where the back never drops below 0.65 and the front
never rises above 0.34, and 127 separates them at every angle.

**Trilinear at the cell's level bleeds the neighbours in.** One `textureLod`
at log2(cell) blends a texel wider than the cell across its boundary. The
motor samples sixteen taps at a whole level whose texel is at most an eighth
of the cell, at ±1/8 and ±3/8: a tap's bilinear footprint reaches the edge and
stops.

**Zero stagger must not restart the flutter.** Setting `a = Stagger × hash`
on a new target wrote 0 over the idle timer, so the flap that had just landed
bounced again when the next target arrived. A zero wait leaves `a` alone.

**Bounce, Light Angle and Drum Order read as dead** in the first sweep, all
correctly: Bounce moves a flap a twentieth of a pixel one frame after landing
on the default board; the plate at rest is lit by cos(angle), which is even,
so the slider's two ends draw the same picture; Drum Order changes only the
path round the drum, and every order settles on the same tone. Each has a
context in `sweep.py` (big cells five frames after a landing; straight on
against 60°; mid-run).

**Two 64-bit facts about the pipe.** With no stdin, the first version wrote
one frame and stopped, because the second read returned 0 and the loop took
that for a source running out; a source that was never there films the card
for `--frames`. And `head -c 1` must see the harness exit 1: SIGPIPE ignored,
write() fails, the loop says so.

**zsh's `=word` expansion.** `echo ====` fails in zsh with "==== not found";
verify.sh is bash for a different reason (PIPESTATUS) and does not hit it.

Inherited from the fleet and honoured without incident: the OBJECT library;
`SetTextParameter` returning success for the About block; the 0..1 clamp on
STANDARD defaults (the counts are `FF_TYPE_INTEGER`); an option's range
reading back 0..1; `StoatworksAboutParams.h` after the SDK; the viewport
captured before the passes; every `Ensure()` before anything binds a texture;
integer hashing; the reserved GLSL words; the synthetic clock (and from
v0.1.1, `--hostclock` for the one check that must not force the unit); the
shader never seeing an absolute time.

### Resolume's habits, found for v0.1.1

Each was a real defect, and each has a check that fails on v0.1.0's code.

**The motor does nothing at a zero frame delta, so repeat draws look harmless
in any Continuous, Interval or Manual check.** Resolume draws each instant two
or more times at one SetTime (preview, output, thumbnails). The motor at
dt = 0 is the identity, so those three films drawn three times matched on the
old code. The onset detector was not: a repeat compared the spectrum with
itself, a flux of 0, and that 0 became the next real frame's "last flux", so
every frame counted as rising and a swell's falling tail, still over the floor,
fired again after the 100 ms refractory. **Only Onset with a falling-flux tail
catches it**, which is why `--repeats` and verify.sh's film carry a swell. The
fix is the fleet's guard at the top of ProcessOpenGL: a draw whose host time
moved by under `kRepeatSeconds` (0.0005 s; in raw host units until the unit is
decided, since a repeat restates the time exactly) is a repeat for up to
`kMaxRepeats` (8) in a row, and it draws the board from the state it has and
steps nothing: not the clock, the detector, the update decision or the motor.
More than 8 in a row is a stopped clock, and every call counts again.

**The unit switch was a step across two clocks.** Every check before v0.1.1
forced the unit, so none met the vote. Under Resolume the clock runs on the
wall clock (a fraction of a second) until four frames agree, then read raw it
jumped to Resolume's ~499,000 s: the 0.25 s delta clamp moved every cell a
quarter of a second of flips at once, Interval took it as its tick, and the
onset floor, which follows the flux by the frame's delta, snapped to that one
frame's flux so a quiet rise fired. **On the switch frame `Clock` now carries on
from its last reading by that frame's own host step, and keeps that offset**
(pattern's fix). `--hostclock` paces its first 12 frames in real time, or the
vote never sees a wall clock that agrees with the host's.

**The screen quad is culled under GL_BACK culling.** A host that left
`GL_CULL_FACE` on got no board at all: every byte off in `--glstate`. Blending
left on blended the clip into the copy and the state into itself (21 % of
bytes). `HostGLState` turns blend, depth test, culling and scissor off for the
passes and puts the host's settings back.

**Five interleaved scoped bindings leave units 1 to 3 bound.** Each
`ScopedSamplerActivation` sets unit 0 on exit, so interleaved with
`Scoped2DTextureBinding` pairs the unwind goes wrong past two units: the motor
pass left units 1 and 2 on the copy and the drum, the board pass units 1 to 3
on the drum, the curve and the font. The uploads also left
`GL_UNPACK_ALIGNMENT` at 1, a buffer allocation left PassBuffer's clear colour
set, and program, VAO, array buffer and active unit went to 0. `HostGLState`
(`GLState.h`, eight units) saves all of it in InitGL and ProcessOpenGL and puts
it back on every return; `--glstate` dirties all of it first.

**The constructor ran a shell.** `diag::init` ran `mkdir -p '<folder>'` through
`std::system`: 5.5 ms, which a host times (Arena 7.29 deletes the SDK's
prototype mid-instantiateGL behind a slow constructor), and a quote in the path
ended the shell's quoting, so no folder and no log. `diag::init` now only sets
a flag; the first line logged (InitGL's) makes the folder with mkdir(2) on each
prefix and writes the build line. The preset installer's logger (`presetLog`)
calls `diag::init` itself, since it logs from the constructor. `--construct`
must time the process's FIRST constructor, so it runs alone and is not in
`--all`.

**Bounce re-solved the curve on the GL thread.** Every Bounce change ran the
whole RK4 solve: 2.7–7.5 ms on arm64, 3.8–11.8 ms on x86_64. The fall to the
first impact does not depend on Bounce, so it is solved once and cached under a
mutex; the tables are bit-identical over 1,803 solves on both. Bounce moving
every frame at 1080p went from 9.1–9.4 to 5.9–6.2 ms an instant (the bench's
third 1080p line; 5.7 in verify.sh's run). The flutter is still integrated on
every change (open question 6).

---

## Decisions taken without asking

**The state is grid-sized, not picture-sized.** The spec says "reallocated on
resize without losing the flap index". A texel per cell has no reason to
follow the picture's size at all, so a picture resize never touches it, and
the resize trap moves to the grid: a Columns or Rows change writes a buffer of
the new size while reading the old one, and each new cell takes the old cell
at the same place on the board. `--resize` checks both.

**An initial latch on frame one in every Update mode.** A board in Onset or
Manual mode would otherwise be blank until the first onset or press, which on
a layer reads as broken. The first frame latches whatever is under it; the
mode decides every refresh after. `--prime` therefore counts flips from frame
one, and a detector that fires on frame 0 is still caught by the floor it
snaps.

**Fit is a control the spec did not list.** With Columns, Rows and Cell Aspect
all free the board rarely matches the frame; on by default the cells stretch
to fill it, and off the board is centred with a transparent surround (so it
composites over the layers below). The letterbox is transparent, not black,
for the same reason.

**Text: the message is the target where the clip is bright.** Each cell shows
its character of the message when its mean luma is ≥ 0.25, else the blank; the
drum is a fixed alphabet of 45 (blank first), so a letter is a run of flips
from the blank and back. `Flaps` is ignored in Text mode. The threshold is a
constant; a control for it was left out of 0.1.0.

**Drum Order keeps the Text blank at flap 0** and orders the rest, so
Shuffled still clears to blank in one direction.

**Module Width shares the stagger, not the phase.** Cells in a module take
the same start delay, so a row of them on one drive starts together; cells
whose targets differ still land at different times. Sharing the shaft's phase
between cells would need each fragment to read its neighbours; not for 0.1.0.

**Stagger is a start delay, not a phase offset.** The spec's settle bound
("max flips × Flip Time + stagger") reads as a delay; a phase offset on a
continuously running shaft would wrap at one flip time.

**Perspective is a widening of the free edge**, 1 + 0.10 sin θ at the edge
tapering to the hinge, drawn as a trapezoid. The projected height stays
orthographic (L|cos θ|), which is what keeps `--fall` invertible: a true
perspective height L cos θ / (1 − ρ sin θ) is not monotone near the top.

**The Lambert light is in the vertical plane only** (elevation ±60°). The
plate at rest is lit by cos(angle); the front face of a falling flap by
cos(θ + angle), the back by −cos(θ + angle); ambient 0.30.

**The cell mean is the mip pyramid**, not a reduce pass: sixteen taps at a
whole level per cell in the motor pass, 5,184 cells at most.

**Release at three degrees from rest.** At exactly vertical an inverted
pendulum never falls; the log-slow departure from three degrees is the
hesitation a real flap shows, and it puts the top row's reveal at u ≈ 0.3,
which is what makes the flip count readable off the picture. The
dimensionless fall time is 5.03.

**The flutter ends at half a degree.** Impacts reverse the velocity times e
until a rebound would rise less than 0.5°; the table is then exactly π, so a
settled board is bit-identical. Bounce maps to e = 0..0.6: at 0.6 the first
rebound reaches 72°.

**Onset is one detector over all 64 bins.** Root magnitude, flux, a
one-second floor seeded at an eighth of the level on frame one, fire on a
rising frame above 2.5 × floor (and 0.02), 100 ms refractory. No bin is mapped
to a frequency. The constants were set on synthetic spectra.

**Interval ticks from the mode's start, and a stall longer than the interval
gives one update, not a burst.**

**The frame delta is clamped to 0.25 s**, so a scrub or a sleep advances the
board by a quarter second rather than the whole drum.

**A repeat draws, it does not skip (v0.1.1).** A repeat still runs the board
pass from the state it has, so every draw Resolume asks for gets a picture;
only the stepping is skipped. The guard's numbers are the fleet's (0.5 ms, 8 in
a row), not tuned here.

**The Bounce cache stops at bit-identical (v0.1.1).** A coarser flutter step
would bring a Bounce change under 1 ms, but the table would no longer match
v0.1.0's bit for bit, and the opaque films would no longer hash the same; left
as open question 6.

**Five presets, all Arena-only (v0.1.1).** There is no Preset control to mirror,
so `presets/arena.json` is written by hand; see *Arena-native presets*.

---

## What is genuinely verified, and what is assumed

**Verified, by measurement on this machine (M4 Max, macOS 26.4), `tools/verify.sh` green:**
everything in the table above, at both rasters; all six negative controls
caught (nine from v0.1.1, below); the mutation test; 23 of 23 controls alive at both rasters; the pipe's
byte count and hang-up status; the four shaders through glslc; the bundle
universal, exporting `plugMain`, ad-hoc signed, probed under oxbow as
SW Splitflap / SF01 / effect and rendering frames there; the render cost
(README).

**Looked at, not measured:** ten of Resolume's bundled demo clips through the
defaults (`tools/clips.sh`): every one reads as its picture, the churn shows
as split cells, none floods to a single tone.

**Added for v0.1.1 (2026-11-29, same machine):** `tools/verify.sh` ended "all
checks passed" against a fresh universal build, its oxbow step and its "Arena
presets" step included. Old code against new:

- **`--repeats`**, Onset: 153 of 160 frames differ (152 at 320×180) → **0**.
  Continuous, Interval and Manual passed on the old code too (the trap).
- **`--hostclock`**: worst step 499,000 s → **2.2 ms** (real-time pacing
  jitter); three flips on frame 22 (should be 35) → **36**; Interval 2 s off its
  first latch on 70 of 70 frames → **0**; a small rise after the switch fired 1
  and moved the board on 57 frames → **0 and 0**.
- **`--glstate`**: 269 states left changed over 31 calls, every byte off under
  culling (21 % with only blending) → **0**.
- **`--construct`**: 5.5 ms, folder made, the quoted folder never made →
  **0.015 ms**, no disk, folder and log made later.
- **verify's repeat film**: 192 of 360 frames differ → **identical**.
- **Negative controls**: 9 of 9 caught (6 of 6 before).
- **An opaque clip draws the same bytes as v0.1.0**: three 720-frame films
  hashed identically. Bounce's table bit-identical over 1,803 solves on arm64
  and x86_64.
- **Bench, three new lines at 1080p on the 96×54 board** (verify.sh's run): one
  draw an instant 1.50 ms, three draws 1.81 ms, Bounce moving every frame
  5.67 ms (5.9–6.2 in the fix's runs; 9.1–9.4 on the old code).
- **Arena presets**: verify.sh's step, `arena_presets.py build . --check`: the
  compiled-in XML is what `presets/arena.json` says.
- **In Arena 7.29 on macOS**, through its REST API: the plugin loaded, all five
  presets are listed and each recalls exactly (`arena_presets.py check`), and
  each was drawn there as a still on a test picture (`arena_presets.py shots`).
  None was checked moving.

**Assumed, or not yet done:**

- **In Resolume on macOS, only driven through REST.** v0.1.1's presets were
  checked in Arena 7.29 (above); the repeat guard, the clock switch,
  `HostGLState` and the quiet constructor are proven by the harness against
  what Arena does, not watched in Arena. **Whether Resolume ever leaves
  blending or culling on is not verified**; `HostGLState` covers it either
  way. On Windows the Arena gate has run v0.1.0 (below): the Text parameter,
  the four groups and the RGB triple all present as declared, 30 controls in
  all with the About block.
- **Windows, v0.1.1**: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 5 presets exactly; the gate passed 9 checks and failed none (2 skipped).
- **Windows, v0.1.0 in Resolume Arena 7.27.1** (win-lab, Mesa llvmpipe, no GPU, 2026-09-24): the v0.1.0 candidate DLL loads from Extra Effects, registers as `SW Splitflap` / `SF01` / effect, all 30 host controls match the declaration in name, order, type, range and default, it renders and Arena's log stays clean: 9 of the fleet gate's 9 checks, with 15 controls moving the picture (Cell Aspect under Fit off, Palette under the Colours drum). Seven controls read inert on the gate's still carrier by design: Flip Time, Stagger, Module Width, Update, Interval, Bounce and Drum Order act only while cells are moving or settle to the same tone, and the harness measures each of them; Audio was skipped for want of a sound device. Software rendering says nothing about a GPU or about speed.
- **No real audio.** The detector's thresholds are from synthetic spectra; the
  bins' magnitude law is unmeasured and the detector deliberately assumes
  nothing about it.
- **This Mac's GPU, and GitHub's macOS runner** (the checks and the sweep pass
  there on software GL).
- **Alpha, unchanged in v0.1.1:** the board is opaque by design, the Fit-off
  surround is transparent, Mix blends premultiplied, and a keyed clip reads as
  the clip over black.
- No Preset control (the five presets are Arena-only), no OpenFX port. There is
  a user guide (`docs/USER-GUIDE.md`) and a browser demo (`demo/`).

## What the release survey and film found (2026-09-24)

Every bundled Resolume demo clip went through the defaults, the Colours drum
and the Text drum (one still each), and the release video was rendered through
`sftest --pipe` from a cue sheet in stoatworks-backend
(`video/projects/splitflap/render.py`). Three facts came out of it, two of
them about the plugin:

- **The Text threshold was too high for real footage.** At the shipped 0.5, a
  per-cell measurement of every clip's mean luma at the latch frame found no
  clip lighting more than 18 of 120 cells of a 20x6 board: a cell's mean is
  low even where a bright object sits on black. Lowered to 0.25 before the
  tag, where the brightest clip lights 92 and the dark clips stay blank. The
  harness does not measure the threshold; the survey script is in the
  release's scratch and the numbers are in the commit message (4c3a873).
- **A palette with no dark stop floods a dark clip with its first swatch.**
  Rainbow and Candy are all saturated stops, every one equally far from black,
  so the nearest-swatch search resolves a dark cell to the first. Not a bug:
  the guide names the palettes with a dark stop. The film's first fall beat
  used Rainbow on a dark clip and came out solid red.
- **A re-print or a regrid keeps the flap indices**, by design (the state is
  indices), so switching Drum from a 12-flap Tones drum to the 45-flap Text
  drum mid-run shows the letters printed on those indices and each cell goes
  on to its old target's index until the next update. A 45-flap drum needs up
  to 3.6 s to arrive at 80 ms a flap; the film's Text beat holds Manual for
  six seconds so the message settles. Interval ticks from the moment the mode
  is chosen, so the film presses Update Now at the switch.

## Open questions

1. **Shared shaft phase within a module.** Cells on one drive should flip in
   lockstep, not merely start together; that needs a per-module phase, i.e. a
   fragment reading its module's first cell or a second small pass.
2. **The Text threshold** (0.25 luma; 0.5 until the release survey) is a constant. A control, or the clip's
   luma driving which *character* of a per-cell drum shows, are both plausible.
3. **A reduce pass for the cell mean** would make the target independent of
   the driver's mip generation; the pyramid was chosen for cost.
4. **The onset constants** want a session with programme material through
   Resolume's FFT.
5. **Cost at 4K on the largest board** is a third of a frame. The board shader
   fetches the state texel and the drum per pixel and branches per half; a
   coarser pass per cell for the static halves would cut most of it.
6. **A Bounce change still integrates the flutter** (3–5 ms on the GL thread,
   v0.1.1). A coarser step would bring it under 1 ms, but the table would no
   longer be bit-identical to v0.1.0's.

## Arena-native presets (v0.1.1)

Five presets in Resolume's own preset menu, written by the fleet kit
(`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`). Ledger keyed
`SF01` (`arena_presets_embed(splitflap_core … SF01)`).

- **Departures Board**: 16 × 9 on the Text drum, Module Width 4, amber flaps
  (1, 0.75, 0.25), Gap 10 %, Split Line 5 %, 60 ms a flap, 0.3 s stagger.
- **Airport Colours**: the defaults on the Colours drum, Airport palette, 12
  flaps.
- **Slow Churn**: 48 × 27, 24 tones Shuffled, 0.25 s a flap, 0.5 s stagger,
  Light Angle +30°, Bounce 0.75 (e = 0.45).
- **Fine Mosaic**: 96 × 54, 8 white tones, 40 ms a flap, 50 ms stagger, Gap 2 %,
  no split line, straight on, no bounce.
- **Night Board**: 32 × 18, 16 tones Light to Dark, ice-blue (0.55, 0.85, 1.0),
  Module Width 8, 0.12 s a flap, 0.4 s stagger, Light Angle −20°, Bounce 1
  (e = 0.6).

- **There is no Preset control, so every preset is Arena-only and
  `presets/arena.json` is written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake` compiles that
  in, so commit both: the build needs nothing but CMake. verify.sh's "Arena
  presets" step runs the kit's `build . --check` and fails if the XML is stale;
  it is skipped loudly when the kit is missing (`ARENA_PRESETS_KIT` overrides
  the path).
- **Choices are written by option NAME** ("Text", "Airport", "Shuffled",
  "Light to Dark"), looked up in `presets/arena-schema.json`'s stored values,
  never by position.
- **`keep` (no preset touches them):** Fit and Cell Aspect (framing), Update
  and Interval (when the board reads the clip is a show decision), Audio
  (routing), Mix and Arena's Opacity. **Text** (the operator's message) is not
  among the harvested controls in `arena-schema.json`, so no preset can carry
  it either. The About block is text and buttons: never carried.
- **`leave`, per preset:** a control the preset doesn't use stays as the user
  had it: Palette everywhere but Airport Colours, Flaps on the Text drum
  (Departures Board), Flap Colour on the Colours drum (Airport Colours).
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads
  the control list into `presets/arena-schema.json` (redo it when a control
  changes); `check` and `shots` need Arena restarted on the new build, because
  it reads the preset folder once, at startup.
- **The install:** the constructor calls `installBundled` once per process,
  only inside Arena or Avenue. It replaces only a preset it wrote and the user
  hasn't edited, and never deletes one, so a renamed or dropped preset stays on
  users' disks: keep the names stable. `STOATWORKS_ARENA_PRESETS=off` stops it.
  `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by
  the kit's `sync.sh`: fix the master, never here.
- In Arena 7.29 on macOS all five were listed, recalled exactly and drawn as
  stills, never watched moving.

---

## The browser demo

`demo/` is the page at splitflap-demo.stoatworks-labs.com, built on the fleet's
demo kit (`demo/vendor/`, vendored by stoatworks-backend's
`resolume-demo/sync.sh`; never edit it). Two halves, not equally faithful:

- **The shaders are the plugin's.** `demo/plugin.js` carries all four GLSL
  programs of `Shaders.cpp` verbatim (two backticks in a comment escaped) and
  the glyph table of `Font.cpp`, both written by `demo/tools/splice_shaders.py`.
  `demo/tools/check_shaders.py` compares them character for character and
  `tools/verify.sh` runs it. Change a shader: run the splice, never edit the
  JS copy. The motor runs on an RGBA32F ping-pong sized to the grid, as here,
  so the regrid and the state across a picture resize are the plugin's own
  arithmetic; the page needs EXT_color_buffer_float and says so if it is
  missing.
- **The CPU half is a port.** `Flap.cpp` (RK4 in double, sampled to the
  2048-entry table), `Drum.cpp` (tones, the six palettes, the 45-character
  alphabet, the three orders, the message), `Font.cpp`'s texture, `Onset.cpp`,
  `Controls.cpp`, and `ProcessOpenGL`'s clock clamp (0.25 s), update decision
  (Interval ticking from the mode's start, a stall giving one update), board
  geometry and state ping-pong are rewritten in JavaScript. Nothing checks a
  port but a reader; `sftest` checks the C++ and has never heard of this page.
  The clock's unit is declared as seconds, as `sftest` declares it; the vote
  never runs.
- **What the page cannot do, and says.** No audio reaches it: the Audio buffer
  is absent, the detector is handed silence, Onset mode latches frame one and
  never fires again. Update Now (an event) is a button pressed for one frame.
  Columns, Rows, Flaps and Module Width (`FF_TYPE_INTEGER`) are dropdowns of
  every value. On the first frame the plugin binds the buffer it is writing as
  PrevState too; WebGL refuses that, so the page binds a 1 × 1 texel instead
  (the shader never reads it: OldGrid is zero). MaxUV is (1, 1). The About
  block is absent. The banner and the disclosure at the foot say all of it.
- **v0.1.1 needed nothing here.** No shader changed and the solver's output is
  bit-identical, so the splice and `check_shaders.py` are unchanged. The repeat
  guard and the clock switch are not ported: the page declares seconds and
  draws each frame once, so neither can arise. `HostGLState`, the quiet
  constructor and the Arena presets are Resolume's business, not the page's.
- The Worker is a **route** (`wrangler.toml`) behind a proxied `AAAA 100::`
  record (id `74e141745a5824fd0196d8f99d2e7d6c`) made through the API on
  2026-09-24, because stoatworks-labs.com is at Cloudflare's limit of 100
  Workers custom domains. Delete the record and the page goes dark on a green
  deploy. `deploy.yml` redeploys on every push to main; the live `<head>`
  check must say "serving this build".
