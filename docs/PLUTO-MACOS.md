# Pluto on Apple Silicon — development build

Pluto is the new name of VampDAW. The native macOS port targets Apple Silicon
and macOS 12 or later. This is a development build, not a hardware-validated release.
Existing `.vamp` projects and built-in effect identifiers remain compatible.
User projects are not renamed or rewritten by the rebrand.

## Native components

- ARM64 C++ audio rendering and parallel DSP workers.
- Core Audio output, recording, device rate/buffer negotiation and multichannel input.
- CoreMIDI input/output with stable endpoint IDs and USB reconnect detection.
- Native ARM64/universal VST3 and VST2 `.vst` bundles, with Cocoa plugin editors.
- Quartz/CoreText rendering of the existing workstation, using Cockos SWELL for controls.
- Forty-seven renamed Pluto effects retain their saved parameter and project IDs.
- Realistic Pluto artwork with the natural Tombaugh Regio heart, in PNG/ICO/ICNS.

Windows `.dll` plugins do not execute inside an ARM64 macOS host. Install the
corresponding native Mac versions and relink missing plugins. AU hosting is not
implemented. Projects retain MIDI, arrangement and missing-plugin state for recovery.

## Build

Install Xcode command line tools, CMake and pkg-config. On an Apple Silicon Mac:

```sh
bash packaging/macos/build-codecs.sh
bash packaging/macos/prepare-runtime.sh
bash build-macos.sh
```

The encoder is built from the pinned codec source archives in `dependency-sources`.
Python is a separate, relocatable ARM64 runtime. Stem dependencies are installed
inside that runtime; system Python is unchanged. Set `PLUTO_WITH_STEMS=0` when
preparing a small importer-only runtime. Stem model downloads use the writable
user data folder. The macOS stem worker currently uses CPU processing.

Output: `dist/macos-arm64/Pluto-0.6.0-alpha-macos-arm64.zip` and SHA-256.
An unsigned development build uses an ad-hoc signature. A public notarized release
requires the developer's Apple signing/notarization configuration.

## Digitakt MKI and Digitone MKI / Overbridge

Install Elektron's official macOS Overbridge package, including its engine and
the native VST3 plugin. Configure each device for Overbridge USB operation as
described in its Elektron manual. Confirm the device appears in Overbridge Control Panel.

In Pluto, scan `/Library/Audio/Plug-Ins/VST3` from the plugin browser and load the
Digitakt or Digitone VST3. Pluto activates the plugin's reported audio outputs
and creates mixer return tracks for its additional outputs, grouped with the source.
Output names and channel counts come from the plugin, rather than a fixed MKI map.
Each return has its own fader and effects. Routing is saved in the project.
The source starts at zero volume and the Main Mix return is muted to avoid
doubling the device mix and its individual outputs. Solo Main Mix to audition it.

The source provides host tempo, playback/loop position, continuous sample time and
monotonic system time. Hardware sync, reconnect behavior and measured latency
still require a real device test. This integration uses the official Overbridge
plugin and engine; no proprietary Elektron driver is bundled.

Official downloads and compatibility information:
https://www.elektron.se/support-downloads/overbridge

## Manual acceptance checks on the user's Mac

1. Open the app, switch all main editors, resize panels and inspect controls on Retina.
2. Select a Core Audio device. Test 44.1/48/96 kHz and supported small/large buffers.
3. Allow microphone access, assign an input, arm one track and record into the playlist.
   Input pairs belong to the selected Core Audio device. For separate input/output
   devices, use the Audio MIDI Setup button to create a native Aggregate Device.
4. Connect a USB MIDI controller; check notes, sustain, transport and reconnect.
5. Load a native VST3 and VST2 instrument/effect. Open, resize and close their editors.
6. Connect Digitakt MKI and Digitone MKI. Verify each separate output and transport sync.
7. Save/reopen the project; reorder source and return tracks and verify routing.
8. Export WAV, MP3, FLAC, OGG, AAC, Opus and AIFF; import a project and run stem separation.

The automated core tests use a real native multi-output VST3 fixture. Passing them
does not replace these Core Audio, USB and Elektron hardware checks.
