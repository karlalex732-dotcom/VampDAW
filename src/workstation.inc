    void updateCanvasScroll(const RECT&){canvasScrollX=canvasScrollY=0;LONG style=GetWindowLongW(window,GWL_STYLE);if(style&(WS_HSCROLL|WS_VSCROLL))ShowScrollBar(window,SB_BOTH,FALSE);}
    void scrollCanvas(bool vertical,int code){SCROLLINFO info{sizeof info,SIF_ALL};GetScrollInfo(window,vertical?SB_VERT:SB_HORZ,&info);int next=info.nPos;if(code==SB_LINEUP)next-=40;if(code==SB_LINEDOWN)next+=40;if(code==SB_PAGEUP)next-=(int)info.nPage*.8;if(code==SB_PAGEDOWN)next+=(int)info.nPage*.8;if(code==SB_THUMBTRACK)next=info.nTrackPos;next=(int)clamp(next,0,std::max(0,info.nMax-(int)info.nPage+1));if(vertical)canvasScrollY=next;else canvasScrollX=next;SetScrollPos(window,vertical?SB_VERT:SB_HORZ,next,TRUE);InvalidateRect(window,nullptr,FALSE);}
    static Project emptyProject(){Project p;p.name="Untitled";p.tracks.resize(1);p.tracks[0].name="Track 1";return p;}
    static constexpr size_t topMenuCount=8;
    static const wchar_t* menuTitle(size_t index){
        static const wchar_t* names[][2]={
            {L"Session",L"Сессия"}, {L"Edit",L"Правка"}, {L"Sources",L"Источники"},
            {L"Patterns",L"Паттерны"}, {L"Window",L"Окно"}, {L"Settings",L"Настройки"},
            {L"Tools",L"Инструменты"}, {L"Help",L"Справка"}
        };
        static_assert(std::size(names)==topMenuCount);
        return names[index][ui::language!=0];
    }
    Rect topMenuItem(size_t index)const{
        constexpr std::array<float,topMenuCount> widths{78,72,100,98,72,102,122,82};
        constexpr float gap=2;
        float groupWidth=-gap;
        for(float itemWidth:widths)groupWidth+=itemWidth+gap;
        float x=(width-groupWidth)/2+canvasScrollX/scale;
        for(size_t i=0;i<index;i++)x+=widths[i]+gap;
        return {x,canvasScrollY/scale+headerLift()-25,widths[index],23};
    }
    void topMenu(Painter&p){
#ifndef __APPLE__
        float ox=canvasScrollX/scale,oy=canvasScrollY/scale+headerLift();
        p.fill({ox,oy-26,width,26},blend(bg,panel,.54f));
        p.line(ox,oy-1,width+ox,oy-1,lineColor);
        for(size_t i=0;i<topMenuCount;i++){
            auto r=topMenuItem(i);bool active=int(i)==openMenu;
            if(active){p.fill(r,blend(raised,crimson,.10f),3);p.line(r.x+8,r.y+1,r.x+r.w-8,r.y+1,alpha(textColor,58));p.line(r.x+9,r.y+r.h-1,r.x+r.w-9,r.y+r.h-1,alpha(crimson,190));}
            p.text(menuTitle(i),r,13,active?textColor:blend(muted,textColor,.6f),active,1,false);
            addHit(MenuBar,r,int(i));
        }
#endif
    }
    std::vector<CommandItem>commandsFor(int menu){switch(menu){
        case 0:return{{1,L"New project",L"Ctrl+Shift+N"},{2,L"Open…",L"Ctrl+O"},{95,L"Import project / FLP / ALS…",L""},{96,L"Last import report",L""},{3,L"Save",L"Ctrl+S"},{4,L"Save as…",L"Ctrl+Shift+S"},{7,L"Save new version",L"Ctrl+N"},{104,L"Project versions / A–B…",L""},{107,L"Locate project audio…",L""},{5,L"Export audio…",L"Ctrl+R"},{6,L"Export MIDI…",L"Ctrl+Shift+M"}};
        case 1:return{{10,L"Undo",L"Ctrl+Alt+Z"},{11,L"Redo",L"Ctrl+Y"},{12,L"Cut",L"Ctrl+X"},{13,L"Copy",L"Ctrl+C"},{14,L"Paste",L"Ctrl+V"},{15,L"Select all",L"Ctrl+A"},{16,L"Deselect",L"Ctrl+D"},{17,L"Delete",L"Delete"},{18,L"Delete track",L"Alt+Delete"},{19,L"Duplicate track with VST",L""}};
        case 2:return{{20,L"+ Track",L""},{25,L"Add N tracks…",L""},{21,L"VST Instrument…",L""},{22,L"VST FX…",L""},{26,L"Audio Input… / guitar, synth, microphone",L""},{23,L"Audio file…",L""},{24,L"User Sounds folder…",L""}};
        case 3:return{{30,L"New pattern",L"F4"},{31,L"Duplicate pattern",L""},{32,L"Pattern name / length…",L"F2"},{60,L"Note tools…",L""},{65,L"Chords / Stamp…",L""}};
        case 4:return{{40,L"Playlist",L"F5"},{42,L"Sequencer",L"F6"},{41,L"Piano roll",L"F7"},{45,L"Plugin browser",L"F8"},{43,L"Mixer",L"F9"},{44,L"Audio / Sample Lab",L"Ctrl+E"},{90,L"Project Pool / Patterns & Audio",L""},{46,L"Show / hide browser",L"Alt+F8"},{84,L"Show / hide inspector",L"Alt+I"},{85,L"Automation",L"Alt+O"},{92,L"Arranger",L""},{86,L"Show / hide mixer dock",L"Alt+D"},{80,L"Maximize / restore editor",L"Enter"},{87,L"Close current panel",L"Esc"},{88,L"Close all panels",L"F12"},{89,L"Restore panels",L"Ctrl+Shift+H"}};
        case 5:return{{50,L"Settings…",L"F10"},{51,L"Audio devices / MIDI…",L""},{94,L"MIDI controllers…",L""},{91,L"Customize theme…",L""},{52,L"Typing keyboard → Piano",L"Ctrl+T"},{53,L"Metronome",L"Ctrl+M"},{54,L"MIDI count-in",L"Ctrl+P"}};
        case 6:return{{108,L"Production Tools",L""},{110,L"Automation shapes",L""},{100,L"Night Desk / Song tools…",L""},{101,L"Tempo & time signatures…",L""},{102,L"Warp audio clip…",L""},{103,L"Groove Pool…",L""},{104,L"Project versions / A–B…",L""},{105,L"Retrospective recording…",L""},{106,L"Multicore DSP / multi-input recording…",L""},{60,L"Piano tools…",L""},{61,L"Audio tools / Slicing…",L""},{62,L"Blood Stems / Separate audio…",L""},{63,L"Add section marker…",L"Alt+T"},{64,L"Loop selected clips",L""},{66,L"Loop whole song",L""},{81,L"Arrangement tools…",L""}};
        case 8:return{{108,L"Production Tools",L""},{44,L"Sample Lab",L"Ctrl+E"},{92,L"Arranger",L""},{100,L"Night Desk / Song tools…",L""},{90,L"Project Pool / Patterns & Audio",L""}};
        default:return{{109,L"Find commands",L"Ctrl+K"},{70,L"Keyboard shortcuts",L"F1"},{71,L"About Pluto",L""},{72,L"Open user data folder",L""},{73,L"License / source code",L""}};
    }}
#ifdef __APPLE__
    void installMacMenus(){
        std::vector<mac::MenuGroup> menus;
        for(size_t i=0;i<topMenuCount;i++){
            mac::MenuGroup menu{menuTitle(i),{}};
            for(const auto& command:commandsFor(int(i)))
                menu.second.push_back({command.id,ui::actionCaption(ui::translate(command.text)),command.shortcut});
            menus.push_back(std::move(menu));
        }
        mac::setApplicationMenus(menus,ui::language!=0);
    }
#endif
    void showTopMenu(int menu){openMenu=menu;openCommands=commandsFor(menu);menuSelection=0;menuDrop={0,1+canvasScrollY/scale+headerLift(),370,12.f+openCommands.size()*32};InvalidateRect(window,nullptr,FALSE);}
    void menuOverlay(Painter&p){
        if(openMenu<0)return;hits.clear();topMenu(p);
        if(openMenu<int(topMenuCount)){auto tab=topMenuItem(openMenu);float left=canvasScrollX/scale;menuDrop.x=(float)clamp(tab.x,left+12,left+width-menuDrop.w-12);menuDrop.y=tab.y+tab.h+3;}
        p.fill({menuDrop.x+4,menuDrop.y+5,menuDrop.w,menuDrop.h},Color(220,0,0,0),7);glassCard(p,menuDrop,crimson);
        for(size_t i=0;i<openCommands.size();i++){
            Rect r{menuDrop.x+6,menuDrop.y+6+i*32,menuDrop.w-12,30};
            if((int)i==menuSelection){p.fill({r.x+8,r.y+1,r.w-16,r.h-2},blend(raised,crimson,.15f),4);p.line(r.x+14,r.y+2,r.x+r.w-14,r.y+2,alpha(textColor,54));p.line(r.x+14,r.y+r.h-2,r.x+r.w-14,r.y+r.h-2,alpha(lineColor,170));p.fill({r.x+9,r.y+6,3,r.h-12},crimson,1);}
            const auto&command=openCommands[i];
            const float shortcutWidth=command.shortcut.empty()?0.f:std::min(r.w-38.f,std::max(38.f,p.labelWidth(command.shortcut,12)+4.f));
            p.text(command.text,{r.x+17,r.y,command.shortcut.empty()?r.w-26:r.w-shortcutWidth-38,r.h},13,textColor);
            if(!command.shortcut.empty())p.text(command.shortcut,{r.x+r.w-9-shortcutWidth,r.y,shortcutWidth,r.h},12,muted,false,2,false);
            addHit(MenuCommand,r,command.id);
        }
    }
    void runCommand(int id){openMenu=-1;if(pianoToolbarCommand(id))return;switch(id){case 109:openQuickFind();break;case 110:showEditor(7);automationShapeMenu();break;case 108:openDesk();if(deskOpen)deskTab=6;break;case 107:locateProjectAudio();break;case 100:openDesk(0);break;case 101:openDesk(0);break;case 102:openDesk(1);break;case 103:openDesk(2);break;case 104:openDesk(3);break;case 105:openDesk(4);break;case 106:openDesk(5);break;case 1:newProject(false);break;case 2:open();break;case 3:save();break;case 4:{auto before=projectPath;projectPath.clear();if(!save())projectPath=before;break;}case 7:{auto before=projectPath;projectPath=root/L"projects"/(pluto::wide(project.name)+L"-"+number(GetTickCount64())+L".pluto");if(!save())projectPath=before;break;}case 5:exportAudio();break;case 6:exportMidi();break;
        case 10:undo(false);break;case 11:undo(true);break;case 12:editorCommand('X');break;case 13:editorCommand('C');break;case 14:editorCommand('V');break;case 15:editorCommand('A');break;case 16:noteSelection.clear();clipSelection.clear();selectedNote=selectedClip=-1;break;case 17:key(VK_DELETE,true);break;
        case 95:chooseForeignProject();break;case 96:if(!lastImportReport.empty())ShellExecuteW(window,L"open",lastImportReport.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;case 18:deleteTrack(selected);break;case 19:duplicateTrack();break;case 20:addTracks();break;case 25:promptTrackCount();break;case 21:leftPanelVisible=true;browserVisible=true;browserTab=2;browserSub=0;refreshBrowser();break;case 22:leftPanelVisible=true;browserVisible=true;browserTab=2;browserSub=1;refreshBrowser();break;case 23:importWav();break;case 26:trackInputMenu(selected);break;case 24:addBrowserFolder(false);break;
        case 30:createPattern(false);break;case 31:createPattern(true);break;case 32:patternMenu();break;case 40:showEditor(0);break;case 41:showEditor(1);break;case 42:showEditor(2);break;case 43:showEditor(3);break;case 44:showEditor(4);break;case 45:leftPanelVisible=true;browserVisible=true;browserTab=2;refreshBrowser();break;case 46:leftPanelVisible=!leftPanelVisible;browserVisible=true;break;
        case 84:inspectorVisible=!inspectorVisible;break;case 85:showEditor(7,true);break;case 92:showEditor(9,true);break;case 86:mixerDockVisible=!mixerDockVisible;break;case 87:closeCurrentPane();break;case 88:closeAllPanes();break;case 89:restorePanels();break;case 83:MessageBoxW(window,(pluto::wide(project.name)+L"\n"+number(project.bpm,2)+L" BPM\n"+number(project.bars)+L" bars\n"+number(project.tracks.size())+L" tracks").c_str(),ui::translate(L"Project information").c_str(),MB_OK);break;case 80:toggleMaximize(maximizedPane>=0?maximizedPane:mode);break;case 81:workflowMenu();break;case 50:settingsOpen=true;settingsTab=0;break;case 51:settingsOpen=false;devices();break;case 55:clickMenu();break;case 52:typingPiano=!typingPiano;saveSettings();break;case 53:engine.metronome=!engine.metronome;saveSettings();break;case 54:countInMidi=!countInMidi;saveSettings();break;
        case 60:pianoToolsMenu();break;case 61:showEditor(4);audioToolsMenu();break;case 94:openControllers();break;case 91:openThemeEditor();break;case 90:openProjectPool();break;case 62:openStems();break;case 63:addMarker();break;case 64:loopSelected();break;case 65:stampMenu();break;case 66:history();project.loopStart=project.loopEnd=0;changed();break;case 70:settingsOpen=true;settingsTab=4;break;case 72:ShellExecuteW(window,L"open",root.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;case 73:ShellExecuteW(window,L"open",paths.binaries.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;case 71:MessageBoxW(window,d(L"Pluto 0.6.0 alpha · 611\nDeveloper: Karsei\nLicense: GNU GPLv3",L"Pluto 0.6.0 альфа · 611\nРазработчик: Karsei\nЛицензия: GNU GPLv3").c_str(),d(L"About Pluto",L"О Pluto").c_str(),MB_OK);break;
    }InvalidateRect(window,nullptr,FALSE);}
    void settingsOverlay(Painter&p){if(!settingsOpen)return;hits.clear();p.fill({0,-workspaceTop(),width,height+workspaceTop()},Color(180,0,0,0));Rect r{std::max(24.f,(width-800)/2),std::max(30.f,(height-590)/2),800,590};glassCard(p,r,crimson);
        p.line(r.x+20,r.y+55,r.x+r.w-20,r.y+55,alpha(blend(lineColor,textColor,.18f),190));
        p.line(r.x+20,r.y+108,r.x+r.w-20,r.y+108,alpha(lineColor,190));
        p.bat(r.x+37,r.y+29,.55f,crimson);p.text(L"PLUTO / SETTINGS",{r.x+70,r.y+12,570,36},21,textColor,true);button(p,L"×",{r.x+r.w-49,r.y+13,32,30},CloseSettings);const wchar_t*tabs[]={L"GENERAL",L"ANIMATION",L"THEMES",L"BROWSER",L"KEYBOARD"};for(int i=0;i<5;i++)button(p,tabs[i],{r.x+20+i*153,r.y+65,148,31},SettingsTab,i==settingsTab,i);
        float x=r.x+30,y=r.y+122,w=r.w-60;
        if(settingsTab==0){p.line(x,y+186,x+w,y+186,alpha(lineColor,180));p.line(x,y+353,x+w,y+353,alpha(lineColor,180));}
        else if(settingsTab==1){p.line(x,y+161,x+w,y+161,alpha(lineColor,180));p.line(x,y+330,x+w,y+330,alpha(lineColor,180));}
        if(settingsTab==0){p.text(L"Аудио и MIDI",{x,y,w,25},16,textColor,true);button(p,d(L"Audio and MIDI Settings",L"Настроить аудио и MIDI"),{x,y+38,w-216,36},Devices);button(p,L"Playlist tools…",{x+w-206,y+38,206,36},PlaylistCustomize);button(p,L"Metronome",{x,y+91,350,32},SettingToggle,engine.metronome,1);button(p,L"Recording count-in",{x+365,y+91,205,32},SettingToggle,countInMidi,2);button(p,L"1 bar",{x+580,y+91,73,32},CountInLength,countInBars==1,1);button(p,L"2 bars",{x+663,y+91,77,32},CountInLength,countInBars==2,2);button(p,d(L"Musical Typing",L"Игра с клавиатуры"),{x,y+139,380,32},SettingToggle,typingPiano,3);button(p,d(L"Click Sound  ·  ",L"Звук метронома  ·  ")+metronomeName(engine.metronomeSound),{x+390,y+139,350,32},MenuCommand,false,55);p.text(L"Автосохранение",{x,y+199,w,24},14,textColor,true);const int seconds[]={10,30,60};for(int i=0;i<3;i++)button(p,number(seconds[i])+L" сек.",{x+i*250,y+234,240,30},AutosaveChoice,autosaveInterval==seconds[i]*1000,i);p.text(d(L"Pluto saves a separate recovery file for each open project.",L"Для каждого открытого проекта Pluto сохраняет отдельную резервную копию."),{x,y+293,w,55},11,muted);p.text(L"Language / Язык",{x,y+365,180,32},13,textColor,true);button(p,L"English",{x+195,y+365,220,34},LanguageChoice,ui::language==0,0);button(p,L"Русский",{x+430,y+365,220,34},LanguageChoice,ui::language==1,1);}
        else if(settingsTab==1){p.text(d(L"Motion",L"Анимация"),{x,y,w,28},17,textColor,true);const wchar_t*levels[]={L"OFF",L"LOW",L"FULL",L"CINEMA"};for(int i=0;i<4;i++)button(p,levels[i],{x+i*185,y+46,175,39},AnimationChoice,i==animationLevel,i);const wchar_t*detail[]={L"Без анимации. Минимум перерисовки.",L"Плавная заставка и спокойные индикаторы.",L"Пульсация, мягкое свечение и частицы заставки.",L"Cinema transitions"};p.text(detail[animationLevel],{x,y+105,w,48},12,muted);button(p,d(L"Show Intro at Startup",L"Заставка при запуске"),{x,y+177,350,35},SettingToggle,introEnabled,4);button(p,d(L"Show Tooltips",L"Показывать подсказки"),{x+365,y+177,w-365,35},SettingToggle,tooltipsEnabled,9);button(p,d(L"Preview Intro",L"Посмотреть заставку"),{x,y+228,360,35},ReplayIntro);button(p,L"Hover glow",{x+375,y+228,w-375,35},SettingToggle,hoverGlowEnabled,8);button(p,L"Ghost notes",{x,y+288,350,33},SettingToggle,ghosts,5);button(p,d(L"Highlight Scale Notes",L"Подсвечивать ноты лада"),{x+365,y+288,375,33},SettingToggle,scaleHelpers,6);p.text(L"Interface scale",{x,y+341,w,23},12,muted);int zooms[]={70,85,100,125,150};for(int percent:zooms)button(p,number(percent)+L"%",{x+(percent==70?0:percent==85?1:percent==100?2:percent==125?3:4)*120.f,y+375,108,30},ZoomChoice,std::abs(uiZoom-percent/100.)<.01,percent);}
        else if(settingsTab==2){themeSettings(p,x,y,w);}
        else if(settingsTab==3){folderSettings(p,x,y,w);}
        else{
            struct Shortcut {const wchar_t* key;const wchar_t* en;const wchar_t* ru;};
            static const Shortcut keys[][10]={
                { {L"F5",L"Playlist",L"Плейлист"},{L"F6",L"Sequencer",L"Секвенсор"},
                  {L"F7",L"Piano Roll",L"Пиано-ролл"},{L"F8",L"Plug-in Browser",L"Браузер плагинов"},
                  {L"F9",L"Mixer",L"Микшер"},{L"F10",L"Settings",L"Настройки"},
                  {L"F11",L"Project Info",L"О проекте"},{L"Ctrl+E",L"Sample Lab",L"Редактор сэмплов"},
                  {L"Alt+O",L"Automation",L"Автоматизация"},{L"Ctrl+Shift+H",L"Restore Panels",L"Вернуть панели"} },
                { {L"P",L"Draw",L"Карандаш"},{L"B",L"Paint",L"Кисть"},{L"D",L"Erase",L"Ластик"},
                  {L"E",L"Select",L"Выделение"},{L"C",L"Slice",L"Разрез"},
                  {L"T",L"Mute",L"Отключение звука"},{L"Z",L"Zoom",L"Масштаб"},
                  {L"Ctrl+B",L"Duplicate",L"Дублировать"},{L"Ctrl+D",L"Deselect All",L"Снять выделение"},
                  {L"Ctrl+R",L"Export Audio",L"Экспорт аудио"} },
                { {L"Alt+A",L"Arpeggiate",L"Арпеджиатор"},{L"Alt+Q",L"Quantize",L"Квантизация"},
                  {L"Alt+R",L"Random Velocity",L"Разброс динамики"},{L"Alt+S",L"Strum",L"Перебор"},
                  {L"Ctrl+L",L"Legato",L"Легато"},{L"Ctrl+U",L"Chop",L"Разделить"},
                  {L"Ctrl+G",L"Glue",L"Объединить"},{L"Ctrl+↑ / ↓",L"Octave",L"Октава"},
                  {L"Alt+Y",L"Reverse Time",L"Обратить по времени"},{L"Shift+I",L"Invert",L"Инверсия"} }
            };
            const std::wstring groups[]={d(L"Workspace",L"Рабочая область"),d(L"Editing",L"Правка"),d(L"Notes",L"Ноты")};
            for(int col=0;col<3;col++){
                float xx=x+col*250;
                p.text(groups[col],{xx,y,232,26},15,textColor,true,0,false);
                p.line(xx,y+35,xx+232,y+35,lineColor);
                for(int row=0;row<10;row++){
                    auto& item=keys[col][row];float yy=y+46+row*32;
                    p.text(d(item.en,item.ru),{xx,yy,147,25},12,textColor,false,0,false);
                    p.text(ui::displayKeys(item.key),{xx+149,yy,83,25},12,crimson,true,2,false);
                }
            }
            p.text(ui::displayKeys(d(L"Ctrl+M   Metronome      Ctrl+P   Count-in      Ctrl+T   Musical Typing      Ctrl+Shift+M   Export MIDI",
                L"Ctrl+M   Метроном      Ctrl+P   Отсчёт      Ctrl+T   Игра с клавиатуры      Ctrl+Shift+M   Экспорт MIDI")),
                {x,y+384,w,24},12,muted,false,0,false);
            p.text(d(L"Ctrl+K   Find          Esc   Close          F12   Close All          Enter   Expand          Tab   Next Panel",
                L"Ctrl+K   Поиск          Esc   Закрыть          F12   Закрыть всё          Enter   Развернуть          Tab   Сменить окно"),
                {x,y+412,w,24},12,muted,false,0,false);
        }
    }
    std::unique_ptr<Bitmap>draculaPortrait,spaceBackdrop,customBackdrop,auroraLimb;
    std::string loadedBackdrop;
    bool draculaLoaded=false,startupLoading=false;
    std::unique_ptr<Bitmap> loadUiBitmap(int id,const wchar_t* name){
#ifdef __APPLE__
        auto file=(paths.binaries.parent_path()/L"Resources"/name).wstring();
        auto image=std::make_unique<Bitmap>(file.c_str());
        return image->GetLastStatus()==Ok?std::move(image):nullptr;
#else
        auto module=GetModuleHandleW(nullptr);
        auto resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
        if(!resource)return {};
        auto bytes=SizeofResource(module,resource);
        auto source=LockResource(LoadResource(module,resource));
        if(!source||!bytes)return {};
        auto memory=GlobalAlloc(GMEM_MOVEABLE,bytes);
        if(!memory)return {};
        auto data=GlobalLock(memory);
        if(!data){GlobalFree(memory);return {};}
        memcpy(data,source,bytes);
        GlobalUnlock(memory);
        IStream*stream=nullptr;
        if(FAILED(CreateStreamOnHGlobal(memory,TRUE,&stream))){GlobalFree(memory);return {};}
        std::unique_ptr<Bitmap> result;
        {
            Bitmap image(stream);
            if(image.GetLastStatus()==Ok)
                result.reset(image.Clone(0,0,image.GetWidth(),image.GetHeight(),PixelFormat32bppARGB));
        }
        stream->Release();
        return result;
#endif
    }
    void loadDracula(){
        if(!draculaLoaded){
            draculaLoaded=true;
            draculaPortrait=loadUiBitmap(220,L"pluto-realistic.png");
            spaceBackdrop=loadUiBitmap(223,L"pluto-milky-way.png");
            // Downsample the limb once. The transport never resizes the full photograph.
            if(auto photo=loadUiBitmap(224,L"pluto-horizon.jpg")){
                auroraLimb=std::make_unique<Bitmap>(740,170,PixelFormat32bppARGB);
                Graphics target(auroraLimb.get());
                const float w=photo->GetWidth(),h=photo->GetHeight(),slice=w*85/370;
                target.DrawImage(photo.get(),RectF(0,0,740,170),0,(h-slice)/2,w,slice,UnitPixel);
            }
        }
        ui::brandArtwork=draculaPortrait.get();
    }
    void paintSpaceBackdrop(Painter& p,Rect area) {
        auto*image=uiTheme==7&&customBackdrop?customBackdrop.get():spaceBackdrop.get();
        if(!image || area.w<=0 || area.h<=0)return;
        Gdiplus::ImageAttributes blend;
        ColorMatrix matrix{};
        for(int i=0;i<5;i++)matrix.m[i][i]=1;
        matrix.m[3][3]=uiTheme==3?.22f:.19f;
        blend.SetColorMatrix(&matrix);
        float imageWidth=image->GetWidth(),imageHeight=image->GetHeight();
        bool preset=image==spaceBackdrop.get();
        if(preset)imageHeight/=7;
        int tint=uiTheme==7||uiTheme==3?0:std::clamp(uiTheme,0,6);
        float cover=std::max(area.w/imageWidth,area.h/imageHeight);
        float cropW=area.w/cover,cropH=area.h/cover;
        p.g.DrawImage(image,area.f(),(imageWidth-cropW)*.5f,(preset?tint*imageHeight:0)+(imageHeight-cropH)*.5f,
            cropW,cropH,UnitPixel,&blend);
    }
    void drawLaunchOrbit(Painter&p){
        if(!introEnabled||animationLevel==0||introDismissed||!introTime)return;
        double t=(GetTickCount64()-introTime)/1000.;if(startupLoading)t=std::min(t,2.2);if(t>=3.8){introDismissed=true;return;}
        double opacity=clamp(std::min(t/.65,(3.8-t)/.9),0,1);opacity=opacity*opacity*(3-2*opacity);int a=int(opacity*255);
        p.fill({0,-workspaceTop(),width,height+workspaceTop()},Color(BYTE(a*.97),5,8,19));float cx=width/2,cy=height/2-50,sz=std::min(1.f,height/750.f);
        for(int i=0;i<5;i++){Pen orbit(alpha(crimson,int(a*(.11+i*.025))),.7f);float r=(85+i*26)*sz;p.g.DrawEllipse(&orbit,cx-r*1.65f,cy-r*.62f,r*3.3f,r*1.24f);}
        for(int i=0;i<(animationLevel==3?90:36);i++){float angle=i*2.399963f,r=110+(i*53%260),drift=motion?float(t)*.018f:0;p.circle(cx+cos(angle+drift)*r*sz,cy+sin(angle+drift)*r*.62f*sz,(i%3+1)*.45f,alpha(i%3?crimson:colors[1],int(a*(.22f+(i%7)*.055f))));}
        p.bat(cx,cy,5.1f*sz,alpha(crimson,a));
        p.text(L"P L U T O",{cx-260,cy+153*sz,520,65},43,alpha(textColor,a),true,1);
        p.text(L"Click to begin",{cx-240,cy+224*sz,480,24},10,alpha(muted,int(a*.62)),false,1);
    }

    #include "button_tooltips.inc"
    void importPatternMidi(){if(selected==MasterChannel)return;auto path=fileDialog(false,L"MIDI (*.mid;*.midi)\0*.mid;*.midi\0\0",L"mid",root/L"projects");if(path.empty())return;try{auto imported=readMidi(path);std::vector<Note>notes;for(auto&track:imported.tracks)for(auto&clip:track.clips)for(auto n:patternNotes(track,clip.pattern)){n.beat+=clip.beat;n.channel=track.midiChannel-1;if(n.beat<256){n.length=std::min(n.length,256-n.beat);notes.push_back(n);}}if(notes.size()>100000)throw std::runtime_error("MIDI contains too many notes for one pattern");history();auto&t=channel(selected);editNotes(t)=std::move(notes);double last=4;for(auto&n:editNotes(t))last=std::max(last,n.beat+n.length);double&length=t.activePattern?t.patterns[t.activePattern-1].length:t.patternLength;length=std::min(256.,std::ceil(last/4)*4);if(t.clips.empty())t.clips={{0,length,t.activePattern}};noteSelection.clear();selectedNote=-1;project.bars=std::max(project.bars,barsForEnd(length));changed();notify(L"MIDI импортирован в выбранный паттерн");}catch(const std::exception&e){error(e.what());}}
