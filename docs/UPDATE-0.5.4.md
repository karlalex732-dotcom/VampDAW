# VampDAW 0.5.4 alpha — cached plug-ins and mixer dock

**RU:** При запуске программа читает сохранённый каталог плагинов. Поиск папок других DAW и проверка VST2/VST3 больше не запускаются автоматически, в том числе при пустом или повреждённом каталоге. Новые плагины добавляйте кнопкой ↻ в браузере / Scan в окне Plugins либо при добавлении пользовательской папки.

Кнопки нижнего микшера находятся справа в его заголовке. Раскрытие запоминает текущий плейлист или секвенсор, повторное нажатие возвращает тот же редактор и нижний микшер. Закрытие раскрытого микшера возвращает редактор и скрывает микшер. Закрытие нижнего микшера освобождает место редактору. Вернуть его можно через Views → нижний микшер.

Изменение дизайна целиком в эту сборку не входит: пять вариантов предлагаются для выбора перед внедрением. Сохранены изменения 0.5.3, включая удаление источников/FX и общую автоматизацию плейлиста и редактора.

**EN:** Startup loads the saved plug-in catalogue without folder discovery or VST probing. An empty or corrupt cache also requires a manual scan. Use the browser refresh button, Scan in Plugins, or add a user plug-in folder to update it.

Mixer dock expand/restore remembers the Playlist or Sequencer. Closing an expanded dock restores that editor and hides the dock; closing the compact dock only hides it. Reopen it from Views. The two controls are aligned at the right edge of the dock header.

Verification: verification-0.5.4.json. No audio engine or plug-in processing changes in this patch.
