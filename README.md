<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/logo/stereo_loom_dark_256.png">
  <img src="assets/logo/stereo_loom_light_256.png" width="96" alt="Stereo Loom logo">
</picture>

# Stereo Loom

Part of [Stereopticon](https://stereopticon.org): open-source stereoscopic 3D,
for every display.

<img width="210" height="276" alt="image" src="https://github.com/user-attachments/assets/9c5132f2-5673-4d70-82b9-5ea284c76aad" /> <img width="210" height="276" alt="image" src="https://github.com/user-attachments/assets/d8dcd576-908e-433a-bbd5-f5998231f833" />

A lightweight Windows tray app that shows stereo 3D on 3D displays: it weaves
for **Simulated Reality** displays (Samsung Odyssey 3D, Acer SpatialLabs, and
other LeiaSR / Dimenco panels), drives **Zondision** displays (the Zimo M1), shows
its 3D on the **abxylute 3D One** handheld, and
can output anaglyph, side by side, top and bottom, interleaved, HDMI frame-packed or
3D Vision 3D for glasses,
3D TVs and projectors on any display. Point it at your screen, a window, or a
floating "looking glass", pick the stereo format your content is in, and it
converts and shows it in 3D.

## Download

Get `StereoLoom.exe` from the
[latest release](https://github.com/Stereopticon-Org/StereoLoom/releases/latest).
It is a single file: no installer, nothing to unpack. Run it and it sits in the
tray.

From 4.1, Stereo Loom updates itself: when a new version is out, the panel's
banner (or the tray menu) offers **Install Now**, which downloads it, swaps it in
and restarts. Turn on **Get Betas** in the About popup to be offered the test
builds made from each change too (shown as, for example, "4.2 beta 14").

> **Stereo Loom was called SR Loom** (and `SRLoom.exe`) up to v3.1. It was
> renamed when it learnt to drive displays other than Leia SR ones, and its home
> moved from `effcol/SR-Loom` to
> [Stereopticon-Org/StereoLoom](https://github.com/Stereopticon-Org/StereoLoom)
> (the old links still lead here, and SR Loom's update check still finds new
> releases). Nothing is
> lost in the move: settings, profiles and the log are kept where SR Loom kept
> them (`HKCU\Software\SRLoom`, `%LOCALAPPDATA%\SRLoom` and `srweaver.log` beside
> the exe), so an existing setup carries straight over.

> **v4.0** is a single self-contained `StereoLoom.exe`. New in 4.0: the rename,
> and Display Outputs beyond Leia SR (Zondision, 3D Vision, anaglyph, side by
> side and top and bottom in half and full, interleaved, checkerboard, HDMI frame
> packing and Katanga). See `docs/releases/` for each release's notes.

## What it does

The LeiaSR weaver takes a **full side-by-side (SBS)** texture and produces the
lenticular, eye-tracked output. Stereo Loom captures your source, converts whatever
stereo layout it is in to SBS with a GPU shader, then weaves:

```
capture (screen / window)  ->  convert any stereo format to SBS  ->  weave  ->  present
```

### Stereo input formats
- **Side-by-Side** (Full / Half)
- **Top-and-Bottom** (Full / Half)
- **Interleaved** (Row / Column)
- **Checkerboard**
- **Anaglyph**, with several decode modes (Recovered Colour, filtered, half
  colour, mono) and a Custom colour pair you can pick from the picture
- **Frame Sequential** (temporal)
- **Pulfrich Effect** (time-delay or ND-filter)
- **Frame Packing**
- **Quilt** (a Looking Glass grid of views)
- **360°** VR video and pictures, 180° or 360°, Top-and-Bottom or Side-by-Side
- **RGB + Depth**: a picture beside its depth map. Each eye's view is drawn from
  the depth, and moving your head looks around the scene
- **Lytro Light Field** files
- **Katanga**: frames sent by a game or bridge over the Katanga shared-texture
  protocol
- **Automatic Detection** (experimental): Stereo Loom looks at the picture and works
  out the layout itself

### Display modes
- **Fullscreen**: weaves the whole SR display. The taskbar, the pointer and
  windows in front show through as cut-outs.
- **Window**: pick a window; the weave overlays and follows it.
- **Make active window 3D**: weave whatever window you are using (Ctrl+Alt+C).
- **Looking Glass**: a floating, draggable and resizable 3D viewport.

### Display outputs
Chosen in the Display Output section, below Stereo 3D Input. Everything before the output (the capture,
the stereo format, Gaussian Splats) works the same whichever is chosen.
- **Leia SR** (the default): the SR weave, eye tracked, for SR displays. Its own
  settings sit under it: the weaver (Direct3D 11 or 12), the anti-crosstalk
  method and strength, contrast, and, where the display maker's software is
  installed, the Acer SpatialLabs and Samsung Odyssey 3D switches.
- **Zondision**: Zondision's displays and glasses, through Zondision's SDK (needs
  Zondision's 3DS software installed). It uses the device picked in Zondision's
  own control panel. Its **Mode** list shows what is connected:
  - **Glasses-free (eye tracked)**: the display's own chip weaves, following your
    eyes. A Half Top-and-Bottom source goes to the display as it is where it has
    multiview firmware (no conversion), otherwise side by side.
  - **Multiview** and **Multiview (picture + depth)**: many views at once with no
    eye tracking, on displays with multiview firmware; 3D Strength sets the depth.
    Picture + depth takes an RGB + Depth source as it is.
  - **Shutter**, **Polarised** and **AR glasses**: Zondision's glasses, put into 3D
    for you (shutter glasses are experimental).
  
  The screen goes black for a moment while the display switches between 2D and
  3D, instead of flickering (Hide 3D Switch Flicker turns this off). The eye
  tracker drives Gaussian Splats and head tracking as the SR one does.
- **abxylute 3D One** (experimental): the
  glasses-free 3D handheld's own screen. There is no SDK for it; the
  **AstraDepth3D** that comes with it follows your eyes and weaves whatever fills
  the screen. It takes one layout, half side by side (anything else it makes 3D by
  AI, as a flat picture), so Stereo Loom turns every input format into that (top and
  bottom, anaglyph, interleaved, full side by side, Gaussian Splats and the rest),
  fills the screen with it and has AstraDepth3D turn its 3D on.
  1. In Display Output choose **abxylute 3D One**.
  2. Open the video or game and turn Stereo Loom on (Ctrl+Alt+W), or open the file in
     Stereo Loom itself. The 3D comes on with it. Full screen is best: a program that
     is not stays where it is, with black round it.

  The handheld's **3D switch** (or Ctrl+Up) turns both off and on again. The 3D
  goes off while another program is in front, and comes back after. The taskbar, the
  program's own menus (a right-click) and Stereo Loom's panel are drawn in both eyes
  over the picture, so they show whole and can be used as always. Start, and
  anything else that Windows keeps above every program, turns the 3D off while it is open.
  AstraDepth3D has shortcuts of its own on the controller while the 3D is on: right bumper
  with the D-pad **left** for side by side (what Stereo Loom shows), **right** for AI 3D,
  **up** and **down** for the depth of the AI 3D.
  **Hide Eye Tracking Light** takes away AstraDepth3D's green or
  orange mark at the top of the screen (Windows asks for administrator approval,
  and again each time Stereo Loom starts). AstraDepth3D looks at the picture
  when the 3D goes on, to tell side by side from flat; Stereo Loom shows it the
  same eye twice for that moment, so that it comes out side by side whatever is
  shown. If the 3D is ever made by AI all the same, turn on **Force Side by
  Side** under the setting: it puts Stereo Loom on AstraDepth3D's own list of
  side by side programs (`gamelist.json`, backed up first) and restarts
  AstraDepth3D, and Windows asks for administrator approval. On this output
  **Fullscreen** shows the program in front rather than the screen. **Window** shows the
  window picked in 3D where it is, and **Looking Glass** what is under a window of its
  own that can be dragged and sized, with the rest of the desktop flat round it and in use as always (at
  half its sharpness sideways, as everything on this display's 3D is). Finding 3D pictures
  on a web page by itself is not available: put the Looking Glass over one.
  **Head tracking** (OpenTrack, FreeTrack, TrackIR) and what follows the viewer
  (Gaussian Splats, light fields, RGB + Depth) use the 3D One's own camera, while its 3D
  is on. AstraDepth3D has where the head is but not how it is turned or tilted, so only
  X, Y and Z are sent, or those of them ticked in the panel; Ctrl+Alt+R makes where the
  head is now the middle. The panel's switch is grey while it waits for the 3D.
  Where AstraDepth3D is not found, it is plain
  **Side-by-Side** (Half) instead.
- **Anaglyph**: red / cyan, green / magenta or amber / blue glasses, on any
  display. Optimised (Dubois' matrices, least ghosting with red / cyan), Colour,
  Half Colour or Grey.
- **Side-by-Side** and **Top-and-Bottom**, Half or Full. Half squeezes each eye
  into half the screen, for a 3D TV or projector in its own 3D mode. Full gives
  each eye the display's whole resolution on a double-wide (or double-tall)
  display mode, as AR glasses and some projectors take it; Stereo Loom switches
  to that mode where the display offers it (a display already in one, such as
  glasses at 3840 x 1080, is left as it is).
- **Katanga**: the two eyes handed to [Katanga](https://github.com/bo3b/Katanga)
  over its shared-texture protocol (as wiz3D does), to view in a VR headset.
  Start Katanga first.
- **Row Interleaved**, **Column Interleaved** and **Checkerboard**: for passive
  (polarised) and DLP 3D displays.
- **HDMI Frame Packing**: for 3D TVs and projectors that take frame-packed 3D.
  Stereo Loom switches the display to 1920 x 2205 (or 1280 x 1470 for 720p)
  while the 3D is on, leaving the refresh rate to the driver, and puts it back
  after. If the display does not offer that size, add it as a custom resolution
  (NVIDIA Control Panel, AMD Software or CRU).
- **3D Vision**: NVIDIA's shutter glasses, through
  [NV3D-Lib](https://github.com/oneup03/NV3D-Lib) as wiz3D does it. Needs the 3D
  Vision glasses, emitter and a 120 Hz panel, an NVIDIA driver with 3D Vision
  (R425 or older, or a newer one with
  [Vision Restoration](https://github.com/oscardelatorre/VisionRestoration)), and
  "Set up stereoscopic 3D" on in the NVIDIA Control Panel.

Each non-SR output can go to any display (automatic: the Zondision display, the
3D One's built-in screen, or the primary), and **Swap Eyes** turns the eyes round for glasses or a display
that starts with the other eye. Without the SR Platform installed, Stereo Loom
starts with anaglyph (or Zondision, where a Zondision display is found, or
abxylute 3D One, where AstraDepth3D is installed).

### Weaving options
- **Weaver**: the SR SDK's weaver on Direct3D 11 (the default) or on Direct3D 12
  (experimental). With Direct3D 12 a slow conversion no longer holds the 3D back:
  the picture for your eyes is redrawn every refresh.
- **Anti-Crosstalk**: a strength slider under Convergence reduces ghosting
  between the eyes. The method (the display's default, Off, Static or Dynamic) is
  in Settings, Advanced.
- **Straight to the display**: while the weave covers the whole screen with
  nothing showing through, Stereo Loom bypasses Windows' compositor, which shortens
  the time from the weave to the display. It switches back by itself when a
  cut-out is needed.
- **Light field** (experimental, for Quilts and RGB + Depth): shows many views at
  once with no eye tracking, so the camera stays off and you move your head to
  look around. The picture is softer than tracked 3D, and the area you can move
  in is set by the lens.
- **HDR** (experimental): when Windows has HDR switched on for the 3D display,
  the pass-through layouts (Side-by-Side, Top-and-Bottom, Interleaved,
  Checkerboard) are captured, converted and woven in 16-bit float, so
  brighter-than-white picture is kept.

### Profiles

Stereo Loom can remember settings per game, per program and per media file. Focus a
game that has a saved profile and Stereo Loom switches to the right stereo format
automatically; load an image or video and it remembers what you last set.
Profiles live in `%LOCALAPPDATA%\SRLoom\profiles.ini`, which is hand-editable.
The top of the file lists every setting, and Stereo Loom reads the file again by
itself when you change it.

### Head tracking output to games

Stereo Loom forwards the SR display's head pose to PC games as head-look input, so
flight sims, racing titles, and any TrackIR / FreeTrack / OpenTrack-aware game
gets head tracking from the SR camera with no extra hardware. Three output
protocols are broadcast together by default:

- **OpenTrack UDP** (`127.0.0.1:4242`): modern indie sims (some MSFS plugins,
  flight sims that support OpenTrack natively).
- **FreeTrack 2.0 Enhanced**: DCS World, Falcon BMS, IL-2, MSFS, X-Plane,
  Project CARS, Elite Dangerous, Star Citizen and others.
- **TrackIR (NaturalPoint NPClient)**: iRacing, FSX/P3D, ArmA, Codemasters
  racers and most serious sims. The NPClient.dll is embedded in StereoLoom.exe and
  extracted to `%LOCALAPPDATA%\SRLoom\NPClient\` on first launch, so no OpenTrack
  install is required. If OpenTrack is already installed and its registry entry
  points at its own NPClient, Stereo Loom defers to it.

The pipeline: filtered SR eye-pair midpoint (position) + SR head pose
orientation → OneEuro + OpenTrack-style Accela on rotation → per-axis
sensitivity / invert / offset → output fan-out. The pose is also masked to the
set of axes you choose (XYZ + Yaw/Pitch, XYZ only, Yaw/Pitch, 6DOF, or
Yaw/Pitch/Roll).

**The default mode is XYZ + Yaw/Pitch**: position plus look direction, the
format the broadest range of titles use (sims, racing, action games with
head-look). Position comes from the SR runtime's *filtered* eye-pair stream
(`SR::EyeTracker::create()`), not the raw head-pose tracker. That is the same
data SR-native head-tracked titles use (*The First Berserker: Khazan*, *Lies of
P*, *Stellar Blade*, *Hell is Us*), so the smoothness matches.

There is one small inherent quirk. The eye-pair midpoint sits a few centimetres
in front of the head's rotation pivot, so turning your head produces a small
position drift as the midpoint traces an arc. This is geometric (SR-native games
show the same artefact) and cannot be cleanly subtracted without bringing
rotation noise back. The XYZ-only mode is there for the rare case where this
matters.

Right-click the tray icon → **Head Tracking** to toggle the master switch, pick
individual protocols, and pick the output mode. The compact panel has a small
on/off toggle for one-click "release the camera": when all outputs are off, SR
Loom's SR context is destroyed entirely and the head-pose camera goes off
(unless the weaver itself is running, which keeps the camera engaged).

## Controls

Left-click the tray icon for the control panel; right-click for a quick menu.

- **Ctrl+Alt+W**: toggle weaving on/off
- **Ctrl+Alt+F**: switch between Fullscreen ⇄ Looking Glass
- **Ctrl+Alt+C**: make the active window 3D (press again to turn it off)
- **Ctrl+Alt+R**: recalibrate head tracking (snap the current head pose to centre)
- **Ctrl+Alt+[** / **Ctrl+Alt+]**: Convergence down / up a step
- **Ctrl+Alt+-** / **Ctrl+Alt+=**: Anti-Crosstalk down / up 5%

The last two pairs show the new value in the corner of the 3D picture for a
moment, so both can be set by eye with a picture filling the screen.

The panel has a compact mode (just the on/off switch and a status line) and an
expanded mode with the display, stereo-input and depth controls (Convergence,
Anti-Crosstalk), profiles and settings. The theme button in the header offers
Auto (follows Windows), Light or Dark, and remembers your choice.

## Requirements

- **64-bit Windows 10 (1903+) or Windows 11.** Older builds lack the
  screen-capture APIs Stereo Loom relies on.
- For a **Simulated Reality** display: a **current SR Platform runtime** installed
  (the SR Service must be running: it provides the `SimulatedReality*.dll`s and
  the eye tracking). An out-of-date runtime can be missing the modern weaver API.
- For a **Zondision** display: Zondision's own software installed and running.
- For the **abxylute 3D One**: its AstraDepth3D, which comes with it (and is on
  abxylute's download page), installed and running.
- For **3D Vision**: an NVIDIA card with the 3D Vision driver restored
  (Vision Restoration), and the emitter and glasses.
- For **Katanga**: Katanga running before the output is chosen.
- The other outputs (anaglyph, side by side, top and bottom, interleaved,
  checkerboard, HDMI frame packing) need nothing else: any display will do.

**Note on primary monitor:** Samsung and Acer both tell users to make the SR
display Windows-primary. That guidance exists because their *launchers*
(Reality Hub, SpatialLabs Go / TrueGame) open games on whichever display
Windows considers primary. **Stereo Loom does NOT need the SR display to be
primary.** It targets the SR panel itself through the LeiaSR SDK's display
rect, so you can run with the SR display as a secondary monitor (recommended on
Windows 11). See `docs/sr-non-primary-research.md` for the full rationale and
SDK-level evidence.

## Troubleshooting

- **A "fullscreen" game shows a frozen 3D image, doesn't update, or has no input.**
  Stereo Loom captures and overlays via Windows' screen-capture API, which can't see
  or draw over a game in **exclusive fullscreen**. Run the game in **borderless**
  (or windowed) instead. Most modern games default to borderless-flip anyway; only
  true exclusive fullscreen is unsupported. Games that gate their own 3D mode
  behind exclusive fullscreen can't be driven yet.
- **`CreateDX11Weaver ... could not be located`:** your **SR Platform runtime is
  out of date**. Update it (and make sure the SR Service is running).
- **`CreateDirect3D11DeviceFromDXGIDevice ... could not be located`:** your
  **Windows is too old**; update to a current Windows 10/11.
- **Windows Defender / SmartScreen flags it.** It is an unsigned app that
  captures the screen and draws overlays, which trips antivirus heuristics. This
  is a false positive. The source is here for review; you can "Allow on device",
  and the detection has been reported to Microsoft.
- **A yellow border around the captured area.** That is Windows' capture
  indicator. Stereo Loom asks the OS to hide it, but Windows only grants that to
  packaged apps, so it may remain.
- **Variable refresh rate (G-Sync / FreeSync) causes judder.** Stereo Loom captures
  the source and re-presents to the SR display, so the SR display's VRR ends up
  synced to *Stereo Loom's* present cadence and not the source game's. If the game
  runs below the SR display's refresh rate, you'll see judder. This is a
  fundamental limitation of capture-based mirroring on Windows: Sunshine,
  ShaderGlass, OBS and every other tool in this category have the same
  constraint, and the DXGI API that could fix it (`SetPresentDuration`) is
  explicitly restricted by Microsoft to internal panels. For best results, cap
  the game at (or just below) the SR display's refresh rate so VRR isn't engaged,
  or disable VRR on the SR display and run a clean integer multiple
  (e.g. 60 fps source on a 120 Hz panel).
- **RTSS (RivaTuner Statistics Server) causes stutter or drops.** RTSS hooks
  `IDXGISwapChain::Present` in every Direct3D app, which interferes with SR
  Loom's output. If you use RTSS, **add `StereoLoom.exe` to its exclusion list**
  (RTSS Settings → "Application detection level" → exclude, or per-process
  exclusion). OBS users use the same trick for the same reason.
- **Stutter you can't explain.** Switch on **Perf Log** in Settings, Advanced,
  reproduce it, and attach `srweaver.log` (next to `StereoLoom.exe`) to a report. The
  log records frame timings and what the SR runtime reported at the time.

## Releasing / running

The build is a **self-contained `StereoLoom.exe`**. The UI fonts are embedded
and the MSVC runtime is statically linked. The SR Platform runtime (which an SR
display's owner already has) is loaded only when present, so the exe also starts
on PCs without it. Zondision's DLLs (`ZimoAdapter.dll`, `3DS_SDK.dll`,
`jsoncpp.dll`) are carried inside the exe too, and unpacked to
`%LOCALAPPDATA%\SRLoom\Zondision` the first time a Zondision display is used.
Optional, beside the exe: the `neural` folder (ONNX Runtime, DirectML and the
depth models), for Gaussian Splats' trained matcher.

Releases are built by GitHub Actions (`.github/workflows/release.yml`) on a
self-hosted runner that holds the SDKs. Pushing a tag such as `v4.0` builds the
exe and attaches it to a draft release, with its notes from
`docs/releases/<tag>.md`; the tag must match `kAppVersion` in `src/Common.h`.

## Building

Requires Visual Studio 2022/2026 (Desktop C++) and CMake ≥ 3.21. The build is
**x64 only** (the SR Platform runtime only installs on 64-bit Windows).

> The `lib/` folder (the Leia SR SDK) is **not** tracked in git (another
> folder can be given with `-DSRLOOM_LIB_DIR=...`). Place the
> LeiaSR SDK locally at `lib/Simulated Reality/LeiaSR-SDK-1.36.2-win64`.
> For Zondision support, unpack Zondision's C SDK (from developer.zondision.com)
> into `lib/Zondision/3DS_CSDK_V<version>`. ZimoAdapter.dll is then built (and carried in the exe) with
> Zondision's evaluation key, which expires; a build with a key of your own reads
> it from `adapters/zimo/ZimoKey.private.h` (see `ZimoKey.example.h`), which is
> never committed. Zondision ask that app keys are kept inside the binary rather
> than published as text.
> For the 3D Vision output, put [NV3D-Lib](https://github.com/oneup03/NV3D-Lib)'s
> `include/NV3D.hpp`, `lib/x64/Release-MT/NV3DLib-mt.lib` and
> `external/nvapi/amd64/nvapi64.lib` in `lib/NV3D-Lib`; without them the build
> leaves 3D Vision out.

```powershell
cmake -B build/x64 -A x64
cmake --build build/x64 --config Release
# -> build/x64/Release/StereoLoom.exe
```

## Credits

- **[markleoryan79](https://github.com/markleoryan79)**: brought Katanga back into
  Stereo Loom's format list and built the
  [3D Slicer → Stereo Loom bridge](https://github.com/markleoryan79/3D-Slicer-Stereoscopic-Display-Extension/tree/SRLoomBridge),
  which sends stereo views of medical scans into Stereo Loom over Katanga. His work
  shaped Stereo Loom's Katanga receiver and auto-receive support.
- **[AlonBorodAHub](https://github.com/AlonBorodAHub)**: their
  [Odyssey Stereo Controls](https://github.com/AlonBorodAHub/Odyssey-Stereo-Controls)
  (MIT) worked out how to ask Samsung Odyssey 3D Hub to turn off its fullscreen
  "convert to 3D" popup and to put the preference back. Stereo Loom's Samsung 3D Popup
  switch (Settings, Samsung Odyssey 3D) works the same way.
- **[nautymac](https://github.com/nautymac)**: their
  [Flato3D](https://github.com/nautymac/Flato3D-SR) and
  [OnePad](https://github.com/nautymac/OnePad) (MIT) worked out how the abxylute 3D
  One's AstraDepth3D is told that a program is side by side already, and its
  hotkeys. Stereo Loom's abxylute 3D One output works the same way.
- **[oneup03](https://github.com/oneup03)**: [NV3D-Lib](https://github.com/oneup03/NV3D-Lib)
  (LGPL 2.1) drives the 3D Vision output.
- **[oscardelatorre](https://github.com/oscardelatorre)**:
  [Vision Restoration](https://github.com/oscardelatorre/VisionRestoration) brings
  3D Vision back on current NVIDIA drivers.

## Licence

MIT (see `LICENSE`). Third-party parts (Dear ImGui, NPClient, the 1 Euro
Filter, the **Inter** font, stb_image, Odyssey Stereo Controls, Flato3D, OnePad, NV3D-Lib, NVAPI) are listed with their licences in
`THIRD_PARTY_NOTICES.txt`. Links against Leia's **SR SDK** (MIT); the SR
Platform runtime must be installed separately. Zondision display support uses
Zondision's 3DS SDK, redistributed under the Zondision SDK and API Licence
Agreement (developer.zondision.com); it is not part of this repository.
