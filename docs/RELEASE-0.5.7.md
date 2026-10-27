# VampDAW 0.5.7 Alpha

## Fixed in 0.5.7

- Tall, partially scrolled Playlist clips stay inside the Playlist. Clip edges and notes no longer paint over the transport and editor buttons.
- Partially visible bottom tracks keep their full geometry while the window changes size. Notes, waveforms, fades and controls no longer squeeze into the remaining visible height.
- Piano roll, Sample Lab, EQ and FX lists preserve their parent drawing boundaries. Marquee selection stays inside the Playlist after resizing.
- Clearing the complete frame before scaling prevents edge pixels accumulating at fractional interface scales.

The audio engine, DSP worker code and precise waveform algorithms are unchanged from 0.5.6.

## Also included since the previous GitHub release (0.4.19)

- Faster native interface drawing, fairer update scheduling for plug-in windows, fewer unnecessary VST state reads, and background project/audio parsing.
- Shared automation editing in Playlist and the large editor, drawn tempo ramps and hand-drawn curve quantization.
- Updated mixer: stereo/mono meters, dB markings, pan knobs, buses/aux sends, per-channel EQ previews and per-channel automation switching.
- Insert racks without the former fixed 16-FX limit; remove sources or effects with Undo/Redo while retaining empty slot positions.
- Signal icons, optional bilingual tooltips, themed native menus and plug-in picker, compact workspaces, manual plug-in scans and corrected mixer dock controls.
- Playlist zoom controls, waveform display zoom, editable timeline ranges, track marquee selection and configurable tools.

## Validation

16 viewport/scroll cases, 9 painter-boundary checks, 72 editor layouts, UI scheduling checks and staged export to seven formats passed. The original stripe bug was reproduced before the fix. Measurements concern the test scenes on the development PC; individual projects and third-party plug-in interfaces can behave differently. Detailed reports are in the source archive under docs/verification-0.5.7.json and in verification-package-0.5.7.json. The legacy standalone waveform harness stalled and is not counted as passing; waveform source hashes match 0.5.6.

## Install

Download VampDAW-0.5.7-alpha-win64-Setup.exe below. Windows 11 x64 (Intel or AMD), per-user offline installation. The audio encoder, corresponding GPLv3 source and optional CPU Blood Stems runtime are included. External commercial plug-ins and audio drivers are installed separately. Close VampDAW before updating and keep project/audio backups. Project schema remains 10.

This is an unsigned alpha pre-release. ARA remains experimental; commercial Melodyne and Vovious compatibility has not been verified. Project import from other DAWs is partial. This release does not claim universal CPU savings or universal plug-in compatibility.

Developer: **Karsei**. License: **GPL-3.0-only**, with third-party notices retained. Verify downloads against SHA256SUMS.txt.

---

# VampDAW 0.5.7 Alpha — русский

- Исправлены полосы от клипов, которые при прокрутке высоких дорожек попадали на транспорт и кнопки.
- Частично видимая нижняя дорожка сохраняет высоту и геометрию нот, волны, фейдов и регуляторов.
- Исправлены границы отрисовки в Piano roll, Sample Lab, EQ, списках FX и выделении плейлиста.
- Устранено накопление остаточных пикселей по краям при дробном масштабе.

Включены улучшения после предыдущего GitHub-релиза 0.4.19: ускоренная отрисовка, более отзывчивые окна VST, фоновый разбор проектов, общая автоматизация плейлиста и редактора, рисование темпа и квантизация кривых, обновлённый микшер, Bus/Aux, встроенный EQ, снятие фиксированного лимита 16 FX, сигнальные значки, подсказки, единый стиль собственных окон и ручное сканирование плагинов.

Пройдены 16 вариантов прокрутки/масштаба, 9 проверок границ отрисовки, 72 компоновки и экспорт в 7 форматов из установочного комплекта. Ошибка со снимка воспроизведена до исправления. Старый отдельный тест waveform завис и не учитывается как пройденный; исходники алгоритма waveform, звукового движка и DSP не менялись относительно 0.5.6.

Скачайте VampDAW-0.5.7-alpha-win64-Setup.exe. Требуется Windows 11 x64, Intel или AMD. Установка офлайн, для текущего пользователя. Перед обновлением закройте DAW и сохраните резервные копии проектов вместе с аудио. Схема проекта остаётся 10. Сторонние плагины и драйверы устанавливаются отдельно.

Альфа без цифровой подписи. ARA экспериментальная; Melodyne и Vovious не проверены. Импорт проектов других DAW частичный. Разработчик: **Karsei**. **GPL-3.0-only**. Контрольные суммы — SHA256SUMS.txt.
