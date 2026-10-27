# VampDAW 0.5.5 alpha — signal icons and common window styles

**RU:** Выбранный стиль «Сигнальные значки» применён к существующей компоновке. У обычных кнопок нет постоянной рамки; активное состояние отмечается мягким фоном, цветом и небольшим индикатором. Воспроизведение, запись, фриз и другие функции сохраняют разные сигнальные цвета. Значками заменены короткие действия; названия окон, параметры и имена плагинов остаются текстом.

Подсказки содержат название действия, пояснение и горячую клавишу, если она предусмотрена. Они появляются через 550 мс, работают при выключенной анимации и доступны на русском и английском. Переключатель находится в Settings → Animation → Button tooltips / «Подсказки кнопок». Выбор сохраняется. Подсказки также применены к собственным стандартным окнам VampDAW.

Общие элементы собственных окон используют текущую тему: кнопки, поля ввода, списки, заголовки таблиц, выпадающие списки и строка заголовка. Поиск плагинов получил общие кнопки и строки с названием, форматом, типом и производителем. Три категории Vamp / User / Starred сохранены. Поиск и загрузка не запускают автоматическое сканирование.

Компоновка окон и точное отображение аудио в плейлисте сохранены. Изменения относятся к интерфейсу; DSP и формат проекта не менялись. Редакторы сторонних VST и системные диалоги выбора файлов сохраняют оформление поставщика/Windows.

**EN:** Signal icons retain the existing workspace. Buttons use subtle active fills, coloured icons and state indicators. Short actions use vector icons, while editor names, values and plug-in names remain readable text. Recording, playback and freeze retain distinct state colours.

Bilingual button help appears after 550 ms, includes relevant shortcuts and works with animation disabled. Toggle it in Settings → Animation → Button tooltips. The preference persists and applies to the application's native panels too.

Owned native panels share the current palette and common controls. The plug-in picker uses themed rows with name, format, type and vendor. Vamp / User / Starred, filtering, manual scanning and loading are retained. No audio-engine, waveform or project-schema changes. Third-party plug-in editors and Windows file dialogs retain their vendor/system appearance.

Verification: verification-0.5.5.json.
