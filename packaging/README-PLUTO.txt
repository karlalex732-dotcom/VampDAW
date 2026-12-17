Pluto 0.6.0 alpha · Build 612 · Karsei

Windows 11 x64

Close Pluto before installing. The installer uses your Windows account.
Choose Full installation to include Nova Stems and its two local models.
You can leave out Nova Stems and still import projects and export audio.
Install third-party plug-ins and your audio interface driver separately.

Open or save projects as .pluto files. The Windows installation keeps project
data under Documents\Pluto and settings under %LOCALAPPDATA%\Pluto.
When moving a project to another computer, copy the .pluto file together with
its assets folder. Include any external audio files and keep their positions
relative to the project. Test the copy before removing your original.

To set up sidechain routing, select the source channel and right-click the
destination arrow. Choose “Sidechain to this channel” and drag the knob above
the arrow. On the receiving compressor, choose its external sidechain input.

Source and licenses

The installer includes Sources\Pluto-0.6.0-source.zip, LICENSE.txt and
THIRD_PARTY_NOTICES.txt. For Apple Silicon, see docs/PLUTO-MACOS.md.

To rebuild on Windows, extract the source archive to a short path without
spaces and open PowerShell there. Use the versions in packaging/dependencies.json.

1. Extract the Windows x64 Zig 0.15.2 archive into tools\zig-x86_64-windows-0.15.2.
2. Run .\build-codecs.ps1 to prepare the encoder from the included codec
   sources. This step downloads the pinned build tools if required.
3. Create tools\ffmpeg\bin and copy work\codec-prefix\bin\ffmpeg.exe there.
4. Run .\build.ps1 -Tests and then .\build.ps1 -NoCopy -OutputName Pluto.exe.
5. To build the installer, prepare the optional CPU runtime with Python 3.12,
   tools\stems\requirements-lock.txt and packaging\prepare-stem-runtime.py.
   The build environment belongs in tools\stem-build-env. Place the two model
   files listed in packaging\stage-release.py in tools\stems\models\hub\checkpoints.
   With Inno Setup in tools\innosetup, run .\build-pluto-installer.ps1.
