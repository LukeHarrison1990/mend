# Changelog

All notable changes to Mend. Versions follow [Semantic Versioning](https://semver.org/);
while below 1.0, minor versions may change plugin parameters.

## 0.10.7 (2026-12-10)

### Changed
- Voice: five more microphone profiles are now built from the maker's
  published frequency response instead of estimated: RØDE NT1 (5th
  generation), RØDE PodMic (at its 100 mm speaking distance), RØDE
  NT-USB, Blue Yeti Nano (cardioid) and Samson Q2U (whose chart is flat,
  so its profile no longer changes the tone). The README lists the
  sources. Only the Samson G-Track Pro and Blue Yeti X remain estimates
  among the named models: their manuals give no chart.

### Fixed
- macOS: the editor's keyboard shortcuts (open, save, export, render,
  undo, select all) answered only to Ctrl; Cmd now works too.

## 0.10.6 (2026-12-10)

### Fixed
- macOS, Audio Units: the plugins didn't appear in Logic Pro's or
  GarageBand's plug-in menus on mono tracks. They only offered stereo
  in and out, and Logic lists an Audio Unit on a mono track only if it
  can run in mono. All of them except Centre Extract (which needs two
  channels) now run in mono as well as stereo.
- macOS installer: after an update, hosts could keep showing the
  previous version of the Audio Units because macOS cached the old list.
  The installer now makes macOS re-read it.

## 0.10.5 (2026-12-10)

### Fixed
- macOS, Audio Units: adding any Mend plugin as a realtime effect in
  Audacity crashed Audacity. When a host set the current preset, the
  plugin kept the host's preset name without holding a reference to it
  (and handed it back without one too), so by the time the plugin's
  state was saved the name could be freed or missing, and macOS stopped
  the host. The plugin now keeps its own reference.

## 0.10.4 (2026-12-09)

### Added
- Editor: an **About** button showing the version, the system and the
  processor it was built for (Apple silicon, Intel, x86-64, ARM64).

### Fixed
- macOS: resizing the editor or making it full screen still left the old
  drawing cut off in one corner. The drawing view only stretched with the
  window if the window was resizable when it was created, and the
  editor's window is made resizable just afterwards. It now always fills
  the window.
- macOS: the menu bar was empty when the editor or a standalone app was
  in front. AppKit put an empty menu in place before ours; ours (Hide,
  Quit, Minimize, Zoom) now goes in first.
- Editor: a long file name is shortened with an ellipsis rather than
  running under the buttons.

## 0.10.3 (2026-12-09)

### Fixed
- macOS: resizing or going full screen left the old-size drawing in one
  corner of the window, cut off, with the rest blank. The OpenGL surface
  now follows the window's size (the editor, the standalone apps and the
  plugin windows).
- macOS: the editor and the standalone apps now become the active app when
  they open, so they get the keyboard and the menu bar (it kept showing
  Finder), and they have a menu: Cmd+Q (which still asks about unsaved
  changes), Cmd+H and Cmd+M.
- macOS, Audio Units: a change in 0.10.2 could crash a host as a plugin
  window opened or closed (seen in Audacity). Screen-scale changes are
  now picked up at the next redraw instead, and a plugin no longer pushes
  its own size back to a host that resizes it.

## 0.10.2 (2026-12-08)

### Fixed
- macOS: the plugin windows, the standalone apps and the editor now follow
  the scale of the screen they are on. The scale was read once, from the
  main screen, so on a Retina Mac with an ordinary external monitor (or
  after moving a window between them) the layout could be the wrong size,
  shifted and cut off.
- macOS, Audio Units: when the host resizes a plugin window (Logic does),
  the plugin now resizes with it, instead of staying the old size in the
  top-left corner and being cut off when the window was smaller.
- Plugins: a window that isn't the interface's own shape now shows it
  centred rather than pinned to one corner.
- Plugins: parameter changes and a restored De-noise profile are now
  applied on the audio thread. Audio Unit hosts set them from their main
  thread while audio runs, and the two could collide (glitches, and a rare
  crash when changing Voice's microphone or character).
- Plugins and the editor: denormal numbers are flushed to zero while
  processing. Filters and reverb tails decaying to silence slowed Intel
  processors right down (one EQ took 55 times longer on silence after a
  click), which could overload the host.
- Voice and De-noise: the plugin window no longer reads the processor
  through a pointer it hasn't checked, which could crash in a host that
  runs the plugin and its window separately.
- macOS: the editor declares Retina support, opens no larger than the
  screen, and the Mac builds are ad-hoc signed.

### Added
- The Mac build now runs Apple's Audio Unit validation (auval) on every
  plugin, as Logic does before showing one.

## 0.10.1 (2026-11-24)

### Fixed
- Editor: a long file name no longer runs out of the "Save changes?" box.
  Titles and messages in the editor's question boxes now wrap, and the
  box grows to fit.

## 0.10.0 (2026-11-23)

### Added
- De-noise: a **Voice** mode, using DeepFilterNet3 (a small, discriminative
  neural network for full-band speech, MIT/Apache-2.0). It removes steady
  and changing noise from speech with no profile to learn: on a 120-clip
  test set it removed about 33 dB of noise in speech pauses, against about
  17 dB for the existing mode. Mend runs it with its own C++ code (no
  machine-learning library); the weights are built in (about 4 MB).
  Reduction runs from 0 dB to Full. In the plugin, the standalone app and
  the editor. The existing mode is now called **Any sound**.
- A De-noise benchmark in `tools/bench`: scripts that build a 138-item
  test set (speech and music in ten kinds of noise), process it and score
  it (SI-SDR, PESQ, STOI, DNSMOS, noise reduction and a measure of musical
  noise), plus `mend-denoise`, a command-line De-noise for WAV files.

### Changed
- De-noise **Any sound** has a new engine. It estimates the signal-to-noise
  ratio with temporal cepstrum smoothing, so chance peaks in the noise
  don't become "musical noise", and Adaptive now uses a
  speech-presence-probability noise tracker that follows changing noise.
  On the benchmark, with a learned profile at the default settings, it
  removes about 3 dB more noise from speech and music than 0.9 with 13%
  (speech) and 33% (music) less musical noise, at the same PESQ and
  about 1 dB lower SI-SDR. **Smoothing** now sets that trade: at 100 the
  musical noise is almost gone (over 90% less than 0.9); at 0 the signal
  is kept closest. Existing settings load unchanged but sound different.
- De-noise's latency is now the same in both modes (about 40 ms at
  48 kHz), so switching modes doesn't shift the audio.

## 0.9.0 (2026-11-19)

### Added
- Audio settings in every standalone app: choose the input and output
  device from those the system offers, which input channels to use (a
  pair, or one input to both sides for a single microphone), the sample
  rate and the buffer size. Click the pill at the top of the window.
  Changes apply straight away, are saved, and are shared by all the Mend
  apps. If a chosen device is unplugged, the app carries on with the
  system default and switches back when it returns.
- Editor: an **Audio** button to choose the output device and buffer size.

### Changed
- Standalone apps now use miniaudio for their audio (WASAPI on Windows,
  Core Audio on macOS, PulseAudio or ALSA on Linux), like the editor. On
  Linux they still join JACK when it is running.

### Fixed
- macOS: the standalone apps were missing from the release (the
  Standalone folder was empty). They are now proper app bundles
  ("Mend Voice.app" and so on) with the microphone permission text macOS
  needs for audio input.

## 0.8.1 (2026-11-19)

### Changed
- Voice: the microphone profiles for the Shure SM7B and SM58, AKG C414 XLS,
  Electro-Voice RE20, Neumann TLM 103, AEA R84, Sennheiser MD 421 and
  MKE 400, Audio-Technica AT2020USB+, and Blue Snowball iCE and Yeti are now
  built from the manufacturers' published frequency-response charts (sources
  in the README). The remaining profiles are estimates and are now gentler
  (2 dB at most). The C414 profile is now named "AKG C414 XLS".

## 0.8.0 (2026-11-19)

### Added
- **Voice**, a new tool (plugin, standalone app and editor tool): one-step
  speech polish with Clarity, Smooth and De-mud controls, five characters
  and correction profiles for 28 microphones, from studio mics to USB mics,
  earbuds and phones.
- Installers: a Windows setup program and a macOS package, each showing the
  licence and letting you choose the editor, the standalone apps and each
  plugin format separately.
- Editor: projects (`.mend`) that keep the audio and every setting; Save
  (Ctrl+S) and Save As (Ctrl+Shift+S).
- Editor: asks whether to save unsaved changes before closing or opening
  another file.
- Editor: a slider blends the view from waveform to spectrogram.
- Controls under automatic control (De-hum's frequency while tracking,
  De-clip's threshold in auto mode) move with what was detected, in the
  plugins and the editor; editor tool cards show live meters while
  previewing.

### Changed
- Editor: files open in the background with a progress bar and Cancel,
  instead of freezing the window.
- Editor: scrolling large files is much smoother (the waveform is drawn
  once into an image wider than the view, at a quarter of the memory).
- Export WAV is now Ctrl+E (Ctrl+S saves the project).

## 0.7.0 (2026-11-18)

### Added
- Eight new plugins and standalone apps: De-crackle, De-ess, Breath Control,
  De-wind, De-reverb, Centre Extract, EQ and Leveler (VST3, CLAP, LV2, AU).
- Logo and app icon: embedded in every Windows `.exe`, in the macOS app
  bundle, and installed with a `.desktop` file on Linux; drawn in every
  tool's header.
- Release packaging (`scripts/package.sh`) and CI that builds release
  archives for Windows, macOS and Linux when a version tag is pushed.

### Fixed
- De-click now repairs clicks that fall within a few milliseconds of each
  other; before, such pairs could be mistaken for a transient and left in.

## 0.6.0
- Editor: spectral (box) selection; Spectral Repair; thirteen repair tools in
  the chain; fourteen utility modules (Gain, Normalize, Fade, Loudness, EQ
  Match, Phase, Mixing, Azimuth, Interpolate, Signal Generator, Trim Silence,
  Resample, Waveform Stats, Export Format with dither).

## 0.5.0
- Editor: spectrogram view (Mel, Log and Linear scales), smooth selection on
  4K screens, import of AIFF, Ogg Vorbis, Opus, AAC, ALAC and WMA.

## 0.4.0
- Mend Editor: open a file, waveform view, run several tools at once with
  live preview, background render, undo and redo, WAV export.

## 0.3.0
- Spectral De-noise. Sharp UI at any display scaling.

## 0.2.0
- De-hum, De-click, De-clip and De-plosive as plugins and standalone apps.
