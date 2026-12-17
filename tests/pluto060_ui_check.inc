if(argc>2&&std::wstring(argv[1])==L"--pluto-ui-check"){
    auto destination=fs::absolute(argv[2]);Json report={{"passed",false},{"audio_device_opened",false}};auto app=std::make_unique<App>();
    try{
        auto require=[](bool ok,const char*message){if(!ok)throw std::runtime_error(message);};
        app->root=destination.parent_path()/L"pluto-ui-data";app->stateRoot=app->root/L"state";app->paths.data=app->root;app->paths.state=app->stateRoot;app->paths.installed=false;fs::create_directories(app->stateRoot);app->settingsStore.initialize(app->settingsJson());
        GdiplusStartupInput input;require(GdiplusStartup(&app->gdipToken,&input,nullptr)==Ok,"Graphics initialization");app->loadDracula();require(ui::brandArtwork&&ui::brandArtwork==app->draculaPortrait.get(),"All editors share the real Pluto artwork");
        require(app->spaceBackdrop&&app->spaceBackdrop->GetWidth()>0&&app->spaceBackdrop->GetHeight()%7==0,"Milky Way texture is embedded");
        auto face=ui::makeInterfaceFont(13);FontFamily family;wchar_t fontName[LF_FACESIZE]{};face->GetFamily(&family);family.GetFamilyName(fontName);require(std::wstring(fontName)==ui::InterfaceFont,"The embedded Manrope font is available");
        auto theme=app->themeFromPalette(0);theme.backdrop=utf8((fs::current_path()/L"assets/pluto-realistic.png").wstring());
        app->customTheme=readTheme(themeJson(theme));app->uiTheme=7;app->applyTheme();require(app->customBackdrop!=nullptr,"A saved theme reloads its own image");
        report["font_and_theme_backdrops"]=true;
        app->window=CreateWindowExW(0,L"STATIC",L"Hidden Pluto check",WS_OVERLAPPEDWINDOW,-30000,-30000,1480,900,nullptr,nullptr,instance,nullptr);require(app->window!=nullptr,"Hidden rendering window");
        app->introDismissed=true;app->animationLevel=0;app->motion=false;app->project=demoProject();app->selected=0;app->mixerSelection={0};app->uiTheme=3;app->applyTheme();
        int sc=configureMixerSend(app->project,0,1,true);configureMixerSend(app->project,0,2,false);app->mode=3;
        auto paint=[&]{HDC dc=GetDC(app->window);app->paint(dc);ReleaseDC(app->window,dc);};
        auto capture=[&](const std::wstring&name){Bitmap image(app->paintBitmap,nullptr);UINT count=0,size=0;GetImageEncodersSize(&count,&size);std::vector<BYTE>data(size);auto encoders=(ImageCodecInfo*)data.data();GetImageEncoders(count,size,encoders);auto file=destination.parent_path()/L"pluto-previews"/(name+L".png");fs::create_directories(file.parent_path());for(UINT n=0;n<count;n++)if(!wcscmp(encoders[n].MimeType,L"image/png"))require(image.Save(file.c_str(),&encoders[n].Clsid,nullptr)==Ok,"Save UI preview");};
        require(app->auroraLimb!=nullptr,"Pluto horizon is embedded");
        #include "workspace608_check.inc"
        if(argc>3){
            auto original=app->project;
            app->project=loadProject(fs::absolute(argv[3]));app->mode=0;app->publish();
            for(int lang:{0,1}){
                ui::language=lang;
                for(int editor:{0,1,3}){
                    app->mode=editor;paint();auto area=app->arrangement;
                    capture(std::wstring(lang?L"ru-":L"en-")+(editor==0?L"orbit":editor==1?L"orbit-piano":L"orbit-mixer"));
                    if(editor==0){
                        app->uiTheme=0;app->applyTheme();paint();
                        require(area.x==app->arrangement.x&&area.y==app->arrangement.y&&area.w==app->arrangement.w&&area.h==app->arrangement.h,"Unchanged playlist bounds");
                        app->uiTheme=3;app->applyTheme();
                    }
                }
            }
            #include "orbit608_preview.inc"
            app->project=std::move(original);app->mode=3;app->publish();ui::language=0;
        }
        auto fontDC=GetDC(app->window);
        auto oldFace=SelectObject(fontDC,ui::nativeFont());
        wchar_t actual[LF_FACESIZE]{};
        GetTextFaceW(fontDC,LF_FACESIZE,actual);
        SelectObject(fontDC,oldFace);ReleaseDC(app->window,fontDC);
        require(std::wstring(actual)==L"Manrope","Native controls resolve to Manrope");
        for(const auto& item:ui::captions){
            require(*item.en&&*item.ru&&ui::exactCaption(item.key)==&item,"Unique UI keys with both languages");
            for(int language:{0,1}){
                ui::language=language;
                require(ui::translate(item.key)==(language?item.ru:item.en),"Display exact localized label");
            }
        }
        require(App::poolLength(4,false)==L"1 такт"&&App::poolLength(6,false)==L"1,50 такта","Musical lengths in Russian");
        ui::language=0;
        require(App::poolLength(4,false)==L"1 bar"&&App::poolLength(6,false)==L"1.50 bars","Musical lengths in English");
        ui::language=1;
        report["captions"]=std::size(ui::captions);
        report["native_font"]=utf8(actual);
        require(ui::barCount(1)==L"1 такт"&&ui::barCount(2)==L"2 такта"&&ui::barCount(11)==L"11 тактов"&&
            ui::barCount(21)==L"21 такт"&&ui::pluginCount(13)==L"13 плагинов","Plural forms");
        app->readPanelWidths(Json{{"browserWidth",260},{"inspectorWidth",234}});
        require(app->browserWidth==App::defaultBrowserWidth&&app->inspectorWidth==App::defaultInspectorWidth,"Compact defaults replace legacy defaults");
        app->readPanelWidths(Json{{"browserWidth",279},{"inspectorWidth",250}});
        require(app->browserWidth==279&&app->inspectorWidth==250,"Keep custom sizes");
        app->readPanelWidths(Json{{"browserWidth",260},{"inspectorWidth",234},{"panelLayoutVersion",1}});
        require(app->browserWidth==260&&app->inspectorWidth==234,"Keep a restored width after migration");
        app->readPanelWidths(Json::object());
        paint();capture(L"mixer-sidechain");
        auto session=app->topMenuItem(0),help=app->topMenuItem(App::topMenuCount-1);
        require(std::abs(session.x+help.x+help.w-app->width)<.01f,"Top menu group is centered");
        app->mouseDown(help.x+help.w/2,help.y+help.h/2);paint();
        require(app->openMenu==int(App::topMenuCount-1)&&app->menuDrop.x<=help.x&&
                app->menuDrop.x+app->menuDrop.w<=app->width,"Help opens in bounds from the centered menu");
        app->openMenu=-1;paint();
        int language=ui::language;
        ui::language=1;
        require(ui::translate(L"User Sounds")==L"Твои звуки"&&ui::translate(L"User Plugins")==L"Твои плагины","Personal library labels are localized in Russian");
        ui::language=0;
        require(ui::translate(L"User Sounds")==L"Your Sounds"&&ui::translate(L"User Plugins")==L"Your Plugins","Personal library labels are localized in English");
        ui::language=language;
        report["centered_menu_and_personal_labels"]=true;
        bool port=false,knob=false;Hit gain{};
        for(auto h:app->hits){if(h.action==MixerRoutePort&&h.index==1)port=true;if(h.action==SidechainGain&&h.index==0&&h.extra==sc){gain=h;knob=true;break;}}
        // The knob may precede the arrow in hit order, so inspect the arrow separately.
        for(auto h:app->hits)port|=h.action==MixerRoutePort&&h.index==1;
        require(port&&knob,"Destination arrow and sidechain amount knob are available");
        float x=gain.rect.x+gain.rect.w/2,y=gain.rect.y+gain.rect.h/2;auto undoBefore=app->undoStack.size();app->mouseDown(x,y);app->mouseMove(x,y-20);app->mouseUp();require(app->project.tracks[0].sends[sc].gain>1&&app->project.tracks[0].sends[sc].gain<=1.5,"Knob drag adjusts detector level");require(app->undoStack.size()==undoBefore+1,"One knob gesture creates one undo step");
        require(app->project.tracks[0].output==MasterChannel,"Sidechain leaves source playback routed to Master");app->toggleMixerPort(1);require(mixerSendSlot(app->project,0,1)<0,"Destination arrow disconnects the route");
        report["sidechain_knob_and_arrow"]=true;report["real_logo_shared"]=true;report["icon_count"]=int(ui::ButtonIcon::Sparkles);
        app->openDesk();app->deskTab=6;paint();capture(L"production");app->closeDesk();
        for(int mode=0;mode<6;mode++){app->mode=mode;paint();capture(L"editor-"+std::to_wstring(mode));}
        for(int lang:{0,1}){
            ui::language=lang;
            auto prefix=std::wstring(lang?L"ru-":L"en-");
            app->runCommand(108);require(app->deskOpen&&app->deskTab==6,"Open production tools");
            for(int id=1;id<=20;id++){
                if(id==15)continue;
                app->deskAction(1000+id);paint();require(app->productionTool==id,"Select production tool");
                for(auto&hit:app->hits)require(hit.rect.x>=0&&hit.rect.y>=0&&hit.rect.x+hit.rect.w<=app->width&&hit.rect.y+hit.rect.h<=app->height,"Production controls fit the workspace");
                capture(prefix+L"tool-"+std::to_wstring(id));if(id==4)capture(prefix+L"production");
            }
            app->closeDesk();app->selectTool(1);
            for(int i:{0,1,2,3,4,7,9}){
                app->mode=i;paint();capture(prefix+L"editor-"+std::to_wstring(i));
                for(auto&h:app->hits){
                    if(h.action==Tab||h.action==StudioMenu||h.action==Devices||h.action==Plugins||h.action==OpenDesk||h.action==BrowserTab){
                        require(app->actionIcon(h.action,h.index)!=ui::ButtonIcon::None&&app->iconOnly(h.action,h.label),"Icon-only navigation");
                        require(!app->buttonHelp(h).title.empty(),"Every navigation icon has a title");
                    }
                }
                if(i==0){
                    for(auto h:app->hits)if(h.action==Tab&&h.index==1){
                        app->tooltipsEnabled=true;app->hoverMouseInside=true;app->gestureX=h.rect.x+h.rect.w/2;app->gestureY=h.rect.y+h.rect.h/2;
                        app->updateToolHint(app->gestureX,app->gestureY);app->hoverStarted=GetTickCount64()-300;app->refreshToolHint();
                        require(app->hoverVisible&&app->hoverTitle==(lang?L"Пиано-ролл":L"Piano Roll"),"Localized piano hover title");
                        paint();capture(prefix+L"hover");app->hoverMouseInside=app->hoverVisible=false;app->hoverTool=-1;break;
                    }
                }
            }
            app->mode=0;
            app->settingsOpen=true;
            for(int i=0;i<5;i++){app->settingsTab=i;paint();capture(prefix+L"settings-"+std::to_wstring(i));}
            app->settingsOpen=false;app->settingsTab=0;
            app->exportSettingsOpen=true;paint();capture(prefix+L"export");app->exportSettingsOpen=false;
            app->showTopMenu(4);paint();capture(prefix+L"menu");app->openMenu=-1;
            app->readPanelWidths(Json{{"browserWidth",1},{"inspectorWidth",1}});
            app->browserTab=1;app->refreshBrowser();paint();capture(prefix+L"minimum");
            for(auto& hit:app->hits){
                if(hit.action==Mute||hit.action==Solo||hit.action==MonitorAudio||hit.action==ArmAudio||
                   hit.action==BrowserStar||hit.action==BrowserLoad||hit.action==InstrumentSlot||hit.action==ToggleFx)
                    require(hit.rect.x>=0&&hit.rect.x+hit.rect.w<=app->width,"Narrow panel control fits window");
            }
            app->browserTab=0;app->refreshBrowser();
            app->readPanelWidths(Json::object());
        }
        const int designWidths[]={980,1280,1920},designHeights[]={640,720,1080};
        auto overlap=[](Rect a,Rect b){
            return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;
        };
        auto transportHit=[](Action action){
            switch(action){
            case Play:case Stop:case Record:case TempoDisplay:case TimeSignature:case Loop:
            case ClickMenu:case PatternPlayback:case HeaderFold:case Open:case Save:
            case BrowserToggle:case Undo:case Redo:case Tab:case StudioMenu:case OpenDesk:case Motion:case Devices:case Plugins:
                return true;
            default:return false;
            }
        };
        for(int size=0;size<3;size++){
            SetWindowPos(app->window,nullptr,-30000,-30000,designWidths[size],designHeights[size],SWP_NOACTIVATE|SWP_NOZORDER);
            for(int locale=0;locale<2;locale++)for(bool compact:{false,true}){
                ui::language=locale;app->transportCompact=compact;app->mode=1;
                paint();
                for(int column=0;column<5;++column){
                    auto n=app->counterNumbers[column],label=app->counterLabels[column];
                    require(std::abs(n.x+n.w*.5f-label.x-label.w*.5f)<.001f,"Each number is centered above its own label");
                    require(n.y==app->counterNumbers[0].y&&label.y==app->counterLabels[0].y,"Both readout rows remain level");
                    require(n.y+n.h<=label.y+2.f&&label.y+label.h<=app->transportCenter()+app->transportHeight()*.5f,"Counter fits both transport heights");
                }
                if(size==2){
                    const double savedTempo=app->project.bpm,savedBeat=app->engine.beat.load();
                    app->project.bpm=compact?128.75:112;app->engine.beat.store(compact?353.625:0);
                    paint();capture(std::wstring(L"counter-")+(locale?L"ru":L"en")+(compact?L"-compact":L"-full"));
                    app->project.bpm=savedTempo;app->engine.beat.store(savedBeat);paint();
                }
                std::vector<Rect> controls;
                const float toolbarCenter=108;
                for(const auto&hit:app->hits)if(hit.rect.y<144&&transportHit(hit.action)){
                    if(hit.rect.y<91)require(std::abs(hit.rect.y+hit.rect.h*.5f-app->transportCenter()-app->headerLift())<.01f,"Transport controls share one axis");
                    if(hit.rect.y>=91)require(std::abs(hit.rect.y+hit.rect.h*.5f-toolbarCenter)<.01f,"Workspace tab and icon centers align");
                    require(hit.rect.x>=0&&hit.rect.x+hit.rect.w<=app->width,"Toolbar control fits window");
                    for(Rect other:controls)require(!overlap(hit.rect,other),"Toolbar controls do not overlap");
                    controls.push_back(hit.rect);
                }
                require(controls.size()>=21,"Transport and workspace buttons are available");
                auto rail=std::find_if(app->navBars.begin(),app->navBars.end(),[](const auto&bar){return bar.id==2;});
                require(rail!=app->navBars.end(),"Piano horizontal scroll remains visible");
                const auto thumb=App::scrollThumb(*rail);
                require(thumb.length>0&&thumb.travel>=0&&thumb.offset<=thumb.travel,"Scroll thumb fits horizontal rail");
                std::vector<Rect> pianoControls{rail->rail};
                for(const auto&hit:app->hits){
                    if(hit.action!=PianoExpressionToggle&&hit.action!=PianoTimeStep&&
                       !(hit.action==ScalarSlider&&hit.index==0))continue;
                    require(std::abs(hit.rect.y+hit.rect.h*.5f-rail->rail.y-rail->rail.h*.5f)<.01f,"Piano navigation controls align");
                    for(Rect other:pianoControls)require(!overlap(hit.rect,other),"Piano navigation controls do not overlap");
                    pianoControls.push_back(hit.rect);
                }
                require(pianoControls.size()==5,"Piano navigation row has all controls");
                if(size<2&&compact)capture(L"compact-piano-"+std::to_wstring(designWidths[size])+L"-"+std::to_wstring(locale));
                app->mode=0;paint();
                std::vector<Rect> playlistControls;
                for(const auto&hit:app->hits){
                    if(hit.rect.x<app->work.x||hit.rect.x>=app->work.x+app->work.w||
                       hit.rect.y<app->work.y||hit.rect.y>app->work.y+14)continue;
                    if(hit.action!=PlaylistCustomize&&hit.action!=AddTrack&&hit.action!=AddTrackCount&&
                       hit.action!=BarsUp&&hit.action!=ScalarSlider&&hit.action!=WorkflowTools&&
                       hit.action!=MaximizePane&&hit.action!=ClosePane)continue;
                    for(Rect other:playlistControls)require(!overlap(hit.rect,other),"Playlist zoom, bars and track controls do not overlap");
                    playlistControls.push_back(hit.rect);
                }
                require(playlistControls.size()==10,"Top playlist row shows all its controls");
                for(bool settings:{true,false}){
                    app->settingsOpen=settings;app->exportSettingsOpen=!settings;paint();
                    for(const auto&hit:app->hits)require(hit.rect.x>=0&&hit.rect.x+hit.rect.w<=app->width&&hit.rect.y>=0&&hit.rect.y+hit.rect.h<=app->height,"Modal control fits the workspace");
                }
                app->settingsOpen=false;app->exportSettingsOpen=false;
            }
        }
        ui::language=language;
        report["transport_and_piano_layout_cases"]=12;
        #include "production_check.inc"
        report["passed"]=true;DestroyWindow(app->window);app->window=nullptr;
    }catch(const std::exception&e){report["error"]=e.what();}
    fs::create_directories(destination.parent_path());std::ofstream(destination)<<report.dump(2);return report["passed"]?0:1;
}
