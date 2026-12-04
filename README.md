# zoetrope

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. Its behaviour is measured rather
> than asserted: an offline harness drives the plugin's own class in a headless GL context
> and checks each claim out of the picture. A disc locked to the beat stands still to a
> ten-thousandth of a pixel over a hundred flashes; a crawl advances by the wrapped turn per
> flash to 3e-8 rad; a smear is ω τ R long to a few hundredths of a percent; a flash keeps its
> light whatever its length; every card shows the frame of the clip it was printed with; a
> hand-spun disc follows an independent RK4 solution of its bearing to a ten-millionth of a
> radian and stops when the closed form says; and in the drum the figures stand where the
> geometry puts them, squeezed by (d + a) / 2d. From v0.1.1 every instant drawn three times,
> as Resolume draws it, is the instant drawn once, to the bit. 17 negative controls and 13
> one-character mutants prove the checks can fail. In Resolume on macOS it's only been driven
> through Arena's REST API: v0.1.1 loads in Arena 7.29, and its six presets are listed,
> recalled exactly and drawn there as stills on a test picture, never watched moving. In
> Resolume Arena 7.27.1 on Windows v0.1.0 loads, registers and renders, and passed all 9 of
> the fleet's Arena checks, twice; v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped). The full rundown is
> under [Status](#status).

The clip's frames printed on the cards of a spinning disc, seen only in the light of a
strobe that fires on the music. An FFGL effect for [Resolume](https://resolume.com) Arena
and Avenue.

The [project page](https://stoatworks-labs.com/software/zoetrope/) has the downloads, the [user guide](https://stoatworks-labs.com/software/zoetrope/guide/) and the video.

![A black disc with twelve cards round its rim, each a frame of a blue and orange kaleidoscope clip at a different moment: the cards are sharp, with a faint smear and a dimmer blurred ghost trailing each one, and a small grey print head stands just above the disc at twelve o'clock](docs/hero.png)

<sub>One frame, rendered by `zttest`, the offline harness, not captured from Resolume.
Resolume's bundled `IntoTheGlow_02`, a flash on every eighth of a beat at 120 BPM with
the disc locked to it, 20% room light and a 3 ms flash: the cards stand still in the
flash, smeared a little by its length, with the room light's blur of the disc's turn over
the same exposure behind them.</sub>

<!-- downloads:start -->

## Download

**[v0.1.0](https://github.com/stoatworks-labs/zoetrope/releases/tag/v0.1.0)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`zoetrope-0.1.0-macos-universal.dmg`](https://github.com/stoatworks-labs/zoetrope/releases/download/v0.1.0/zoetrope-0.1.0-macos-universal.dmg) | 249 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`zoetrope-macos-universal.zip`](https://github.com/stoatworks-labs/zoetrope/releases/latest/download/zoetrope-macos-universal.zip) | 207 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`zoetrope-0.1.0-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/zoetrope/releases/download/v0.1.0/zoetrope-0.1.0-windows-x86_64-setup.exe) | 233 KB |
| x64 · .zip archive | [`zoetrope-windows-x86_64.zip`](https://github.com/stoatworks-labs/zoetrope/releases/latest/download/zoetrope-windows-x86_64.zip) | 127 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/zoetrope/releases](https://github.com/stoatworks-labs/zoetrope/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

**Nothing here is animated. The clip is printed onto a disc of cards, the disc turns, and
you only see it when the strobe fires.**

It's the oldest trick in moving pictures, run backwards. A Victorian zoetrope takes a strip
of drawings and turns it into motion; this takes the motion and turns it back into a strip,
then shows you the strip the way a zoetrope would:

- **the print head** prints the clip onto each card as the card's centre passes it, and
  the print stays until the card comes round again;
- **the disc** turns at whatever speed its drive gives it: a motor locked to the host's
  tempo, a motor at so many RPM, or a hand that pushes it on the beat and a bearing that
  slows it down between pushes;
- **the strobe** fires on the beat (or its subdivisions, or the bar, or onsets in the
  audio, or a free-running rate, or when you press Fire), each flash a short rectangle of
  light with the same energy however long it is;
- **the camera** sees whatever lands inside its exposure: the flashes, and a little room
  light, integrated over the shutter.

## What falls out

None of this is drawn. Each is the disc and the light doing what they do.

- **The figures stand still and play the clip.** Turn exactly one card per flash and every
  flash finds a card at every station. Each station then shows the clip, a flash's worth
  later than the one before it round the ring: a delay line you can see, starting at the
  print head.
- **The wagon wheel.** A disc a touch slow (Slip 0.98) crawls backwards; a touch fast
  crawls forwards; two cards per flash looks locked again, just skipping. The apparent
  turn per flash is the real turn modulo a station, wrapped to half a station either way.
- **Jumps.** Fire on onsets and the flashes land irregularly, so the figures jump about by
  however far the disc happened to turn.
- **Smear.** A long flash catches the disc moving: a card smears into an arc ω τ R long,
  and the light per flash stays the same, so it smears without getting brighter.
- **The blur between flashes.** The room light shows the disc for what it is between
  flashes: a spinning blur, as long as the turn over the exposure.
- **The camera's own aliasing.** A strobe faster than the frame rate beats against the
  shutter, so some frames catch two flashes and some catch one, or none. Anyone who's
  pointed a camera at an LED wall will recognise it.
- **Printing.** You can watch it happen: a card changes as it passes the head. A fresh disc
  (or a change of Stations, which is a new disc) starts blank, white card stock, and fills
  in as it turns.

[![Zoetrope — your clip on a spinning disc, strobed on the beat, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=1PS0Qz8vy00)

*[Watch it](https://www.youtube.com/watch?v=1PS0Qz8vy00) — 60 seconds, and it flashes: a fresh disc
printed a card a beat and then locked, the figures crawling forwards and back, a hand-spun disc
pushed on the beat and coasting to a stop, a long flash's smear, the room light's blur, a 61 Hz
strobe blinking against a 60 fps shutter, and the drum through its slits, with and without the
eye's persistence. Rendered by `zttest` over Resolume's demo clips, not captured from Resolume.*

## The drum

**View Drum** is the original zoetrope: the same cards on the inside of a drum, seen through
slits in its near wall, under steady light. The slits are the shutter. As each slit passes
your eye you see a sliver of the card on the far side, and because the near wall and the far
wall move in opposite directions the figures come out narrower than they're printed, by
(d + a) / 2d at the middle of the view for an eye d from the axis of a drum of radius a.
Here the eye is three radii out, so two thirds.

![The inside of a dark drum seen through a band of slits: a row of squeezed kaleidoscope frames, the ones to the left brighter and older than the ones to the right](docs/drum.png)

<sub>The drum on `IntoTheGlow_02`, rendered by `zttest`: Sync on every eighth of a beat at
120 BPM, 120 ms of Persistence, and Radius turned up to about 0.95 so the drum is wider than
the frame. Without Persistence the camera sees what a 60 fps
camera really sees of a zoetrope, which is the slits sweeping across the figures a few
at a time. With the eye's afterimage it reads as it does in the room.</sub>

The lamp is the Strobe level, steady, plus the room light; the camera is opened up by the
slits' duty cycle (a sixteenth of a station each), much as your eye adapts to one.

## Controls

| Group | |
| --- | --- |
| **Strobe** | Trigger (Beat, Half Beat, Quarter Beat, Eighth Beat, Bar, Onset, Rate, Fire Only), Rate (0.25–200 Hz, free running), Fire (a flash now, in every mode; with Hand drive, a push), Audio (Resolume's audio input), Threshold (how hard an onset must hit), Flash (10 µs to 20 ms), Strobe (the light one flash gives, 0–2). |
| **Disc** | Stations (4–48 cards), Drive (Motor, Hand), Sync (the motor turns Slip cards per flash at the host's tempo), Slip (0–2), RPM (0–600, with Sync off), Push (what one push adds, 1–120 RPM), Friction (the bearing), Print At (the print head's angle), Radius, Card Size (up to the widest that can't touch a neighbour). |
| **Camera** | Shutter (0–360°), Room Light, Persistence (the eye's afterimage, 0–200 ms; off is the honest camera), Background (Black, or the clip behind the disc), Mix. |
| **View** | View (Disc, Drum). |

The defaults are twelve cards locked to the beat: a millisecond's flash on every beat at
whatever tempo Resolume is playing, the disc turning one card per flash, a 360° shutter (so
no flash falls between two exposures) and 8% room light. Each figure plays the clip a beat
later than the one before it round the ring, which at 120 BPM is half a second a card.

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the effect's panel) has
six presets for SW Zoetrope. Zoetrope has no Preset control, so all six are Arena-only:

- **Smooth Lock**: Trigger on Eighth Beat, Strobe 1.75 and 120 ms of Persistence. The
  figures stand still and play the clip at 16 frames a second at 120 BPM, with the flicker
  smoothed over.
- **Crawl Back**: the same with Slip 0.98. The figures crawl backwards round the ring, about
  a card every three seconds at 120 BPM, still playing.
- **Kick Spin**: Trigger on Onset and Drive on Hand. Every hit in Audio fires a flash and
  shoves the disc, which slows between hits. It needs Audio routed to the music: with no
  sound nothing fires and nothing pushes, so you see only the still disc in the room light.
  It flashes on every hit.
- **Long Smear**: Sync off at 60 RPM, 20 ms flashes and Room Light 0.03, on the default
  beat. Each card smears along the ring by the disc's turn during the flash; at 120 BPM
  that's two flashes a second.
- **LED Wall**: Trigger on Rate at 157 Hz, Slip 0.3, Card Size 0.5 and a 200° Shutter. The
  strobe beats against the camera, so at 60 fps some frames catch two flashes (every card
  twice) and some one, and the picture flickers.
- **Drum**: View on Drum, Trigger on Eighth Beat, 120 ms of Persistence and Radius at 0.95
  on its slider, so the drum is wider than the frame and the figures fill it.

`presets/arena.json` has the exact names and values; the [user guide](docs/USER-GUIDE.md)
says what each control does. A control a preset doesn't name goes back to its default.
Kick Spin and LED Wall flash or flicker visibly; mind the warning in the guide before they
go to a big screen.

There's nothing to install: the first time Arena or Avenue loads Zoetrope, it writes them
into `Documents/Resolume Arena/Presets/Video Effects/SW Zoetrope/` (Avenue's own folders in
Avenue) before Resolume reads that folder. Loaded anywhere but Resolume, it writes nothing.
No preset touches Audio or Threshold (your input, and how hard it has to hit), Stations
(changing it is a new disc: every card goes back to bare stock and a hand-spun disc stops),
Background, Mix or Arena's Opacity. Fire is a press, not a setting, so no preset stores it.
Zoetrope only replaces a preset it wrote and you haven't changed: edit one and yours stays,
delete one and it stays gone. Delete the `SW Zoetrope` folder to get them all back, or set
`STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

## Status

**v0.1.1: measured offline on macOS, loaded in Resolume Arena 7.29 on macOS through its REST
API, and v0.1.0 gated in Resolume Arena on Windows.** v0.1.0 came out on 15 October 2026.
v0.1.1 adds the presets above, and:

- Resolume draws each frame more than once, for its preview, its output and its thumbnails.
  The disc, the strobe, the card printing, Persistence and the onset detector now move once
  per frame, so the look no longer depends on how many previews are open, and Persistence
  no longer fades faster with more of them.
- A few frames after it loads, when the plugin switches to Resolume's clock, the disc no
  longer stalls for a frame, a disc locked to the beat stays locked, and the flash due in
  that frame is no longer lost.
- Onset no longer fires on hi-hats because of an extra draw.
- Keyed clips: transparent areas print as bare card instead of black, and soft edges no
  longer go dark. Opaque clips are unchanged, to the bit.
- It gives back all of Resolume's OpenGL state, and no longer goes black with Persistence on
  if a host leaves a pixel buffer bound.
- The log is written even when its folder's path contains a quote, and making that folder no
  longer starts a shell inside Resolume.

**macOS, v0.1.1 in Resolume Arena 7.29**: Resolume has only driven it through its REST API.
It loads, and every one of the six presets is listed under SW Zoetrope and recalls exactly
the values `presets/arena.json` asks for, read back through the API. Each was drawn there as
a still on a test picture (Kick Spin's, with no sound routed, is the bare disc in the room
light, as it should be); none was watched moving, so the strobe, the disc and the fixes
above are proven by the harness, not in Resolume.

### Measured offline, on macOS

`tools/verify.sh` passes on this machine (Apple Silicon, macOS 26) against a fresh
universal Release build. It runs every picture check at **two rasters**, 1280×720 and
320×180, and again on **Apple's software renderer** at 320×180. From v0.1.1 it also runs
what Resolume does that a clean offline loop doesn't: each instant drawn three times,
SetTime in milliseconds an hour in, a host's GL state left bound, a keyed clip and a log
folder with a quote in its path. What it establishes:

| check | result |
| --- | --- |
| `--drift` | 32 advances per flash over eight Slips from 0.6 to 2, each read off the picture by the ring's N-fold phase and corrected by the instrument's own error at its two angles (read off a held twin): within **3e-8 rad** of the wrapped ω T (tolerance 7e-6). Uncorrected, within 9e-5 rad, which is the instrument's own worst over 140 held angles (0.02 px at the ring) |
| `--lock` | Slip 1 with Sync, a flash every eighth of a beat: **100 flashes**, the ring's phase within **4e-7 rad** of the first's, 0.0001 px at the ring |
| `--smear` | a radial edge smeared by one flash: **40.0020 px** against ω τ R = 40.0000 (64 taps), **13.3739** against 13.3700 (16 taps), each within its staircase's tolerance (0.43 and 0.14 px), and centred on the disc's angle at the flash's middle to 0.0006 px |
| `--energy` | one flash summed over the frames that caught it is **1.000000** of Strobe × the print at 10 µs, 1 ms, 12 ms and 20 ms (that one split over two frames); the room light's blur of a turning disc keeps the ring's total within the still ring's spread |
| `--delay` | **88 of 88** cards over 11 flashes, read off the picture as frame numbers, show the frame printed (φ − h) / ω before |
| `--bearing` | the hand-spun disc's closed form against RK4 over six pushes and a coast: **3e-11 rad**; each push adds Push to 5e-9 rad/s; the disc, RK4 and ln(1 + kω/c)/k all stop it at 6.419108 s |
| `--hand` | the same out of the picture: within **1.2e-7 rad** of RK4 for 480 frames (tolerance 6e-6), and not a bit of movement in the 118 frames after the closed form's stop |
| `--beat` | every flash on its beat, half, quarter or eighth beat or bar, on the host's clock and the plugin's own, to **2e-15 s**; Rate's m-th flash at m / Rate |
| `--alias` | what each frame's shutter catches, against the closed form of its window: Rate 157 Hz through 200° (127 frames catch one flash, 108 catch two), 61.7 Hz through 90°, beats at 117 BPM through 180°: worst **2e-7** of a flash |
| `--audio` | six kicks, six flashes, each caught on its kick's own frame; none from a cold start that's already loud |
| `--resize` | after the host's raster changes, **8 of 8** cards read the same frame number |
| `--drum` | the figures' centre lines within **0.01 px** of the harness's own ray geometry (0.02 at 320×180); squeezed to 0.66955 of the still drum's width across a station either side, the geometry's 0.66956; at the middle the geometry's slope is exactly (d + a) / 2d |
| `--afterimage` | Persistence 100 ms: each frame keeps **0.8465** of the last, exp(−T/τ), to the half-float afterimage's 2e-3, and the eye sees the whole flash, 0.998 of it on this GPU (which truncates each half-float store) and 1.00000 on the software renderer |
| `--alpha`, `--state` | the disc and a black background are opaque and the clip behind keeps its alpha; after 40 draws from a clean host, the viewport, program, buffers, framebuffer, blend, scissor, clear colour, colour mask and eight texture units come back. `--glstate` (below) dirties all of it, through InitGL and DeInitGL too |
| `--instant` | from v0.1.1: each instant drawn three times, as Resolume does, against drawn once, in six looks (the defaults, Persistence under a 30 Hz strobe, a hand-spun disc pushed by onsets, Fire Only with presses, 157 Hz through 200°, the drum with Persistence) at both rasters: **0 of 90** frames differ, to the bit (v0.1.0: 85 to 89 of 90), and the frame count, flashes, disc angle and prints agree. Room Light moved between two draws of one instant shows on the second as if moved before it, with Persistence too |
| `--clock` | from v0.1.1: SetTime in milliseconds an hour in, as Resolume sends it. The vote settles on milliseconds by frame 4; a 30 RPM motor turns the same every frame, the switch's frame included, to **2e-12 rad** (v0.1.0 stood still for it); Sync on Eighth Beat at 240 BPM fires **20 of 20** flashes with the disc at each within **5.2e-7 rad** of the first's place (v0.1.0: 19, and 0.37 rad out); three draws an instant during the vote change nothing |
| `--follower` | from v0.1.1, no GL: every frame followed by one of no length, the onset detector fires 20 times for 20 kicks, its level and kick unmoved (v0.1.0: 36 onsets, the hi-hats firing) |
| `--glstate` | from v0.1.1: a host's GL state with every piece dirtied (its program, vertex array and buffers, textures on four units, both framebuffers, blend, depth, scissor, culling, a colour mask without alpha, pixel-store values and a short pixel-unpack buffer bound) comes back unchanged from InitGL, 30 draws and DeInitGL, with Persistence off and on; no draw fails and **0** frames differ from a clean host's. Under v0.1.0 every frame differed, InitGL lost the vertex array and buffer, draws lost the host's program, textures and read framebuffer, and with Persistence on all 30 draws failed |
| `--keyed` | from v0.1.1: a flat keyed clip printed on the cards at six alphas reads as print over bare stock (transparent 0.5000, the stock's own), worst **8.7e-5** (v0.1.0: transparent printed black, worst 0.57 off); opaque prints unchanged |
| `--diag` | from v0.1.1: the first constructor in **16 µs** (bound 1 ms), no log folder made; InitGL makes it with mkdir(2) under a path with a quote, a space and a `$`, and the log is written (v0.1.0: no folder, no log) |
| Repeat draws | from v0.1.1: four films of 90 frames at 160×90 (the defaults, Persistence under a Rate strobe, a hand-spun disc pushed by onsets, the drum with Persistence) drawn three times an instant are **byte for byte** the films drawn once |
| `--negative` | **17** deliberately wrong models, **17** caught |
| mutation | **13** one-character mutants of the shipped GLSL and C++, **13** caught |
| `tools/sweep.py` | all **22** controls it can move measurably change the picture; the 23rd, Audio, is the input Threshold is swept through |
| shaders | all 5 compile through `glslc`, not merely through Apple's driver |
| the bundle | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs; `oxbow` reports `SW Zoetrope` / `ZT01` / `effect` and renders 120 frames through `plugMain` |
| Arena presets | from v0.1.1: the preset XML compiled in is what `presets/arena.json` says (the preset kit's `build . --check`) |

The v0.1.1 checks have no negative controls of their own: each was run against v0.1.0's code
and failed it, as the figures in brackets say. Comparisons of one instant are to the bit on
the GPU; on the software renderer two rigs drawing the same instant once each already differ
by a float ULP or two (2.4e-7), so there they allow 1e-5.

Render cost, GPU time by `GL_TIME_ELAPSED`, median of 120 frames after a warm-up, on a
GPU shared with other work, so the small numbers wobble: at the defaults, **0.08 ms** at
720p, **0.12 ms** at 1080p and **0.60 ms** at 4K (0.28, 0.33 and 1.05 ms of wall time).
The worst case I could think of, a 150 Hz strobe of 20 ms flashes on a disc at 600 RPM in
room light, with Persistence: **1.9**, **3.6** and **8.9 ms**, which at 4K is over half a
60 fps frame. The drum at 600 RPM with Persistence: **1.2**, **1.2** and **3.8 ms**. macOS
figures only.

### In Resolume Arena, on Windows

v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).

v0.1.0, in **Resolume Arena 7.27.1 on Windows** (win-lab: Mesa llvmpipe, software rendering, no GPU, no sound device): the x64 build loads, registers as `SW Zoetrope` (`ZT01`, an effect) and renders, and passed all 9 of the fleet's Arena checks that can run there, twice. All 29 controls (Arena's Opacity and the plugin's 28) match their declarations and Arena's log stays clean. Held under a locked 157 Hz strobe with Persistence, so the cards stand still between the gate's grabs, 18 controls measurably changed the picture in the first run and 19 in the second. Push and Print At came back too close to call both times, and Friction once: Push and Friction only act on a hand-spun disc in motion, and Print At only moves the small print-head marker over a still clip. Audio and Threshold need sound, which that machine hasn't got. Software rendering says nothing about a GPU or about speed. The expectation is plugin-bench's `arena/expect/zoetrope.json`.

### Not established

**In Resolume on macOS it's only been driven through Arena's REST API** (above): it loads,
and its presets list, recall and draw as stills. Everything in the table was compiled,
rendered and measured offline against the plugin's own class in a headless CGL context, plus
an `oxbow` load; v0.1.1's fixes are proven there against what Resolume does, not watched in
Resolume. I haven't seen the disc turn in Arena's own window, how Trigger follows Arena's
transport on real hardware, or what Resolume's FFT does to the onset detector: nobody has
measured what Resolume's bins carry, so Threshold's scale is a guess.

A card is printed with the frame of the clip the host hands over on the frame its centre
passes the head, so a print is up to a frame later than the moment it stands for. The
drum's hand-spun disc is inverted on a 16-piece table across the exposure, which is close
but not the closed form. AGENTS.md lists every approximation.

There's a [user guide](docs/USER-GUIDE.md). No OpenFX port, and no Preset control: the
presets are Resolume's own menu's (above). The browser demo is below.

## Build

macOS (universal: Apple Silicon and Intel):

```bash
git clone --recurse-submodules https://github.com/stoatworks-labs/zoetrope
```

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
cmake --install build
```

The last one copies `Zoetrope.bundle` into `~/Documents/Resolume Arena/Extra Effects`.
Restart Arena and it's under Effects as **SW Zoetrope**.

Windows needs Visual Studio 2022 and vcpkg (for GLEW); see `.github/workflows/ci.yml`.

## Building and testing

```bash
tools/verify.sh
```

That's the whole lot: a fresh universal build, every check at two rasters and on the
software renderer, the negative controls, the mutants, the sweep for dead controls, the
bundle's architecture and plist, an ad-hoc signature, a host's view of it through
`oxbow`, the pipe's frame format, films drawn once and three times an instant, the Arena
presets and the render cost. `CLAUDE.md` lists the checks one by one.

Render a frame of your own:

```bash
./build/zttest --out /tmp/zoetrope.png --frames 152 --set "Slip=0.49" --set "Trigger=Eighth Beat"
```

Add `--repeat 3` to anything to draw each instant three times, as Resolume does.

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under `presets/arena/`,
which is committed and compiled into the plugin, and `tools/verify.sh` checks it is current.

## Browser demo

**<https://zoetrope-demo.stoatworks-labs.com/>** runs the plugin itself, not a port of it:
`source/Zoetrope.cpp` and everything it calls (the disc, the strobe, the cards, the
parameter table), with the FFGL SDK classes it uses, compiled unmodified to WebAssembly by
`demo/tools/build-wasm.sh` (emscripten) and drawing with its own GLSL in WebGL2. The panel
is read back from the plugin's own declarations. The page is the host, and a thin one: its
tempo is a BPM clock it keeps itself (a Host BPM field, 120 to start with), handed to the
plugin as Resolume hands over its transport; there's no audio, so Trigger Onset never fires
and Fire is a button; the clock is the browser's; the clip is generated in the page; and
four GL entry points are translated for WebGL2 (`demo/wasm/gl_shim.cpp`). I haven't
compared it with `zttest` pixel for pixel. `tools/verify.sh` fails if `demo/shaders.js` or
any input of the `.wasm` has drifted from `source/`. Resolume's preset menu isn't there: the
wasm links a stub in place of the preset installer, and the page keeps presets of its own.
It's a demo, not the plugin; the page lists everything it doesn't reproduce.

## License

MIT. See [LICENSE](LICENSE) and [ATTRIBUTIONS.md](ATTRIBUTIONS.md).

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->
