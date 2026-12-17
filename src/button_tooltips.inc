    struct ButtonHelp{std::wstring title,detail,key;};
    ButtonHelp buttonHelp(const Hit&h)const{
        auto help=[](const wchar_t*en,const wchar_t*ru,const wchar_t*detail=L"",const wchar_t*detailRu=L"",const wchar_t*key=L""){return ButtonHelp{ui::language?ru:en,ui::language?detailRu:detail,key};};
        switch(h.action){
        case LabControl:return labControlHelp(h.index);
        case QuickFind:return help(L"Quick search",L"Быстрый поиск",L"Find commands, tools, tracks or markers.",L"Найди команду, инструмент, дорожку или маркер.",L"Ctrl+K");
        case PlayFollow:return help(L"Follow playhead",L"Следить за воспроизведением",L"Scroll to keep playback in view.",L"Автоматическая прокрутка за курсором.");
        case FitMusic:return help(L"Fit music",L"Показать музыку",L"Fit selection or all clips. Click again to restore.",L"Выделение или все клипы. Нажми ещё раз для возврата.");
        case Select:if(h.index==MasterChannel&&h.rect.y<90)return help(L"Master output",L"Мастер",L"Stereo peak in dBFS. Click to inspect.",L"Стереопик в dBFS. Нажми для выбора канала.");break;
        case SequenceMap:return help(L"Pattern overview",L"Обзор паттерна",L"Drag to navigate all 64 pattern bars.",L"Перетащи, чтобы перейти к любому из 64 тактов паттерна.");
        case SongMap:return help(L"Song overview",L"Обзор песни",L"Drag to scroll. Double-click to fit the song.",L"Перетащи для прокрутки. Двойной щелчок покажет всю песню.");
        case BrowserTab:switch(h.index){case 0:return help(L"Your Sounds",L"Твои звуки");case 1:return help(L"Pluto plug-ins",L"Плагины Pluto");case 2:return help(L"Your plug-ins",L"Твои плагины");case 3:return help(L"Tracks & folders",L"Дорожки и папки");default:return help(L"Audio Units",L"Audio Units");}
        case BrowserSub:return h.index?help(L"Effects",L"Эффекты"):help(L"Instruments",L"Инструменты");
        case BrowserLoad:return help(L"Load selection",L"Загрузить выбранное",L"Use the up and down arrows to browse.",L"Листай список стрелками вверх и вниз.",L"Enter");
        case OpenDesk:if(h.index==6)return help(L"Production Tools",L"Создание музыки",L"Recording, MIDI, live performance and mixing.",L"Запись, MIDI, выступление и сведение.");return help(L"Project tools",L"Инструменты проекта");
        case AudioTools:return help(L"Audio tools",L"Обработка аудио");
        case AudioSlice:return help(L"Slice audio",L"Нарезать аудио");
        case AudioAnalyze:return help(L"Analyze sample",L"Анализ сэмпла");
        case AudioExport:return help(L"Export audio",L"Экспорт аудио");
        case AudioToPattern:return help(L"Create pattern",L"Создать паттерн");
        case AudioSeparate:return help(L"Separate stems",L"Разделить на партии");
        case ChannelEq:return help(L"Channel EQ",L"Эквалайзер канала");
        case TrackPrev:return help(L"Previous track",L"Предыдущая дорожка");
        case TrackNext:return help(L"Next track",L"Следующая дорожка");
        case SlotPrev:case SequencerPagePrev:return help(L"Previous page",L"Предыдущая страница");
        case SlotNext:case SequencerPageNext:return help(L"Next page",L"Следующая страница");
        case FolderUp:case MovePluginUp:return help(L"Move up",L"Переместить вверх");
        case FolderDown:case MovePluginDown:return help(L"Move down",L"Переместить вниз");
        case FolderRemove:return help(L"Remove folder from list",L"Убрать папку из списка");
        case ProjectFolderNew:return help(L"New folder",L"Новая папка");
        case ProjectFolderGroup:return help(L"Group tracks",L"Объединить дорожки");
        case PlaylistCustomize:return help(L"Customize playlist",L"Настроить плейлист");
        case DiscoverPluginFolders:return help(L"Find plug-in folders",L"Найти папки плагинов");
        case ExchangeMidi:return help(L"Import and MIDI exchange",L"Импорт и обмен MIDI");
        case Import:return help(L"Import audio",L"Импорт аудио");
        case SidechainAdd:return help(L"Add sidechain",L"Добавить сайдчейн");
        case SidechainRemove:return help(L"Remove sidechain",L"Убрать сайдчейн");
        case ReplayIntro:return help(L"Replay intro",L"Повторить заставку");
        case DeskCommand:
            if(deskTab==6){
                if(h.index==1190||h.index==1192)return help(L"Previous",L"Назад");
                if(h.index==1191||h.index==1193)return help(L"Next",L"Далее");
                if(h.index==7900)return {};
                if(h.index>=6000&&h.index<6032)return help(L"Toggle pattern",L"Назначить или снять паттерн",L"Add the track's active pattern to this scene. Click it again to remove it.",L"Добавь текущий паттерн дорожки в сцену. Повторный щелчок убирает его.");
                if(h.index>=2000&&h.index<2008){
                    int k=h.index-2000;
                    return {pluto::wide(project.sceneNames[k]),d(L"Select scene",L"Выбрать сцену"),number(k+1)};
                }
                if(productionTool==13&&h.index==1105)return help(L"Rename scene",L"Название сцены");
                if(h.index>=1000&&!h.label.empty())return {h.label,L"",L""};
            }break;
        case Play:return help(L"Play or Pause",L"Воспроизведение и пауза",L"Start or pause the transport.",L"Запустить или приостановить воспроизведение.",L"Space");
        case Stop:return help(L"Stop",L"Стоп",L"Stop playback and return to the start.",L"Остановить воспроизведение и вернуться к началу.");
        case Record:return help(L"Record to Playlist",L"Запись в плейлист",L"Record audio from armed tracks and MIDI from the selected input.",L"Записать аудио с подготовленных дорожек и MIDI со входа.");
        case Save:return help(L"Save project",L"Сохранить проект",L"Save the current project.",L"Сохранить текущий проект.",L"Ctrl+S");
        case Open:return help(L"Open project",L"Открыть проект",L"Choose a saved Pluto project.",L"Открыть сохранённый проект Pluto.",L"Ctrl+O");
        case Undo:return help(L"Undo",L"Отменить",L"Undo the previous edit.",L"Отменить предыдущее действие.",L"Ctrl+Alt+Z");
        case Redo:return help(L"Redo",L"Повторить",L"Restore an undone edit.",L"Вернуть отменённое действие.",L"Ctrl+Y");
        case Tab:{const wchar_t*en[]={L"Playlist",L"Piano Roll",L"Sequencer",L"Mixer",L"Sample Lab"};const wchar_t*ru[]={L"Плейлист",L"Пиано-ролл",L"Секвенсор",L"Микшер",L"Sample Lab"};const wchar_t*keys[]={L"F5",L"F7",L"F6",L"F9",L"Ctrl+E"};if(h.index<5)return help(en[h.index],ru[h.index],L"Open / close this editor. Double-click to expand.",L"Открыть или закрыть редактор. Двойной щелчок — развернуть.",keys[h.index]);return help(L"Automation",L"Автоматизация",L"Open / close the automation editor.",L"Открыть или закрыть редактор автоматизации.",L"Alt+O");}
        case PianoTool:{const wchar_t*en[]={L"Draw",L"Paint",L"Select",L"Slice",L"Mute",L"Audition",L"Zoom"};const wchar_t*ru[]={L"Карандаш",L"Кисть",L"Выделение",L"Разрез",L"Заглушить элемент",L"Прослушать",L"Масштаб"};const wchar_t*keys[]={L"P",L"B",L"E",L"C",L"T",L"Y",L"Z"};int i=std::clamp(h.index,0,6);return help(en[i],ru[i],L"Choose the editing tool for notes or Playlist clips.",L"Выбрать инструмент для редактирования нот или клипов плейлиста.",keys[i]);}
        case Loop:return help(L"Loop playback",L"Зациклить воспроизведение",L"Repeat the selected range or the song.",L"Повторять выделенный диапазон или песню.");
        case Motion:return help(L"Interface animation",L"Анимация интерфейса",L"Enable / disable animation. Choose its detail in Settings.",L"Включить или отключить анимации. Уровень выбирается в настройках.");
        case HeaderFold:return help(L"Compact transport",L"Свернуть транспорт",L"Collapse / expand the transport while retaining its controls.",L"Свернуть или развернуть транспорт, сохранив управление.");
        case MaximizePane:return help(maximizedPane==h.index?L"Restore panel":L"Expand panel",maximizedPane==h.index?L"Вернуть размер панели":L"Развернуть панель",L"Switch between the expanded and normal panel size.",L"Переключить панель между большим и обычным размером.");
        case ClosePane:case CloseSettings:case CloseExport:return help(L"Close panel",L"Закрыть панель",L"Reopen it from the Window menu.",L"Открыть панель снова можно в меню «Окно».");
        case BrowserToggle:return help(L"Library",L"Библиотека",L"Show / hide your sounds and plug-in library.",L"Показать или скрыть библиотеку звуков и плагинов.");
        case BrowserItem:return {h.label,L"",L""};
        case BrowserSearch:return help(L"Search library",L"Поиск в библиотеке",L"Combine words in any order, including the format.",L"Введи слова в любом порядке. Можно указать формат.",L"Ctrl+F");
        case BrowserClear:return help(L"Clear search",L"Очистить поиск");
        case BrowserParent:return help(L"Parent folder",L"Родительская папка",L"Go up one level in the sound library.",L"Перейти на уровень выше в библиотеке звуков.");
        case BrowserStar:if(h.index==1)return browserStarsOnly?help(L"Show all plug-ins",L"Показать все плагины"):help(L"Show favorites only",L"Только избранные");
            return help(L"Favorites",L"Избранное",L"Add or remove this plug-in from Favorites.",L"Добавить плагин в избранное или убрать из списка.");
        case BrowserPreview:if(h.index==1)return help(L"Play from here",L"Слушать отсюда");
            return help(L"Preview / Stop",L"Прослушать / Остановить",L"Click the waveform to start anywhere.",L"Нажми на волну, чтобы слушать с этого места.",L"→");
        case AudioPlay:return help(L"Preview audio",L"Прослушать аудио");
        case AudioStop:return help(L"Stop preview",L"Остановить прослушивание");
        case AddSoundFolder:return help(L"Add sound folder",L"Добавить папку звуков");
        case AddPluginFolder:return help(L"Add plug-in folder",L"Добавить папку плагинов");
        case RescanCatalog:return help(L"Scan plug-ins",L"Сканировать плагины",L"Manually update the VST2 / VST3 library. Startup uses the saved list.",L"Обновить список VST2 / VST3 вручную. При запуске читается сохранённый список.");
        case Plugins:return help(L"Plug-in library",L"Библиотека плагинов",L"Choose, scan or star instruments and effects.",L"Выбрать, найти или добавить в избранное инструменты и эффекты.",L"F8");
        case Devices:return help(L"Audio and MIDI",L"Аудио и MIDI",L"Set the audio driver, inputs, outputs, sample rate and buffer.",L"Настроить драйвер, входы, выходы, частоту дискретизации и буфер.");
        case AutoLastTouched:return help(L"Automate last touched control",L"Автоматизация последнего регулятора",L"Move a plugin control, then click here. Existing lanes keep their names and data.",L"Измените регулятор плагина и нажмите здесь. Имена и данные существующих линий сохраняются.");
        case TimeSignature:return help(L"Time signature",L"Размер такта",L"Click: project meter. Right-click: a meter change from the current bar.",L"ЛКМ — размер проекта. ПКМ — смена размера с текущего такта.");
        case AddTrack:return help(L"Add track",L"Добавить дорожку",L"Create a track. Right-click empty Playlist space for more options.",L"Создать дорожку. ПКМ по пустому месту плейлиста — дополнительные варианты.");
        case AddTrackCount:return help(L"Add several tracks",L"Добавить несколько дорожек",L"Enter the number of tracks to add.",L"Указать точное количество новых дорожек.");
        case NewPattern:return help(L"New pattern",L"Новый паттерн",L"Create another pattern on this track.",L"Создать новый паттерн на этой дорожке.",L"F4");
        case PatternMenu:return help(L"Choose pattern",L"Выбрать паттерн");
        case PianoSnap:case Snap:return help(L"Snap to grid",L"Привязка к сетке",L"Choose bars, beats, subdivisions or turn snapping off.",L"Выбрать такты, доли, их деления или отключить привязку.");
        case OctDown:return help(L"Octave down",L"На октаву ниже",L"Scroll the keyboard down by one octave.",L"Прокрутить клавиатуру на октаву вниз.");
        case OctUp:return help(L"Octave up",L"На октаву выше",L"Scroll the keyboard up by one octave.",L"Прокрутить клавиатуру на октаву вверх.");
        case PianoScale:return help(L"Scale highlighting",L"Подсветка лада",L"Choose the root note and scale.",L"Выбрать тонику и лад для подсветки нот.");
        case PianoGhost:return help(L"Ghost notes",L"Ноты других дорожек",L"Show notes from the other instruments.",L"Показать ноты других инструментов.");
        case PianoStamp:return help(L"Chord stamp",L"Вставить аккорд",L"Choose a chord shape to place on the grid.",L"Выбрать форму аккорда для вставки в сетку.");
        case PianoTools:return help(L"Note tools",L"Обработка нот",L"Quantize, humanize, arpeggiate, chop and more.",L"Квантизация, гуманизация, арпеджио, разбиение и другие операции.");
        case PianoExpressionToggle:return help(L"Note expression",L"Параметры нот",L"Show / hide Velocity and the other note parameters.",L"Изменить силу нажатия и другие параметры отдельных нот.");
        case PianoToolbarToggle:return help(L"Show / hide tools",L"Показать / скрыть инструменты");
        case PianoToolbarMenu:case WorkflowTools:return help(L"More editor tools",L"Дополнительные инструменты");
        case PianoZoomIn:return help(L"Zoom time in",L"Приблизить время",L"",L"",L"Page Up");
        case PianoZoomOut:return help(L"Zoom time out",L"Отдалить время",L"",L"",L"Page Down");
        case PianoTimeStep:return help(h.index<0?L"Scroll left":L"Scroll right",h.index<0?L"Прокрутить влево":L"Прокрутить вправо");
        case PianoChannel:return help(L"Note Color and MIDI Channel",L"Цвет нот / MIDI-канал");
        case AudioZoomIn:case ZoomIn:return help(L"Zoom in",L"Приблизить");
        case AudioZoomOut:case ZoomOut:return help(L"Zoom out",L"Отдалить");
        case AutomationZoom:return help(h.index<0?L"Zoom automation out":L"Zoom automation in",h.index<0?L"Отдалить автоматизацию":L"Приблизить автоматизацию");
        case OpenGenerator:return help(L"Music generator",L"Музыкальный генератор",L"Generate rhythms, chords, melodies and bass lines.",L"Создать ритмы, аккорды, мелодии или басовые линии.");
        case StudioMenu:return help(L"Studio tools",L"Инструменты студии",L"Open Sample Lab, Arranger, Project Tools or Project Media.",L"Редактор сэмплов, аранжировщик, инструменты и материалы проекта.");
        case Mute:return help(L"Mute channel",L"Отключить звук канала");
        case Solo:return help(L"Solo channel",L"Соло");
        case ArmAudio:return help(L"Arm audio recording",L"Подготовить запись аудио",L"Enable recording on this track, then use transport Record.",L"Разрешить запись на дорожку, затем включить запись в транспорте.");
        case MonitorAudio:return help(L"Monitor input",L"Мониторинг входа",L"Listen to the audio input. Right-click to choose the input.",L"Слушать аудиовход. ПКМ — выбрать вход.");
        case MixerFreeze:return help(L"Freeze / unfreeze track",L"Заморозка дорожки",L"Render the track to save CPU. Click again to restore live processing.",L"Сохранить звук дорожки для экономии CPU. Повторный щелчок вернёт обработку.");
        case AddFx:return help(L"Add effect",L"Добавить эффект");
        case ToggleFx:return help(L"Show / hide effects",L"Показать / скрыть эффекты",L"Collapse the rack while preserving its processing.",L"Свернуть список эффектов, сохранив их обработку.");
        case RemovePlugin:return help(L"Remove plug-in",L"Удалить плагин",L"Leave an empty slot. Undo restores the plug-in.",L"Слот останется свободным. Команда «Отменить» вернёт плагин.",L"Delete");
        case ClearSource:return help(L"Remove source",L"Удалить источник",L"Unload the instrument or sample. Notes and original files remain.",L"Выгрузить инструмент или семпл. Ноты и исходные файлы сохранятся.",L"Delete");
        case BypassPlugin:return help(L"Bypass effect",L"Обход эффекта",L"Enable / disable processing without removing the plug-in.",L"Включить или отключить обработку, сохранив плагин в слоте.");
        case InstrumentSlot:case MixerSource:return help(L"Track source",L"Источник дорожки",L"Choose a VST instrument, sample or audio input. Right-click for options.",L"Выбрать VST-инструмент, семпл или аудиовход. ПКМ — дополнительные команды.");
        case PluginSlot:return help(L"Plug-in slot",L"Слот плагина",L"Open the plug-in, drag to reorder, or right-click for options.",L"Открыть плагин, перетащить для перестановки или нажать ПКМ для команд.");
        case SendMenu:return help(L"Sends and Sidechain",L"Посылы и сайдчейн",L"Route a signal to an effect or use it to control another channel.",L"Отправить сигнал на эффект или управлять обработкой другого канала.");
        case Route:return help(L"Output Routing",L"Выход канала",L"Choose an output or a bus.",L"Выбрать выход или шину.");
        case TempoDisplay:return help(L"Tempo",L"Темп",L"Scroll to adjust the tempo. Right-click to enter a value.",L"Колесо меняет темп. Правый щелчок открывает точный ввод.");
        case PatternPlayback:return help(L"Playback Mode",L"Режим воспроизведения",L"Switch between the active pattern and the entire song.",L"Слушать текущий паттерн или всю песню.");
        case ChannelAutomation:return help(L"Read channel automation",L"Читать автоматизацию канала");
        case AutoEnable:return help(L"Read automation",L"Читать автоматизацию");
        case AutoOverlay:return help(L"Playlist automation",L"Автоматизация в плейлисте",L"Edit the selected track curve directly over its clips.",L"Редактировать кривую выбранной дорожки поверх её клипов.");
        case AutoTempo:return help(L"Tempo automation",L"Автоматизация темпа");
        case AutoTool:{const wchar_t*en[]={L"Automation points",L"Draw automation",L"Automation line",L"Erase automation"};const wchar_t*ru[]={L"Точки автоматизации",L"Рисовать автоматизацию",L"Прямая автоматизации",L"Стереть автоматизацию"};return help(en[std::clamp(h.index,0,3)],ru[std::clamp(h.index,0,3)]);}
        case AutoQuantize:return help(L"Quantize automation",L"Квантизация автоматизации",L"Align drawn points to the chosen grid and strength.",L"Выровнять нарисованные точки по выбранной сетке с указанной силой.");
        case ClearAuto:return help(L"Clear automation",L"Очистить автоматизацию",L"Remove points from the selected curve. Undo restores them.",L"Удалить точки выбранной кривой. Команда «Отменить» вернёт их.");
        case PlaylistStretch:return help(L"Stretch audio",L"Растягивать аудио",L"Stretch audio clip edges without changing pitch.",L"Растягивать аудиоклип за край без изменения высоты тона.");
        case ClickMenu:return help(L"Metronome",L"Метроном",L"Right-click for five sounds and a one- or two-bar count-in.",L"ПКМ — пять звуков и предсчёт в один или два такта.",L"Ctrl+M");
        case Volume:return help(L"Channel volume",L"Громкость канала",L"Drag to adjust. Double-click / right-click for an exact value.",L"Перетащить для изменения. Двойной щелчок / ПКМ — точное значение.");
        case MixerRoutePort:return help(L"Route from selected channel",L"Маршрут выбранного канала",L"Click to toggle an audio send. Right-click for sidechain routing. Drag an active knob to set the amount.",L"ЛКМ — аудиопосыл. ПКМ — сайдчейн. Ручка активного маршрута регулирует уровень.");
        case SidechainGain:return help(L"Send / sidechain amount",L"Уровень посыла / сайдчейна",L"Drag to adjust. Ctrl: fine; double-click: exact value.",L"Перетащить для изменения. Ctrl: точно; двойной щелчок: ввод значения.");
        case SidechainMode:return help(L"PRE / POST send",L"Посыл PRE / POST",L"Choose the signal before or after the source fader.",L"Выбрать сигнал до фейдера источника или после него.");
        case SidechainLinkMenu:return help(L"Route options",L"Настройки маршрута",L"Edit or remove this send / sidechain connection.",L"Изменить или удалить соединение посыла / сайдчейна.");
        case Pan:return help(L"Pan",L"Панорама",L"Drag left / right. Double-click for an exact value.",L"Перетащить влево / вправо. Двойной щелчок — точное значение.");
        case SettingToggle:if(h.index==9)return help(L"Button tooltips",L"Подсказки кнопок",L"Show action descriptions independently of animation settings.",L"Показывать пояснения к действиям независимо от настроек анимации.");break;
        default:break;
        }
        auto title=ui::translate(h.label);while(!title.empty()&&(title.front()==L'✓'||title.front()==L' '))title.erase(title.begin());
        if(title==L"×")return help(L"Close",L"Закрыть");if(title==L"+")return help(L"Add",L"Добавить");if(title==L"−"||title==L"-")return help(L"Decrease",L"Уменьшить");
        if(title.empty()||h.action==None||h.action==NavScrollbar||h.action==Select)return{};
        return{title,L"",L""};
    }
    void configureTooltips(){ui::setNativeTooltips(tooltipsEnabled,ui::language!=0);if(stemTooltip)SendMessageW(stemTooltip,TTM_ACTIVATE,tooltipsEnabled,0);if(!tooltipsEnabled){hoverTool=-1;hoverVisible=false;tooltipBox={};}}
    void updateToolHint(float x,float y){
        Hit candidate{None,{}};if(tooltipsEnabled&&hoverMouseInside&&!editGesture&&!buttonPointerDown&&!exportBusy&&!(introEnabled&&!introDismissed&&introTime&&GetTickCount64()-introTime<3800))for(auto i=hits.rbegin();i!=hits.rend();++i)if(i->rect.contains(x,y)){if(!buttonHelp(*i).title.empty())candidate=*i;break;}
        bool same=hoverTool>=0&&candidate.action==hoverHit.action&&candidate.index==hoverHit.index&&candidate.extra==hoverHit.extra&&candidate.label==hoverHit.label&&std::abs(candidate.rect.x-hoverRect.x)<.2f&&std::abs(candidate.rect.y-hoverRect.y)<.2f&&std::abs(candidate.rect.w-hoverRect.w)<.2f;
        if(same)return;bool visible=hoverVisible;hoverHit=std::move(candidate);hoverTool=hoverHit.action==None?-1:(int)hoverHit.action;hoverRect=hoverHit.rect;auto text=buttonHelp(hoverHit);hoverTitle=std::move(text.title);hoverDetail=ui::displayKeys(std::move(text.detail));hoverShortcut=ui::displayKeys(std::move(text.key));hoverStarted=GetTickCount64();hoverVisible=false;tooltipBox={};if(visible)InvalidateRect(window,nullptr,FALSE);
    }
    void refreshToolHint(){updateToolHint(gestureX,gestureY);if(tooltipsEnabled&&hoverTool>=0&&!hoverVisible&&GetTickCount64()-hoverStarted>=260){hoverVisible=true;InvalidateRect(window,nullptr,FALSE);}}
    void toolHint(Painter&p){
        tooltipBox={};if(!tooltipsEnabled||!hoverMouseInside||!hoverVisible||hoverTool<0||hoverTitle.empty()||editGesture||buttonPointerDown||exportBusy)return;
        float w=std::min(width-24,hoverDetail.empty()?std::max(96.f,std::min(404.f,p.labelWidth(hoverTitle,13,true)+30+(hoverShortcut.empty()?0.f:120.f))):370.f);
        std::vector<std::wstring> lines;
        std::wistringstream detail(hoverDetail);
        std::wstring word,line;
        while(detail>>word){
            auto next=line.empty()?word:line+L" "+word;
            if(!line.empty()&&p.labelWidth(next,12)>w-28){lines.push_back(line);line=word;}
            else line=next;
        }
        if(!line.empty())lines.push_back(line);
        float detailH=lines.empty()?0.f:float(lines.size())*18+7;
        float h=36+detailH,x=(float)clamp(hoverRect.x+(hoverRect.w-w)/2,8,width-w-8),y=hoverRect.y+hoverRect.h+8;if(y+h>height-30)y=hoverRect.y-h-8;y=(float)clamp(y,8-workspaceTop(),std::max(8-workspaceTop(),height-h-30));tooltipBox={x,y,w,h};
        p.fill({x+2,y+3,w,h},Color(95,0,0,0),6);p.fill(tooltipBox,raised,6);p.line(x+8,y,x+w-8,y,alpha(lineColor,180));
        float shortcut=hoverShortcut.empty()?0:std::min(115.f,(float)hoverShortcut.size()*6.8f+10);p.text(hoverTitle,{x+12,y+4,w-24-shortcut,27},13,textColor,true,0,false);if(shortcut)p.text(hoverShortcut,{x+w-shortcut-12,y+4,shortcut,27},10,muted,false,2,false);
        for(const auto& row:lines){p.text(row,{x+12,y+33,w-24,18},12,blend(muted,textColor,.25f),false,0,false);y+=18;}
    }
