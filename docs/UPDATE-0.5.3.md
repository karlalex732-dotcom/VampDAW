# VampDAW 0.5.3 alpha — remove sources and effects

**RU:** Кнопка × в занятом FX-слоте удаляет плагин. Его место остаётся свободным; следующие плагины и их автоматизация не сдвигаются. Удаление также доступно через ПКМ по слоту или Delete для выбранного слота.

Кнопка × рядом с источником в инспекторе и микшере удаляет VST-инструмент, отключает вход или выгружает семпл. Та же команда есть в меню источника; Delete работает после выбора слота источника. Ноты и паттерны сохраняются, остальные FX остаются на месте. Undo/Redo восстанавливает источник. Аудиофайлы на диске не удаляются; независимые аудиоклипы остаются в плейлисте. Для удаления самого клипа выделите его и нажмите Delete.

После выгрузки инструмента/семпла пустой MIDI-источник молчит. Загрузите новый VST или семпл, чтобы снова играть сохранённые ноты. Используется значение sound=-1; для корректного воспроизведения таких проектов нужна версия 0.5.3 или новее. Схема проекта остаётся 10.

**EN:** Use × on an occupied FX slot, its right-click menu, or Delete on a focused slot to remove a plug-in. Empty slot positions and automation of later effects are retained.

Use × beside the source in the inspector or mixer to unload an instrument/sample or disconnect an input. The same action is available from the source menu and Delete after focusing the source slot. Notes, patterns and other effects remain. Undo/Redo restores the removed source. Original files on disk and independent Playlist audio clips are preserved; select a clip and press Delete to remove that clip.

Cleared MIDI sources remain silent until another instrument/sample is loaded. Projects with cleared sources should be opened with 0.5.3 or later. Includes the shared Playlist/Automation editing fix from 0.5.2. Verification: verification-0.5.3.json.
