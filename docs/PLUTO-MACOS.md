# Pluto on Apple Silicon — development build

Pluto targets Apple Silicon and macOS 12 or later. Check the deployment target
of each development build before installing it on an older Mac.
New projects use `.pluto`. Open a legacy `.vamp` project from the Session menu
and use Save As to create a separate copy. Keep the original media folders
next to the project when moving it from another computer.

The app stores projects in `~/Documents/Pluto` and settings in
`~/Library/Application Support/Pluto`. At startup it can copy existing settings
and the plug-in catalog from the previous installation if those files are missing.

## Native components

- ARM64 C++ audio rendering and parallel DSP workers.
- Core Audio output, recording, device rate/buffer negotiation and multichannel input.
- CoreMIDI input/output with stable endpoint IDs and USB reconnect detection.
- Native ARM64/universal VST3 and VST2 `.vst` bundles, with Cocoa plugin editors.
- Audio Unit instruments and effects via the native macOS host.
- Quartz/CoreText rendering of the existing workstation, using Cockos SWELL for controls.
- Forty-seven renamed Pluto effects retain their saved parameter and project IDs.
- Realistic Pluto artwork with the natural Tombaugh Regio heart, in PNG/ICO/ICNS.

For projects made with Windows `.dll` plug-ins, install the corresponding native
Mac versions and relink missing plug-ins. Projects retain MIDI, arrangement and
missing plug-in state for recovery.

## Build

Install Xcode Command Line Tools, CMake 3.24 or newer and pkg-config.
Run all three steps on an Apple Silicon Mac to include the encoder and workers.

```sh
bash packaging/macos/build-codecs.sh
bash packaging/macos/prepare-runtime.sh
bash build-macos.sh
```

The encoder is built from the pinned codec source archives in `dependency-sources`.
Python is a separate, relocatable ARM64 runtime. Stem dependencies are installed
inside that runtime. System Python is unchanged. Set `PLUTO_WITH_STEMS=0` when
preparing a small importer-only runtime. Stem model downloads use the writable
user data folder. The macOS stem worker currently uses CPU processing.

The PKG installer and SHA-256 checksum are in `dist/macos-arm64/`. The installer places Pluto.app in /Applications.
Development builds use an ad-hoc signature by default. Set `PLUTO_SIGN_IDENTITY`
to select a signing identity. Notarization requires a separate step.

## Digitakt MKI and Digitone MKI / Overbridge

Install Elektron's official macOS Overbridge package, including its engine and
the native VST3 plugin. Configure each device for Overbridge USB operation as
described in its Elektron manual. Confirm the device appears in Overbridge Control Panel.

In Pluto, scan `/Library/Audio/Plug-Ins/VST3` from the plugin browser and load the
Digitakt or Digitone VST3. Pluto activates the plugin's reported audio outputs
and creates mixer return tracks for its additional outputs, grouped with the source.
The plug-in supplies the output names and channel counts.
Each return has its own fader and effects. Routing is saved in the project.
The source starts at zero volume and the Main Mix return is muted to avoid
doubling the device mix and its individual outputs. Solo Main Mix to audition it.

The source provides host tempo, playback/loop position, continuous sample time and
monotonic system time. Hardware sync, reconnect behavior and measured latency
still require a real device test. This integration uses the official Overbridge
plugin and engine. Install the Elektron driver separately.

See [Elektron's Overbridge downloads and compatibility information](https://www.elektron.se/support-downloads/overbridge).

## Manual checks on your Mac

1. Open the app, switch all main editors, resize panels and inspect controls on Retina.
2. Select a Core Audio device. Test 44.1/48/96 kHz and supported small/large buffers.
3. Allow microphone access, assign an input, arm one track and record into the playlist.
   Input pairs belong to the selected Core Audio device. For separate input/output
   devices, use the Audio MIDI Setup button to create a native Aggregate Device.
4. Connect a USB MIDI controller. Check notes, sustain, transport and reconnect.
5. Load a native VST3, VST2 and Audio Unit. Open, resize and close their editors.
6. Connect Digitakt MKI and Digitone MKI. Verify each separate output and transport sync.
7. Save and reopen a project. Reorder source and return tracks and verify routing.
8. Export WAV, MP3, FLAC, OGG, AAC, Opus and AIFF. Import a project and run stem separation.

The automated core tests use a real native multi-output VST3 fixture. Passing them
does not replace these Core Audio, USB and Elektron hardware checks.
