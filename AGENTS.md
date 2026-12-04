# AGENTS.md: Zoetrope

The why. `CLAUDE.md` has the commands; `README.md` the claims and the numbers.

Public at github.com/stoatworks-labs/zoetrope, released at **v0.1.0** on 2026-10-15.
**v0.1.1** adds Arena-native presets (six, *Arena-native presets* below) and the fixes under
"Resolume's habits, found for v0.1.1" in the traps. On macOS Resolume has only driven it
through Arena 7.29's REST API (the presets); v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).

## The idea

The spec (`~/Projects/resolume/specs/SPEC-zoetrope.md`, 2026-10-15) asked for "the clip's
frames printed on the cards of a spinning disc, seen only in the light of a strobe that
fires on the music". So the plugin is the whole apparatus, with nothing animated:

1. **The disc** (`Disc.cpp`). N cards at radius R, station k at room angle θ + k·2π/N,
   angles clockwise from twelve o'clock. The drive turns θ: a motor at a constant ω (Sync's,
   `Slip · (2π/N) / T_flash` from the host's tempo, or RPM's), or a hand that pushes it and
   a bearing that slows it, `dω/dt = −kω − c`, solved in closed form, never integrated.
2. **The print head** (`Disc::Crossings`). Card k passes the head when `θ(t) + k·pitch = h`
   (mod 2π). The crossings in a frame are the integers between `(θ − h)/pitch` at its two
   ends; each one's moment is solved by bisection on the closed form. A card that crosses
   during a host frame is printed with that frame of the clip (`Cards.cpp`, one layer of a
   texture array per station, linear light).
3. **The strobe** (`Strobe.cpp`). Flashes are rectangles Flash long with a fixed energy,
   placed at the beat (interpolated inside the frame from the bar phase), at Rate's own
   phase, or for an onset or a press of Fire to end at the frame's time.
4. **The camera** (`Strobe::Exposure`). The window `[t_n − S, t_n]`, `S = Shutter × T`.
   What it catches is a list of light segments: the room light over the whole window,
   weight `RoomLight · S / T`, and each flash's overlap `[a, b]` with it, weight
   `Strobe · (b − a) / Flash`. All solved in closed form on the CPU.
5. **The picture** (`kSceneFragment`). Per pixel: its angle (`clockAngle`), then for each
   light segment a power-of-two set of time taps at `(j + ½) / n` of the segment, n the
   smallest that gives a tap per pixel of the arc at this radius (up to 64), each the card
   under the pixel at the disc's angle then (the angle from a 17-entry table across the
   window, relative to a reference), averaged, times the weight, summed.
6. **The eye** (optional). Persistence is an exponential of the camera's pictures
   (`exp(−T / τ)`), in linear light, in a ping-ponged buffer.

The **Drum** view (`kDrumFragment`) is the same cards and drive inside a drum: for each
pixel a ray from an eye three radii off the axis meets the near wall and the far wall
(closed form); the slits that pass the near point during the exposure are solved from the
angle table (and its inverse, `fractionAt`); the far wall is averaged over each slit's
open turn with 16 taps; the camera is opened by the slits' duty cycle.

Neighbours: readout (a strobe against a rolling shutter), afterglow (a frame queue), gauge
(frames on a strip), photofinish (a slit). None samples motion with a strobe or turns the
clip into a rotating delay line.

## Decisions taken without asking (the brief says decide and write it down)

- **Name and id** are the spec's: `SW Zoetrope`, `ZT01`, `com.stoatworks.ffgl.zoetrope`,
  harness `zttest`. `ZT01` was free across `~/Projects/resolume` and `~/dev`.
- **Cards face outward.** A card's up is along its radius, so the figure at six o'clock is
  upside down. A rigid disc can't keep them upright; that's a carousel, and a different
  plugin.
- **A card is a print on card stock.** The print is the clip's shape, with a margin of 6%
  of its height all round in white stock (albedo 0.5, linear). A card not yet printed is
  bare stock, so a fresh disc (or a change of Stations, which is a new disc) starts as a
  ring of white cards and fills in as it turns: the printing is visible, as the spec wanted.
  The disc is near black (0.006), the print head a grey block (0.32) just off the rim.
  From v0.1.1 a keyed clip lands on the stock too: the host's premultiplied texel is
  un-premultiplied and laid over the stock, `α · print + (1 − α) · stock` in linear light,
  so a transparent area prints nothing and the bare stock shows, as in the margin
  (`kStock` moved into `kCommon` so the print pass has it). Opaque prints are bit-identical.
- **Print at frame resolution.** A card crossing the head during a host frame gets that
  frame of the clip, tagged with the crossing's exact moment. The clip has no picture
  between frames; afterglow's ring would let the print take the frame before, which is no
  better, so it doesn't.
- **The default shutter is 360°.** At 120 BPM and 60 fps every beat falls on a frame
  boundary, and a flash starts on its beat; through a 180° shutter (open for the second half
  of each frame) every single beat flash fell between two exposures and the defaults showed
  nothing at all. A real camera can do this to you, which is why Shutter is there, but not
  out of the box.
- **Onsets and presses end on their frame.** They carry no moment of their own, so their
  flash is placed to end at the frame's time, which every shutter at least as long as the
  flash catches, and never to start before the frame did (see the traps).
- **Sync's flash period** is the trigger's subdivision of the host's beat, 1 / Rate for
  Rate, and one beat for Onset and Fire Only, which have no period.
- **Pushes** (Hand) come on every flash of a beat-type trigger, every onset and every press
  of Fire, and on the host's beat with Trigger Rate (a 200 Hz strobe pushing the disc 200
  times a second would only be a motor).
- **One Friction control** sets the viscous rate k, 0.05 to 4 per second, with the Coulomb
  part at `c = 0.25 k` rad/s², so the dry friction takes over below about 2.4 RPM and the
  disc stops in a finite time instead of slowing for ever.
- **Ranges.** Slip 0–2 linear (1 locked, 2 skips a card); RPM 0–600; Rate 0.25–200 Hz;
  Flash 10 µs to 20 ms; Push 1–120 RPM; Strobe 0–2; Radius 0.15–1 of half the shorter side;
  Card Size 0.2–1 of the widest card that can't touch a neighbour,
  `h_p = 2Rt / (a + 2m + (1 + 2m)t)`, `t = tan(π/N)`.
- **The room light is normalised to the frame**, the flashes to themselves: a shorter
  shutter dims the room light as a real exposure does, and a flash caught whole is the same
  however long the shutter.
- **At most eight flashes per exposure**; more are dropped and counted (200 Hz at 30 fps
  through 360° is seven).
- **Taps**: up to 64 per segment, one per pixel of arc; past 64 px of arc a per-pixel
  offset (a PCG hash) turns the leftover stepping into grain rather than copies.
- **Persistence restarts** from the current picture when its buffers reallocate (a
  resize): it's 200 ms of afterimage at most, and starting from black would flash.
- **The cards' layers** are sized from the print's width on screen on a half-octave ladder
  (8 to 2048 texels), so a dragged Radius reallocates a few times rather than every frame;
  the depth only grows. Each reallocation draws every print across, resampled.
- **No trig in the GLSL**, the fleet's rule since radar: `clockAngle` is an arctangent by
  a 30° reduction and its series (2.5e-9 worst against `atan` in double), `sinSeries` and
  `cosSeries` are Taylor series in Horner form for |x| ≤ π/4 (5e-13).
- **The drum's geometry** is fixed: the eye three radii from the axis, so the squeeze at
  the middle is (3 + 1) / 6 = ⅔; slits a sixteenth of a station; the camera opened by 16;
  the strip of cards on the far wall as tall as the slit band's view of it (the band is
  (d − 1)/(d + 1) of the strip's height); the drum twice the band's height. Cards sit at
  `k·pitch` and slits at `k·pitch + π`, so a slit in front shows a card's centre straight
  ahead. Radius sets the drum's apparent width (0.62 W × Radius), so a big Radius crops its
  sides and fills the frame with figures. The print head is behind the drum and isn't drawn.
- **The drum's light is steady**: the Strobe level as a lamp, plus the room light. Flash does
  nothing there; Trigger still sets Sync's speed and the hand's pushes.
- **No Accent.** schlieren's analyser can give an onset's level; the flash's energy could
  follow it. Left out to keep near 25 controls (23 now).
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` started as **provisional hand copies** adapted
  from schlieren's, with `guide = ""` (no guide button). Since registration (2026-10-15)
  they are generated by stoatworks-backend's sync-about.py and sync-attributions.py: edit
  them there.
- **The workflows** (`ci.yml`, `release.yml`) are written for the public
  `stoatworks-labs/zoetrope`, which it now is: v0.1.0 was released from it.

## The traps actually hit

Ordered by how much they cost.

**A ring the frame cuts is not N-fold symmetric.** The angle instrument (the phase of the
ring's N-th angular harmonic) read held angles 1e-3 rad off, as a perfect sin(Nθ) and the
same at both rasters, which looked like a model error and was nothing of the sort. The test
disc was large enough that the cards at twelve and six o'clock ran off the frame, and the
cut-off ring has an N-th harmonic of its own. The checks' disc is now small enough that no
card leaves the frame at four stations.

**The angle instrument's error is not smooth.** Calibrated on twelve held angles it read to
7e-6 rad; the drift check then found single readings 6e-5 off. Where the cards' edges come
within a degree or so of a pixel row, every row an edge crosses samples its antialiased
ramp at the same phase, and their small first-moment errors add up instead of averaging out
(exactly zero at perfect alignment, by symmetry, then a spike either side). Dense
calibration (140 angles) found 9e-5; twelve had missed it. So `--drift` and `--hand` no
longer trust the instrument's worst case: each reading is corrected by the instrument's
reading of a **held twin** (a second plugin instance, white cards, disc held by a hook) at
the predicted angle, which cancels the grid's error wherever it is. The corrected errors are
3e-8 rad and 1.2e-7 rad, against 9e-5 uncorrected.

**Beat flashes fell between exposures.** See the 360° default above. Found by looking at
the first render, which was black.

**A press's long flash lost light.** A Fire flash placed to end on its frame started before
the frame did when Flash was longer than a frame: that part of it belonged to an exposure
already shown, and was simply gone. `--energy` at 20 ms (on a 16.7 ms frame) found it. A
flash now starts no earlier than its frame, and runs on into the next.

**A negative control clamped into silence.** The smear's first wrong model doubled a flash's
spread of angles; the flash ended on the window's end, the doubling was clamped there, and
the "wrong" model was the right one. `--negative` reported the smear check unfalsifiable.
It now halves the spread (dice's lesson again: a negative control can pass vacuously).

**A mutant the checks couldn't see.** The disc turning backwards inside an exposure
(`a + turned` for `a − turned`) passed `--drift` (its flashes sit at the window's start,
where the turn is nothing) and the smear's length (a backwards smear is as long). The
smear check now also holds the ramp's middle to the disc's angle at the flash's middle.

**Music that starts is an onset.** The audio check's printed rig heard silence while its
cards were printed, then the music: a rise from nothing, an onset, correctly. The hi-hat bed
now plays from the first frame. (A random hi-hat level every frame, as the sweep uses, fires
onsets at Threshold 0.4: the check uses a steady one, as schlieren's does.)

**Apple's GPU truncates a half-float store.** `--afterimage` found the eye seeing 0.998
of a flash over 91 frames on this GPU and 1.00000 on the software renderer: each store of
the RGBA16F afterimage loses up to a ULP the same way, and an exponential sums that bias
up. The tolerance carries it (`keep · ulp / (1 − keep)`).

**A copied line is a second mutation target.** The drum's `wallAt` started as a copy of
the disc's `cardAt`, card-dealing line and all, and `mutate.sh` refused the mutant whose
target it duplicated ("found 2 times"): a refusal, not a pass, which is what it's for. The
drum's line now says the same thing in another order.

**The drum's far angle wraps at the far point.** The harness's own geometry measured the
far wall's angle in [0, 2π), which jumps at x = 0, and bisection on it found nonsense to
the left of the middle. Wrapped to ±π.

**Apple's driver and texture 0.** A sampler left on texture 0 (the afterimage, when there
is none) is "unloadable", said once per process. The clip stands in (gauge's trap).

**Inherited from the fleet, and all still true here.** `ScopedFBOBinding` doesn't restore
the viewport (`HostGLState` captures the host's first); every `ffglex::Scoped*` clears to 0
on exit, so the cards and the afterimage are allocated before anything is bound, and
`HostGLState` puts the host's bindings back after them; `FFGLFBO::Release()` leaks the
colour texture (`PassBuffer::Destroy`); `SetParamInfo` clamps a STANDARD default into 0..1
(Stations is an INTEGER, exempt); the core is an OBJECT library; `SetTextParameter` must
return `FF_SUCCESS` for the About block; the harness declares its clock unit and drives a
synthetic 60 fps clock and beat (except `--clock`, which undoes the declaration with
`SetClockScaleForTest( 0 )`, sends milliseconds and paces the vote's wall clock with
`SetWallClockForTest`); an option reads back 0..1 whatever its count; Resolume's clock
overflows a float, so the disc's angle is reduced in double and nothing absolute reaches the
GPU; the onset detector is primed on its first frame, and from v0.1.1 a frame of no length
moves nothing in it; the clip is premultiplied, the output alpha is decided (`--alpha`) and
from v0.1.1 a keyed print is un-premultiplied onto the stock (`--keyed`); `mutate.sh`'s
summary `grep` is wrapped `{ … || true; }` for pipefail (schlieren's fix).

### Resolume's habits, found for v0.1.1

Each was a real defect, and each has a check that fails on v0.1.0's code (figures from
running it there).

**Resolume draws each instant more than once**: its preview, its output and its
thumbnails, with SetTime the same each time. v0.1.0 took every draw as a frame of no length:
dt 0 gave it an exposure of a disc standing still, the afterimage folded once per draw (so
Persistence faded faster with more previews open), and the onset detector's one-poles took
a whole release (below). `--instant` found 85 to 89 of 90 frames drawn differently in six
looks at both rasters. **The fleet's repeat guard, `RepeatDraw()`, runs before
`UpdateClock`**: a host-time step under `kRepeatSeconds` (0.0005, in the host's raw unit
until the vote has settled it; a repeat is exactly 0 in either) is a repeat, for up to
`kMaxRepeats` (8) in a row, and more is a stopped host clock, every draw counting again. A
repeat moves no clock, vote, audio, strobe, disc or print, is exposed with the last frame's
length (`lastDt`), and a press of Fire waits in `firePresses` for the next real frame. A
change of Stations is a new disc even on a repeat: the cards it draws with must be the new
disc's.

**With Persistence on, a repeat must re-fold the instant, not show the afterimage.** The
obvious repeat draws the afterimage it already has. But then a control moved between two
draws of one instant (a fader; the demo's redraw while paused) is lost for the rest of the
instant's draws, up to 8, and the afterimage carries the difference on: that build failed
`--instant`'s moved-control case on 15 of 60 frames, from frame 45, where Room Light moved.
A frame folds its exposure into the other buffer and makes it current; a repeat folds the
same exposure again into the same (current) buffer from the buffer before it, untouched
since. `seenFresh` remembers when the frame's fold kept nothing (a stale afterimage: after a
resize, or Persistence just turned on), so its repeats keep nothing either.

**The frame the vote settled on took no time.** v0.1.0 set `settledJump` and dropped
`lastNow`, so dt was 0 across the jump from the wall to the host's clock (an hour in, in a
show): the disc stood still for a frame, a Sync disc lost that frame's turn against the
beat for good, and a flash due in it never fired. `--clock` (milliseconds from an hour in,
the wall paced at 60 fps): the 30 RPM motor's settling frame 0.052 rad short, 19 of 20
flashes at 240 BPM, the lock 0.37 rad out. **The settling frame now steps by the host's own
frame** (`hostDelta × clockScale`, the step the vote has just measured, capped at
`kMaxFrameDelta`), and `clockOffset` carries the plugin's clock on from the wall's: every
frame within 2e-12 rad, 20 flashes within 5.2e-7 rad. Repeats during the vote change
nothing.

**A frame of no length was a whole release.** `audio::coefficient` returned 1 for dt ≤ 0,
meant for the first frame; it also fired on every repeat and every stopped or backward host
clock. The adaptive floor snapped to that frame's flux, which on the same spectrum again is
0, so the bar fell to its absolute floor and the hi-hats fired; the normalising peak and the
kick's hold collapsed with it. Now dt 0 moves nothing and only the very first frame
(`started`) snaps. `--follower` (no GL), each frame followed by one of no length: 36 onsets
for 20 kicks, now 20. The guard doesn't make this moot: past `kMaxRepeats`, or on a stopped
clock, dt is still 0.

**A keyed clip printed black.** The print pass read the premultiplied texel's rgb as the
print, so a transparent area printed black and a soft edge dark. See the card-stock
decision above. `--keyed`, six flat clips from transparent to opaque: worst 0.57 off, now
8.7e-5.

**`ScopedGLState` gave back half the state.** It restored the viewport, blend, clear
colour, vertex array, array buffer, active unit and colour mask, and left the rest where the
passes left it: the host's program, its textures on units 0 to 2 and its read framebuffer
came back as 0 (or the draw framebuffer); InitGL had no guard, so the quad's `ffglex`
bindings left the vertex array and array buffer at 0; the host's scissor, depth test,
culling and alpha-less colour mask reached the picture; and with a host's pixel-unpack
buffer bound, the afterimage's `glTexImage( …, nullptr )` read from it and failed, so with
Persistence on every frame failed. `--glstate` saw all of it (every frame differed, all 30
draws failed with Persistence). **`HostGLState` (`GLState.h`, the fleet's) wraps InitGL,
ProcessOpenGL and DeInitGL**: it saves everything on entry, gives the passes no blend,
depth, scissor, culling or pixel buffers, and puts the host's back on every return.
`--state` couldn't see this: from a clean host, put back as 0 and left as 0 agree.

**A shell on every InitGL.** Diag made the log folder with `std::system( "mkdir -p '…'" )`:
a fork and exec inside Resolume's process each InitGL (3 to 8 ms), and a quote in the path
was a shell syntax error, so no folder and no log. Now mkdir(2), a component at a time,
from InitGL. `--diag` (run alone: it needs the process's first constructor and no log open):
the first constructor 16 µs and no folder; InitGL makes it under `it's a "log" $HOME`.
**Inside Arena or Avenue the constructor does touch the disk**: `installBundled` writes the
presets, once per process, and its logger `presetLog` calls `diag::init` itself so the line
isn't lost. Outside Resolume it does nothing, which is what `--diag` sees.

**Proving a check against old code.** Swap the old sources in, then delete the core's
objects and `main.cpp.o` before building (make compares timestamps to the second): a stale
`main.cpp.o` built against the new class layout aborts in `~ZoetropePlugin` with "pointer
being freed was not allocated". `lldb -b -o run` hung on the aborting `zttest`; the crash
reports in `~/Library/Logs/DiagnosticReports` were the way in.

**Apple's software renderer isn't bitwise between rigs.** Two rigs drawing the same instant
once each already differ by a float ULP or two (2.4e-7 seen). So `differingPixels`, which
every same-instant comparison uses, is bitwise on a GPU and allows 1e-5 on the software
renderer: forty times that noise, and far under the 0.1 and up that a repeat which steps
anything makes.

## Verified, and assumed

Verified on this Mac (numbers in README Status): everything `tools/verify.sh` runs. In
words: a crawl advances by the wrapped turn per flash, a locked disc stands still, a smear
is ω τ R long and in the right place, a flash's light doesn't depend on its length, the
room light's blur keeps the ring's light, every card shows the frame it was printed with, a
hand-spun disc follows its bearing (to RK4) and stops when the closed form says, flashes
land on the beat and its subdivisions, each frame catches what its shutter window says,
onsets fire on their frame and not from a cold start, prints survive a resize, the drum's
figures stand where its geometry puts them and are squeezed by (d + a) / 2d, the alpha is
what it should be, the afterimage is an exponential that keeps the light, and the host's
GL state comes back. From v0.1.1: each instant drawn three times is the instant drawn once,
to the bit; the vote settles on Resolume's milliseconds and its frame steps one host frame,
a Sync disc locked across it; a frame of no length moves nothing in the onset detector; a
dirtied host's GL state comes back whole from InitGL, the draws and DeInitGL and none of it
reaches the picture; a keyed clip prints over the stock; the constructor touches no disk
outside Resolume and the log is written under a quoted path; the compiled-in Arena presets
are what `presets/arena.json` says. In Arena 7.29 on macOS, through its REST API, the six
presets were listed, recalled exactly and drawn as stills (`arena_presets.py check` and
`shots`), never watched moving.

Assumed, not measured:

- **That this is what a zoetrope looks like to a camera.** The kinematics are exact; the
  look of a real disc (its stock, its shadows, the head) is a model, and a dim one.
- **Printing at frame resolution**: a print is up to one host frame later than the moment
  it stands for (see the decisions).
- **The drum's hand drive** inverts the 16-piece angle table across the exposure to find
  when a slit opens; for a motor the table is exact, for the bearing's curve the error is
  its curvature over a sixteenth of a frame, ~1e-5 rad.
- **The drum's camera gain** (the slits' duty cycle) is a choice of exposure, not physics.
- **Persistence** is one exponential, the simplest eye there is.
- **Resolume's FFT bins** are unmeasured (fleet-wide), so Threshold's scale is a guess that
  worked on the harness's music.
- **More than eight flashes in one exposure** are dropped.

## Would this hold on another rasteriser, at another raster?

Every picture check runs at 1280×720 and 320×180 on this Mac's GPU and at 320×180 on
Apple's software renderer (`verify.sh`).

- `--drift`: each reading corrected by the same instrument's reading of a held twin at the
  predicted angle, on the same raster and renderer, so the pixel grid's error cancels
  wherever it is. Tolerance: four float ULPs of a 2π angle (the angle reaches the GPU as a
  float fraction of a station and a float table, twice) plus two flash moments placed from
  a float bar phase (1.2e-7 s each) at ω: 7e-6 rad. The instrument itself must read held
  angles to 0.05 px at the ring (it does to 0.02).
- `--lock`: phases at the same angle, so the grid's error is common; 0.01 px of arc,
  against ~1e-7 rad of float in the angle.
- `--smear`: the slope of a line fitted to the ramp's middle 60% (x from 0.2 to 0.8, on the
  print, clear of its edges). Tolerance from the discretisation, computed: n taps' staircase
  smoothed by the texture's bilinear tent (the narrowest smoothing the pipeline has),
  `staircaseRipple`, plus 1/512 for the GPU's 8-bit filter weights, through the fit's
  `Σ|φ − φ̄| / Σ(φ − φ̄)²`. Whole-pixel (40 px, 64 taps) and fractional (13.37 px, 16 taps)
  each get their own. The middle: the ripple over the slope.
- `--energy`: the print is 1.0 exactly in half float, a flash's weight is double; the
  encode and the harness's inverse are a few float ULPs: 1e-4. The blur's total must lie in
  the still ring's spread over 32 angles plus a quarter of it (with one tap set for every
  pixel the blurred total is an average of still ones); the spread is the grid's.
- `--delay`, `--resize`: frame numbers read as twelve thresholded stripes with a white and
  a black guard; integers. A print whose moment is within 1e-6 of a frame boundary is not
  decidable and is skipped.
- `--hand`: the twin's correction, as `--drift`; four float ULPs.
- `--alias`: the closed-form overlap of every flash with the window; 1e-4 (the encode). A
  frame with a flash within 1e-6 s of a window's edge is skipped (a float bar phase places
  a beat to ~1e-7 s).
- `--audio`: integer frames.
- `--drum`: each centre line read as the midpoint crossing of a ramp that is symmetric
  about it (16 taps over a slit's turn, a texel's tent): 0.05 px for the GPU's 8-bit
  weights (~0.02 px of a 7 px ramp) and a straight-line read across one pixel. The squeeze
  from two lines, so twice that over their spacing.
- `--alpha`: exact 0.5 and 1 (`mix` with 0 or 1).
- `--afterimage`: the afterimage is RGBA16F, so a frame's value is good to one half-float
  ULP (2^-10 of it) and a ratio of two to twice that; if every store rounds the same way
  (this GPU's do) the sum falls short by up to `keep · 2^-10 / (1 − keep)`, 5.5e-3 at
  100 ms. Measured: 0.998 here, 1.00000 on the software renderer, which rounds.
- `--bearing`, `--beat`, `--cues`, `--names`: no GL, double precision.
- `--state`: state queries.
- `--instant`, `--clock`'s pictures, `--glstate`'s pictures, the "Repeat draws" films: one
  instant against itself, so bitwise on a GPU (draws are exact); on the software renderer
  `differingPixels` allows 1e-5 (two rigs already differ by 2.4e-7 there, see the traps).
  The films are hashed (`shasum`), at 160×90, on the GPU only.
- `--clock`'s angles: the motor's step in double against `ω / 60`, 1e-9 rad (measured
  2e-12); the lock modulo a station, 1e-5 rad (5.2e-7: float flash moments from a float bar
  phase, as `--lock`). Its unit and its flash count are exact. It runs at the smaller
  raster only (320×180, and on the software renderer); the clock is not a raster's.
- `--glstate`: state queries, exact; the picture as above. 320×180 only: restoring state is
  API, not raster.
- `--keyed`: one flash at Strobe 1 on a flat print, mean over the print's inner half against
  `α · linear(rgb / α) + (1 − α) · 0.5`: 1e-3 (the print is half float, the encode and its
  inverse a few float ULPs; measured 8.7e-5).
- `--diag`: a stopwatch (the constructor under 1 ms, against a shell's several ms) and the
  file system.
- `--follower`: no GL, float onsets and levels compared exactly.

## The negative controls and mutants

`zttest --negative` runs 17 wrong models, each a hook in the plugin (never the harness's
expectation, except the one the spec asked for), and requires each check to fail:

| wrong model | caught by |
| --- | --- |
| the expectation without the wrap: ω T itself (the spec's control) | `--drift` |
| Sync's speed worked out for N + 1 stations | `--drift`, `--lock` |
| a flash's light spread over half its overlap | `--smear` |
| a flash's light proportional to its length | `--energy` |
| a segment's taps averaged over n + 1 | `--energy` |
| the print head a station further round than Print At | `--delay` |
| the bearing without its dry friction | `--bearing`, `--hand` |
| a beat fired at the start of its frame | `--beat` |
| the window the whole frame, whatever the Shutter | `--alias` |
| the onset detector's first frame against zeroes (deaf for the first kick) | `--audio` |
| a new raster blanks the cards | `--resize` |
| the drum's far wall seen at the exposure's middle, not when each slit passed | `--drum` |
| the clip's alpha passed through everywhere | `--alpha` |
| the afterimage adding the last picture to this one instead of mixing them | `--afterimage` |
| every cue ramped | `--cues` |

`tools/mutate.sh` changes one character of the shipped code thirteen times, builds each
mutant from scratch and requires the named check to fail:

| mutant | caught by |
| --- | --- |
| GLSL the taps half a tap early, `( float( j ) + offset )` → `-` | `--hand` |
| GLSL the angle table read off its piece, `x - float( i )` → `+` | `--hand` |
| GLSL the disc turning backwards within the exposure, `a - turned` → `+` | `--smear` |
| GLSL the cards dealt to the wrong stations, `- StationOffset` → `+` | `--delay` |
| GLSL a print's average over the wrong count, `Taps * Taps` → `+` | `--energy` |
| GLSL the drum's far wall where the near wall is, `Eye + root` → `-` | `--drum` |
| C++ the viscous decay growing, `-k * s` → `+` | `--bearing` |
| C++ the head printing the wrong card, `( -m )` → `( +m )` | `--delay` |
| C++ a flash's overlap measured as nothing, `( b - a )` → `( b - b )` | `--energy` |
| C++ the beat's place in its frame from the sum of phases | `--beat` |
| C++ an onset's flash after its frame, `now - length` → `+` | `--audio` |
| C++ Sync's speed a station and a half per flash, `2.0 * kPi` → `3.0` | `--lock` |
| C++ the exposure the shutter over the frame's length, `* period` → `/` | `--alias` |

The GLSL mutants prove the harness drives the shaders the plugin ships, not a copy.

The v0.1.1 checks (`--instant`, `--clock`, `--follower`, `--glstate`, `--keyed`, `--diag`)
have no negative controls or mutants of their own: each was proved by running it against
v0.1.0's sources (and, for `--instant`'s moved-control case, a show-only repeat), with the
results under "Resolume's habits" above. The 17 and the 13 are unchanged.

## The sweep's honest list

`tools/sweep.py --bare` (no per-control context): Rate (needs Trigger Rate), Threshold
(needs music, Trigger Onset, and Drive Hand so an onset moves something in the frame the
sweep reads), RPM (needs Sync off), Push and Friction (need Drive Hand) are dead. Flash is
alive bare only through a sub-pixel smear at the default speed; the sweep reads it on a disc
at 600 RPM. Everything else acts from the defaults. In the Drum view Flash does nothing and
the print head isn't drawn; the sweep reads the drum through View alone.

## Shape of the code

    source/
      Zoetrope.{h,cpp}   the FFGL plugin: clock, beat, audio, the passes, the drum's geometry
      Disc.{h,cpp}       the angle, the motor, the bearing's closed form, the print head's crossings
      Strobe.{h,cpp}     the flashes and the camera's exposure as light segments
      Cards.{h,cpp}      the prints: a texture array, one layer per station, carried across a resize
      Shaders.{h,cpp}    print, carry, scene (disc, drum, main) and show, assembled kVersion + kCommon + pass
      Controls.{h,cpp}   the parameter table and the units
      Audio.{h,cpp}      millpond's onset analyser, primed; a frame of no length moves nothing
      GLState.h          HostGLState, round InitGL, ProcessOpenGL and DeInitGL (v0.1.1)
      ArenaPresets.{h,cpp} the fleet kit's preset installer, vendored (v0.1.1)
      PassBuffer, Diag, PluginEntry, StoatworksAbout*
    presets/
      arena.json         the six Arena presets, by hand; arena/ the XML built from it; arena-schema.json harvested
    cmake/ArenaPresets.cmake  compiles presets/arena/**.xml in (vendored)
    tools/
      zttest/main.cpp    the harness: rig (--repeat, beforeDraw, timeScale/timeOrigin), clips, render, --pipe/--film/--script
      zttest/checks.inc  bookkeeping checks, --bench, --negative
      zttest/physics.inc every physics check and its instruments (the phase, the twin, the card reader)
      zttest/host.inc    the host's ways (v0.1.1): --instant, --clock, --glstate, --keyed, --diag, --follower
      verify.sh, mutate.sh, sweep.py, glslc.sh

## The browser demo (2026-10-15)

`demo/` is <https://zoetrope-demo.stoatworks-labs.com>, built to the fleet's
`resolume-demo` kit rules, fiche's and polyhedral's way: it **runs the plugin rather than
a port of it**. Built and tested locally on 2026-10-15, before the repository was public;
the DNS record, the deploy and a deploy workflow were left to the release.

- **`zoetrope-core.wasm` is the plugin's C++, unmodified**: Zoetrope.cpp, Disc, Strobe,
  Cards, Audio, Controls, Shaders, PassBuffer and Diag, with the SDK's
  CFFGLPluginManager / CFFGLPlugin, FFGLLog, FFGLShader, FFGLScreenQuad, FFGLFBO and the
  scoped bindings. Left out: PluginEntry.cpp (the registration and build stamp), so also
  FFGL.cpp (plugMain) and CFFGLPluginInfo. `-D__linux__` goes only to the files that
  include the SDK (Zoetrope, Cards, PassBuffer, the SDK's own, glue.cpp). Committed, with
  `demo/wasm/inputs.sha256` pinning every input; rebuild with `demo/tools/build-wasm.sh`.
- **The host** (`demo/wasm/glue.cpp`) constructs the plugin, reads its 27 declarations
  back through the SDK's host getters (the panel, Audio and the About block included, is
  built from them) and forwards SetFloatParameter, then each frame SetTime, SetBeatInfo
  and ProcessOpenGL in zttest's Rig order (the About line, the only text parameter, is
  display only and never sent). `ZOETROPE_LOG_DIR` must
  be set before the first InitGL: Diag opens its log there.
- **The transport is simulated, and is a bar phase, not only a BPM.** The page keeps a BPM
  clock (the Host BPM field, 120 at first; `?bpm=` too) and hands SetBeatInfo that BPM
  and a bar phase accumulated from the page's seconds, as the Rig does. So the plugin
  takes its host-beat path (`hostBeatSeen`), the one Resolume drives, rather than
  Strobe.cpp's own-clock fallback (which would also work, as honeydew's page does with a
  NaN phase). Accumulated, so a BPM change never jumps the phase; Restart zeroes it.
- **No audio.** Audio (FF_TYPE_BUFFER, FF_USAGE_FFT, 64 bins) is shown read-only where it
  is declared and never written, so the analyser hears silence: Trigger Onset never fires
  and Threshold does nothing on the page. Fire is a button that holds the press one frame,
  as Resolume sends an event. A press while paused lights the next Step, not the paused
  frame: an unannounced flash is placed to end on its frame, whose window has closed.
- **The shim** (`demo/wasm/gl_shim.cpp`), four entry points, polyhedral's: glShaderSource
  (the text must equal one of the page's assemblies of `shaders.js`, then the kit's
  `port()`) and glEnable / glDisable / glIsEnabled (GL_PROGRAM_POINT_SIZE, GLState.h, is
  not in WebGL2). Nothing else needed translating: the cards are a single-level RGBA16F
  array and FFGLFBO's RGBA16F with GL_FLOAT is legal in ES 3.0, so unlike fiche there is
  no texture-storage shim. Rendering into RGBA16F needs EXT_color_buffer_float (or
  _half_float); the page stops without.
- **Checked**: `demo/tools/check_shaders.py` (verify.sh) holds the 8 pieces, kVersion and
  Assemble()'s order for all 5 stages to the C++, and every input of the .wasm to its
  manifest. Negative controls, all caught: a comment added to Disc.cpp; one character of
  the GLSL (kDisc) in Shaders.cpp; a new header in source/; shaders.js edited by hand.
- **Headless, 2026-10-15** (M4 Max, Chrome 155 headless, ANGLE on Metal and on
  SwiftShader, cdpshot's CDP plumbing): every stage the plugin compiled matched the page's
  assembly; a paused frame redrawn is identical; Room Light 0.08 -> 0.6 by its slider
  changed 171k of 550k canvas pixels, View Drum 250k; Fire Only stays black until Fire,
  then one flash fires and lights the ring on the next Step; Host BPM 150 turns the disc
  at 12.5 RPM (Sync: a card per beat). No console errors or warnings on Metal. On
  SwiftShader Chrome logs four "GPU stall due to ReadPixels" performance warnings, which
  fiche's shipped page logs too: Chrome reading the WebGL canvas back to composite in
  software.
- **Not compared with zttest**, unlike fiche's page. The pre-vote wall clock and the
  synthetic beat would both have to be matched frame for frame first.
- **The clip** is the kit's generated ones (nothing to licence); Lights on black is the
  default because moving lights make the delay line round the ring visible.
- **Left to the release**: the DNS record, the deploy, `deploy.yml` (Actions only on a
  public repo), adding `zoetrope` to `resolume-demo/sync.sh`'s list, and the website's
  `demo` field.
- **v0.1.1**: the wasm links `demo/wasm/arena_presets_stub.cpp` (an empty
  `installBundled`) in place of `source/ArenaPresets.cpp`: a browser has no Resolume
  preset folder. `demo/shaders.js` was regenerated (`kStock` moved into `kCommon`) and the
  wasm rebuilt. The page keeps its own presets; Resolume's menu isn't there. A header edit
  in `source/` stales `inputs.sha256` (every header is hashed); an edit to `plugin.js`
  doesn't, but run `demo/tools/check_shaders.py` after any demo edit anyway.

## Arena-native presets (v0.1.1)

Six presets in Resolume's own preset menu, written by the fleet kit
(`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`): Smooth Lock (Eighth
Beat, Strobe 1.75, Persistence 120 ms), Crawl Back (the same with Slip 0.98), Kick Spin
(Onset, Drive Hand), Long Smear (Sync off, RPM 60, Flash 20 ms, Room Light 0.03, on the
default Beat: two flashes a second at 120 BPM), LED Wall (Rate 157 Hz, Slip 0.3, Card Size
0.5, Shutter 200°: the guide's *strobe against the camera*) and Drum (View Drum, Eighth
Beat, Persistence 120 ms, Radius 0.95 on the slider, so the drum is wider than the frame).
Ledger keyed `ZT01`.

- **There is no Preset control, so every preset is Arena-only and `presets/arena.json` is
  written by hand**, in slider positions (Strobe 0.875, Slip 0.49, Rate 0.9638, Shutter
  0.556, Persistence 0.6). Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake`
  (`arena_presets_embed(zoetrope_core … ZT01)`) compiles that in, so commit both: the
  build needs nothing but CMake. verify.sh's "Arena presets" step runs the kit's
  `build . --check` and fails if the XML is stale; it is skipped loudly when the kit is
  missing (`ARENA_PRESETS_KIT` overrides the path).
- **Choices are written by option NAME** ("Eighth Beat", "Onset", "Rate", "Hand", "Drum"),
  looked up in `presets/arena-schema.json`'s stored values, never by position. A control a
  preset doesn't name is written at its default, so Kick Spin and LED Wall turn
  Persistence off.
- **`keep` (no preset touches them):** Audio and Threshold (the operator's input),
  Stations (a change is a new disc: every card back to bare stock, a hand-spun disc
  stops), Background, Mix and Arena's Opacity. Fire is an event and is never stored; the
  About block is text and buttons, never carried.
- **Kick Spin needs Audio routed.** Without sound nothing fires and nothing pushes, so it
  shows the bare disc in room light; that is exactly what its still in the contact sheet
  shows. Kick Spin and LED Wall flash or flicker visibly. Smooth Lock, Crawl Back and Drum
  have Persistence on; Long Smear flashes on the beat, twice a second at 120 BPM.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the control
  list into `presets/arena-schema.json` (redo it when a control changes); `check` and
  `shots` need Arena restarted on the new build, because it reads the preset folder once,
  at startup.
- **The install:** the constructor calls `installBundled` once per process, only inside
  Arena or Avenue (so `--diag`'s "the constructor touches no disk" is true only outside
  Resolume). It replaces only a preset it wrote and the user hasn't edited, and never
  deletes one, so a renamed or dropped preset stays on users' disks: keep the names
  stable. `STOATWORKS_ARENA_PRESETS=off` stops it. `source/ArenaPresets.{h,cpp}` and
  `cmake/ArenaPresets.cmake` are vendored by the kit's `sync.sh`: fix the master, never
  here.
- In Arena 7.29 on macOS all six were listed, recalled exactly and drawn as stills, never
  watched moving.

## Not done

- **In Resolume on macOS, only driven through Arena 7.29's REST API** (v0.1.1: loaded, the
  presets listed, recalled exactly and drawn as stills). The repeat guard, the clock switch,
  `HostGLState` and the keyed print are proven by the harness against what Resolume does, not
  watched in Resolume. `oxbow` loads it too. v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped). v0.1.0 in
  Arena 7.27.1 on win-lab passed 9 of 9 twice (2026-10-15): 18 then 19 controls live, Push and
  Print At inconclusive (a moving disc, a small marker), Friction once. The expectation holds
  the picture controls under a locked 157 Hz strobe with Persistence; without that, the gate's
  grabs land between beat flashes and the floor is noise.
- No OpenFX port, and no Preset control (the presets above are Arena-only). The user guide is
  `docs/USER-GUIDE.md`; the video is made in stoatworks-backend's `video/projects/zoetrope/`.
  The browser demo is above.

## Open design questions

- **An eye distance for the drum.** The squeeze is (d + a) / 2d: an Eye control would let
  the figures go from half width (far away) to nearly whole (close up).
- **A slit width** for the drum, trading brightness for sharpness as a real one does.
- **Accent**: the flash's energy from the onset's level (the analyser already has it).
- **Coloured strobes**: readout's gels.
- **A print from the past**: a short ring of frames (afterglow's) so a print could take
  the clip at its crossing's moment rather than the frame's.
- **Upright figures**: a carousel option, for a VJ who doesn't want half the ring upside
  down. Not a disc any more, but people may ask.
