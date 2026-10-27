# VampDAW Alpha 0.4.20 — Obsidian Precision

## Interface

Buttons use the approved Obsidian Precision design: matte graphite surfaces, a thin edge, restrained highlights and a filled accent for selected controls. The shared painter covers the main workspace, editor tabs, transport, mixer, effect slots, generators, Sample Lab, Blood Stems, settings and native Vamp effect controls. Pure transport symbols are drawn as sharp geometry rather than font-dependent glyphs.

Normal, hovered, pressed, selected, disabled and keyboard-focused controls are visually distinct. Existing themes, custom accent colours, keyboard interaction and animation OFF settings are retained. Hover effects use finite transitions; no blur, animated textures or continuous button timers are introduced.

BAR, BEAT, TICK and BPM share the same value and caption baselines. Position fields use padded monospaced numbers. BPM keeps a fixed width and font size for integer and fractional values. Tempo wheel and right-click exact entry remain available.

## Playlist audio

The existing exact waveform renderer is retained. Stereo extrema, quiet-sample normalization, zoom-dependent detail and track-height scaling use the same implementation as 0.4.19. Decorative waveform bars from the design preview are not used in the application. No audio processing or project format changes are part of this update.

## Проверка

Проверки интерфейса запускаются через `--obsidian-ui-check`, `--hover-ui-check`, `--playlist-waveform-check`, `--playlist-clip-check` и `--editor-resize-check`. Итоги текущей сборки — в `verification-0.4.20.json`.

The alpha remains unsigned. Commercial third-party plugin interfaces retain their own designs.
