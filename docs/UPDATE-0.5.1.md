# VampDAW 0.5.1 alpha — automation baseline

**RU:** При нажатии Auto в Playlist или открытии окна Automation пустая линия сразу отображается горизонтально. Для Volume это нейтральные 100% множителя громкости, для Pan — текущая панорама, для параметра плагина — его текущее значение. Открытие окна не добавляет точек и не меняет звук или проект. Нарисованные линии сохраняются.

Линия и точки теперь имеют небольшой внутренний отступ сверху и снизу. Значения 0% и 100% видны целиком; рисование и захват точек используют ту же геометрию. После Clear снова видна пустая горизонтальная линия.

**EN:** Empty automation now immediately shows a horizontal baseline in Playlist and the Automation editor. Volume uses its neutral 100% multiplier, Pan follows the current pan position, and plug-in parameters use their current value. Opening automation does not create points or change project/audio state. Existing curves are preserved.

Curves and nodes have a small vertical inset, keeping 0% and 100% visible and draggable. Pointer mapping and axis markings use the same inset. Clear restores the empty baseline.

Project schema remains 10. This patch includes the workstation changes from 0.5.0; see UPDATE-0.5.0.md. Verification is recorded in verification-0.5.1.json.
