# VampDAW 0.5.0 alpha — workstation update

## Automation / Автоматизация

- **Auto** in Playlist overlays the active automation lane on the selected track. Choose the parameter, then use Points, Draw, Line or Erase. The Automation window uses the same controls and shows audio waveforms or pattern notes behind the curve.
- **Quantize** snaps a hand-drawn curve to the selected **Grid**. **Strength** blends between the original timing and full quantization, from 0% to 100%. Undo restores the original stroke. Right-click erases; Delete removes the selected point.
- **BPM** opens drawn tempo automation. Tempo ramps affect playback and audio export; MIDI export approximates ramps with timed tempo events. Older projects keep their original stepped tempo changes.
- **A / Automation: READ** on a mixer channel enables or suspends that channel's automation lanes.

**RU:** Кнопка Auto показывает линию поверх выбранной дорожки. Рисуйте мышью, затем выберите сетку и силу и нажмите Quantize. Те же инструменты доступны в большом окне. Кнопка BPM включает рисование темпа. Кнопка A в микшере включает чтение автоматизации канала.

## Playlist

- Separate horizontal and vertical zoom controls with percentage indicators; independent waveform display magnification never changes audio gain.
- Grid lines end at the last created track. Selected clips remain visible when narrow. Moving clips displays a vertical line at their start.
- A timeline range can be resized from either edge or moved from its body. Click its body to disable or enable it; disabled ranges turn grey. Right-click clears it. Explicit render-range export remains available for a disabled playback range.
- Drag empty space for a clip marquee; Shift-marquee selects complete tracks. Delete removes selected tracks in one undo transaction. Use Paint or double-click empty space to place a pattern; drag a clip's title to move it.
- Track headers always expose Mute, Solo and REC. Taller headers also show volume and pan.
- Settings → Playlist tools configures visible tools and one or two tool rows.

**RU:** Диапазон сверху можно тянуть за любой край или перемещать целиком. Щелчок внутри включает/выключает его. Shift + рамка выделяет дорожки, Delete удаляет выбранную группу. Для установки паттерна используйте Paint, двойной щелчок или перетаскивание. Масштаб волны меняет только отображение.

## Mixer / FX

- Round pan controls, dB markings, separate L/R meters, mono mode, smooth meter ballistics and green / amber / red signal zones.
- **+ Bus** routes selected channels into a new bus; **+ Aux** creates a bus with sends while retaining the original outputs. Existing graph validation prevents routing cycles.
- Each channel, including Master, has a dedicated **EQ** preview. Open it for the large seven-band Blood EQ display; the strip EQ precedes insert effects and has no processing cost while disabled.
- Insert chains have no fixed 16-effect limit. Long racks scroll; Hide collapses them to their current effect count. Deleting an effect keeps its numbered slot empty, preserving the positions and automation of later effects. Click an empty slot to refill it.
- Enabled effect tiles are coloured; bypassed tiles are grey. Effects can still be reordered by dragging.

**RU:** + Bus объединяет выходы выбранных каналов, + Aux создаёт посылы в новую шину. EQ встроен отдельно от списка эффектов. Ограничение 16 FX снято; удаление оставляет свободный слот. Hide скрывает список и показывает число эффектов.

## Workspace / performance

The control bar groups transport, musical position, tempo, playback modes and project controls. Undo / Redo stay beside the editor buttons. Piano roll has a continuous horizontal Key size control for vertical key sizing.

Undo and Redo no longer evict project steps at a fixed count. Effect editor histories also have no fixed step count. Available history is naturally bounded by computer memory; plug-in state changes are grouped after a short idle interval.

The app reuses its drawing buffer, bounds hover invalidation, caches EQ response calculations and coalesces project compilation during drags. Warp audio is recalculated in the background after tempo edits; its progress appears in the footer. The DSP scheduler dispatches active channels and adapts worker wake-ups to block size while retaining the all-core option.

## File compatibility

The new project schema is **10**. This release reads project versions 1–10, including older two-value tempo points. Projects saved with the new format require this release or later. Keep a copy of important projects before opening them in an alpha release.

## Functional references

Design and interaction references: [Apple main window / control bar](https://support.apple.com/guide/logicpro/logic-pro-main-window-lgcp2a07a994/10.7/mac/11.0), [Apple bus groups](https://support.apple.com/en-asia/guide/logicpro/lgcp8e8310ed/10.7/mac/11.0), [FabFilter EQ display interactions](https://prod.fabfilter.com/help/pro-q/using/eqdisplay). VampDAW retains its own code, artwork and Obsidian Precision styling.

Verification results are recorded in `verification-0.5.0.json`. CPU measurements describe the included test projects on this PC; they are not a universal CPU comparison against other DAWs or a validation of every third-party plug-in.
