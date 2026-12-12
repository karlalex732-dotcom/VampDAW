Pluto 0.6.0 alpha · Karsei

Pluto opens existing .vamp projects. On Windows, it reads the existing VampDAW
projects and settings folders. On Apple Silicon, put copies of your .vamp
projects and any associated audio in an accessible folder before opening them.

Mixer sidechain: select the source channel, right-click the destination arrow,
then select “Sidechain to this channel”. Drag the knob above that arrow to set
the send amount. In the receiving compressor, select the external sidechain input.

The Windows installer includes audio codecs and the optional Nova Stems engine.
The macOS notes in docs/PLUTO-MACOS.md cover native plug-ins and Elektron Overbridge.

Build from source on Windows with .\build.ps1 -NoCopy -OutputName Pluto.exe after
preparing the pinned dependencies described in packaging/SOURCE-BUILD.txt.
The macOS equivalent is documented in docs/PLUTO-MACOS.md.
