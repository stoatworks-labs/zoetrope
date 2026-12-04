# zoetrope

The clip's frames printed on the cards of a spinning disc, seen only in the light
of a strobe that fires on the music, for Resolume Arena/Avenue, as an FFGL
effect. C++/GLSL, CMake MODULE → universal `.bundle` (macOS) + Windows `.dll`.
MIT. ID `ZT01`, display name `SW Zoetrope`.

Read `AGENTS.md` before touching the exposure (the light segments and the time
taps), the disc's angle (it never reaches a float whole), the print head's
crossings, or the phase instrument the checks read angles with.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install to Resolume: `cmake --install build` (writes into Arena's Extra Effects)
- Render offline: `./build/zttest --out /tmp/frame.png` (the defaults at 120 BPM on the harness's bouncing ball, 150 frames in)
- The frame a flash lands on: `--frames 152` (the beat at 2.5 s is caught by the frame after it)
- List parameters: `./build/zttest --list`
- Set anything by name: `./build/zttest --set "Trigger=Eighth Beat" --set "Slip=0.49"`
- Press something later: `./build/zttest --at 100 "Fire=1"`; music in the Audio buffer: `--kicks`
- The harness's clips: `--clip look|number|split|white` (number prints the frame number as bars)
- Film: `./build/zttest --film 600 --size 1280x720 --script cues | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - out.mp4`
- A clip through it: `ffmpeg -i in.mov -vf fps=60 -f rawvideo -pix_fmt rgba - | ./build/zttest --pipe --size WxH | ffmpeg …`

## Verify
- Everything: `tools/verify.sh` (about ten minutes: fresh universal build, every
  picture check at 1280x720 and 320x180, again on Apple's software renderer, the
  negative controls, 13 mutants, the sweep, lipo, plist, ad-hoc signature,
  `oxbow probe` and `selftest`, the pipe, "Repeat draws", "Arena presets", the bench)
- **The disc**: `--drift` (the wrapped advance per flash), `--lock` (Slip 1 stands
  still for 100 flashes), `--delay` (frame numbers read off the cards),
  `--bearing` (no GL: the hand's closed form against RK4), `--hand` (the same, out
  of the picture, and the stop).
- **The light**: `--smear` (omega tau R, and where), `--energy` (a flash's light
  whatever its length; the room light's blur keeps the ring's light), `--alias`
  (what each frame's shutter catches), `--beat` (no GL: flashes on the beat and
  its subdivisions), `--audio`.
- **The drum**: `--drum` (the figures' centre lines against the ray geometry,
  and the squeeze against (d + a) / 2d).
- **The rest**: `--afterimage`, `--alpha`, `--resize`, `--state`, `--cues`, `--names`.
- **The host's ways** (v0.1.1, `tools/zttest/host.inc`): `--instant` (each instant
  drawn three times = drawn once, to the bit, six looks at both rasters; a control
  moved between two draws, with and without Persistence), `--clock` (SetTime in
  milliseconds an hour in: the vote, the switch's frame stepping one host frame, Sync
  still locked, no flash lost, repeats in the vote change nothing), `--glstate` (every
  piece of a host's GL state dirtied, a short unpack buffer bound, through InitGL, 30
  draws and DeInitGL, Persistence off and on: all handed back, the picture a clean
  host's), `--keyed` (a keyed clip prints over the card stock), `--diag` (run it ALONE:
  the first constructor under 1 ms and no log folder; InitGL makes it under a path with
  a quote), `--follower` (no GL: a frame of no length moves nothing in the onset
  detector). verify.sh runs the five GL ones with CHECKS (so on the software renderer
  too) and `--follower` with the no-GL checks; `--offline` includes it.
- `--repeat N` (any mode) draws every instant N times at one SetTime, as Resolume
  does. verify.sh's "Repeat draws" step hashes four 90-frame films at 160x90 drawn
  once and three times an instant: byte for byte. The Rig's `beforeDraw( frame, draw )`
  hook and its `timeScale` / `timeOrigin` are for `--instant` and `--clock`.
- Same-instant comparisons (`differingPixels`) are bitwise on a GPU and allow 1e-5 on
  the software renderer, whose two rigs already differ by 1-2 float ULPs (2.4e-7).
- The checks can fail: `--negative` (17 wrong models), `tools/mutate.sh` (13 mutants).
  The v0.1.1 checks have no negative controls: each was run against v0.1.0's sources
  (AGENTS.md, the traps).
- No dead controls: `python3 tools/sweep.py` (22 swept, all live; the 23rd,
  Audio, is the input Threshold is swept through; `--bare` lists the five that
  need a context).
- Render cost: `./build/zttest --bench`.
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout).

## Arena presets
- SW Zoetrope (`presets/arena/Video Effects/SW Zoetrope/`) has six, all Arena-only
  (there is no Preset control): Smooth Lock, Crawl Back, Kick Spin, Long Smear, LED
  Wall, Drum. Ledger `ZT01` (`arena_presets_embed(zoetrope_core … ZT01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Choices are by option NAME ("Eighth Beat", "Hand",
  "Drum"), looked up in `presets/arena-schema.json`. A control a preset doesn't name is
  written at its default.
- `keep`: Audio, Threshold (the operator's input), Stations (a new disc: every card
  back to bare stock, a hand-spun disc stops), Background, Mix, Opacity (Arena's). Fire
  is an event and is never stored; the About block is never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build (it reads the preset folder once, at startup). Kick Spin
  needs Audio: its still in `shots`, with no sound, is the bare disc in room light.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`; edit the master. The constructor calls `installBundled`, which
  writes only inside Arena/Avenue, once per process, and never deletes: keep preset
  names stable once shipped. The demo's wasm links `demo/wasm/arena_presets_stub.cpp`
  in its place.

## Notes
- **Nothing absolute reaches the GPU.** The disc's angle is kept reduced to
  [0, 2π) in double at each frame's start; the scene pass gets the reference
  angle as a whole number of stations plus a float fraction of one, and the turn
  across the exposure as a 17-entry table relative to it.
- **The exposure is a list of light segments**: the room light over the whole
  window, and each flash's overlap with it, solved in closed form on the CPU.
  The GPU averages the disc over a power-of-two set of time taps per segment,
  one per pixel of arc up to 64.
- **A card is printed in the host frame its centre crosses the print head**, with
  that frame of the clip; the crossing's moment is solved from the drive's closed
  form, not sampled. Prints live in a texture array, one layer per station, in
  linear light, and survive a resize.
- **The drum** (View Drum) is a branch of the scene pass (`kDrumFragment`): a ray
  per pixel meets the near and far walls, the slits passing the near point are
  solved from the angle table and its inverse, the far wall averaged over each
  slit's open turn. Steady light; the camera opened by the slits' duty cycle.
- **No trig in the GLSL.** A pixel's angle is `clockAngle` (arctangent by
  reduction and series), a card's frame `sinSeries`/`cosSeries` of an angle under
  π/4; `verify.sh` greps.
- All host parameters are 0..1 and mapped in `Controls.cpp`, except Stations
  (a real integer, 4–48) and Sync (a boolean); options hold the element index;
  Fire acts on the rising edge.
- GLSL reserved words (`patch sample input output filter common active half
  layout flat packed`, `noise1`–`noise4`) must not be identifiers; `verify.sh`
  greps for them.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no
  host can instantiate the plugin.
- `zoetrope_core` is an OBJECT library: the plugin registers itself from a
  file-scope constructor nothing references.
- The macOS build must be universal. Check with `lipo`, never the build log.
- `source/StoatworksAbout.h` and `ATTRIBUTIONS.md` are generated by
  stoatworks-backend's sync-about.py and sync-attributions.py: edit them there.
- Public at `stoatworks-labs/zoetrope`, released at v0.1.0 (2026-10-15); v0.1.1 is
  the Arena presets and the fixes for Resolume's habits (README Status).
- **A repeat draw moves nothing.** `RepeatDraw()` (the fleet guard: a host-time step
  under `kRepeatSeconds` 0.0005, raw units until the vote settles, up to
  `kMaxRepeats` 8 in a row) runs before `UpdateClock`: no clock, vote, audio, strobe,
  disc or print; a press waits for the next real frame. With Persistence on a repeat
  RE-FOLDS the same exposure from the untouched buffer, never just shows the
  afterimage (see AGENTS.md).
- **The frame the unit vote settles on steps one host frame** (`clockOffset` carries
  the plugin's clock on from the wall's). It used to be a frame of no time.
- `HostGLState` (GLState.h) wraps InitGL, ProcessOpenGL and DeInitGL. The log folder
  is made with mkdir(2) in InitGL, never through a shell, and `diag::init` is never
  called from the constructor except through `presetLog`, the preset installer's
  logger. (The About buttons' `std::system`, which opens a browser on a press, stays.)

## Browser demo
- `demo/` is https://zoetrope-demo.stoatworks-labs.com (Cloudflare Worker
  `zoetrope-demo`, a ROUTE in `wrangler.toml`, which needs a proxied AAAA 100:: record
  made through the API before the first deploy -- the zone's custom domains are full,
  and without the record the page is dark with a green deploy). By hand:
  `cf-run npx wrangler deploy`.
- It runs the plugin's C++ as WebAssembly, COMMITTED (`demo/zoetrope-core.{js,wasm}`):
  after changing anything in `source/` (a header too), rerun `demo/tools/build-wasm.sh`
  (needs emscripten, `em++`); verify.sh fails until you do (`demo/wasm/inputs.sha256`).
  An edit to `demo/plugin.js` doesn't stale it. The wasm links
  `demo/wasm/arena_presets_stub.cpp` (an empty `installBundled`) in place of
  `source/ArenaPresets.cpp`.
- `demo/shaders.js` is GENERATED, pieces and `ASSEMBLY` order both: after changing
  `source/Shaders.cpp` run `python3 demo/tools/check_shaders.py --write`.
- `demo/wasm/glue.cpp` is the host (it sends SetBeatInfo from the page's BPM clock and
  never writes Audio); `demo/wasm/gl_shim.cpp` is what WebGL2 needs translated (see
  AGENTS.md). `demo/vendor/` is the shared kit: never edit it, re-vendor with
  `STOATWORKS_ROOTS=~/dev stoatworks-backend/resolume-demo/sync.sh zoetrope` (this
  repo is not on sync.sh's list yet).

## Not done yet
- In Resolume on macOS only driven through Arena 7.29's REST API (v0.1.1: loaded, six
  presets listed, recalled exactly, drawn as stills; never watched moving). No host has
  played it any music. Windows: v0.1.0 gated in Arena 7.27.1, 9 of 9 twice; v0.1.1 on
  Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).
- No OpenFX port, no Preset control (the presets are Arena-only). The user guide is
  `docs/USER-GUIDE.md`.

## Diagnostics

`source/Diag.{h,cpp}`: log file only, no crash handler (this runs inside Resolume).

    ~/Library/Logs/zoetrope/zoetrope.YYYY-MM-DD.log
    %LOCALAPPDATA%\zoetrope\logs\zoetrope.YYYY-MM-DD.log

`ZOETROPE_LOG_DIR` overrides the folder. InitGL makes it (mkdir(2), a component at a
time); outside Resolume the constructor touches no disk (`--diag`). Inside Arena or
Avenue the first constructor writes the presets, and `presetLog` opens the log itself
so the installer's line isn't lost.
