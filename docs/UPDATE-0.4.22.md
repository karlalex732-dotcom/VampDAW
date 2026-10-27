# VampDAW Alpha 0.4.22 — Compact workspace

The interface gives more room to music while keeping the Browser, inspector and working panels available.

- Undo and Redo now come immediately after Browser, before Playlist and the other editors.
- The main navigation contains Playlist, Piano roll, Sequencer, Mixer and Automation. **Studio** opens Sample Lab, Arranger, Night Desk and Project Pool. Existing keyboard shortcuts and the VIEWS menu remain available.
- The chevron beside Open folds the transport into a short row. Play, Stop, Record, position, BPM, Loop, motion, Song/Pattern, Open and Save remain visible. Click again to expand. The preference persists between launches.
- Shared editor headers have compact More, maximize and close buttons. Redundant workspace labels and unused heading gaps have been removed.
- Piano roll gains 80 logical pixels of note-grid height with the standard expression lane, plus another 36 with the compact transport. Existing manual editor sizes and pitch density remain respected.
- The mini mixer sits closer to the footer. Its M/S toggles have no frames, while active states retain their semantic colours and a small indicator. Fader travel increases by 17 logical pixels at the same dock height. REC, MON and Freeze toggles in the full mixer use the same borderless treatment.
- Inline automation, editor scrollbars and resize handles use separate rows. Header controls keep clear of pattern and zoom controls.
- Obsidian Precision materials and vector icons are retained. Freeze keeps its distinct ice-blue colour. Exact Playlist audio waveform rendering is unchanged.

Verification uses the real application painters and native window input conversion in hidden test windows, at several window sizes in English and Russian. It also covers persistent settings, editor resizing, loading-footer placement, semantic button states, sidechain, finite Cinema animations and waveform pixel comparisons. This is UI verification, not a new hardware or third-party plug-in compatibility certification.

## По-русски

Undo/Redo перенесены сразу после Browser. Основные редакторы остались на панели, а Sample Lab, Arranger, Night Desk и Project Pool доступны через Studio. Стрелка рядом с Open сворачивает транспортную панель в компактную строку с сохранением кнопок; положение запоминается.

Убраны лишние промежутки и повторяющиеся заголовки. Пиано ролл получает больше места по высоте без закрытия браузера и инспектора. M/S в микшере стали безрамочными, ход мини-фейдеров увеличен, нижний отступ уменьшен. Размеры, выставленные пользователем вручную, сохраняются. Точное отображение аудио не менялось.
