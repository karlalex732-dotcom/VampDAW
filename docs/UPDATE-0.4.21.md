# VampDAW Alpha 0.4.21 — Obsidian preview fidelity

The button implementation now follows the approved Obsidian Precision preview directly:

- The default graphite fill, border, selected fill and accent are exactly `#24242d`, `#3b3948`, `#ba2e51` and `#e54870`.
- Flat surfaces replace the previous bevel. Labels use regular Segoe UI, with the preview's 13px / 11px hierarchy and consistent padding.
- Thirty-eight native vector icons use the same Lucide outlines as the approved preview. No image scaling, icon font substitution or SVG runtime is needed. ISC / MIT notices are bundled.
- Playlist and Piano roll tools are individual 27px icon buttons with 6px gaps. Shortcut letters move into hover hints; the keyboard bindings remain available.
- The Playlist toolbar adapts to narrow editors with compact recording and stretch controls. Dropdown arrows, transport, navigation and Save / Open icons use the same vector system.
- Active functional buttons use semantic colours: a dedicated ice blue for Freeze; green for playback and automation; orange for Mute and Stretch; yellow for Solo; teal for Monitor; blue for Loop, Snap, metronome and input routing. Record stays red. Tabs and tool selection retain the ruby accent. Disabled and inactive controls return to graphite. This is shared by mixer strips and the inspector, with contrast chosen against the actual button fill.
- Shared chrome also updates native dialogs, effects, mixer, generators and Sample Lab. Existing colour themes and the animation OFF setting remain supported.

Sidechain routes now show separate Source and Target cards, clear direction arrows, a larger Amount knob with a stable numeric value, one-click PRE / POST, an options menu and removal. Route controls keep vertical drag, wheel, Ctrl fine adjustment and double-click exact input. The panel adapts from one to three visible routes to preserve fader travel in short windows; paging keeps every link accessible.

Cinema adds finite panel and tab reveals, travelling title accents and embers, a sliding active-tab underline, click response rings and charge lines, parameter adjustment halos, richer hover outlines, keyboard feedback, a sequencer play column, an automation playhead beacon, live sidechain flow, scrollbar interaction accents and a loading progress glint. Native controls and Vamp effect hover use the shared Cinema outline. Effects use the existing FPS limiter; settled transitions request no continuous redraw. OFF disables them.

The exact Playlist waveform renderer and drawing primitives are unchanged. Waveform pixels are compared with the 0.4.19 reference at multiple track heights and zoom levels. Transport and BPM alignment from 0.4.20 is retained.

Verification: `verification-0.4.21.json`. This alpha remains unsigned.
