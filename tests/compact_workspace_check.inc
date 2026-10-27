if(argc>2&&std::wstring(argv[1])==L"--compact-workspace-check"){
    auto path=fs::absolute(argv[2]);Json report={{"passed",false},{"audio_device_opened",false}};auto app=std::make_unique<App>();
    try{
        auto require=[](bool ok,const char*why){if(!ok)throw std::runtime_error(why);};
        app->root=path.parent_path()/L"compact-workspace-data";app->stateRoot=app->root/L"settings";fs::create_directories(app->stateRoot);app->settingsStore.initialize(app->settingsJson());
        GdiplusStartupInput input;require(GdiplusStartup(&app->gdipToken,&input,nullptr)==Ok,"GDI+ startup");
        app->window=CreateWindowExW(0,L"STATIC",L"Hidden compact workspace check",WS_OVERLAPPEDWINDOW,0,0,1440,960,nullptr,nullptr,instance,nullptr);require(app->window!=nullptr,"Hidden owner");SetWindowLongPtrW(app->window,GWLP_USERDATA,(LONG_PTR)app.get());
        app->introDismissed=true;app->catalogDone=true;app->animationLevel=0;app->uiTheme=0;app->applyTheme();app->project=demoProject();app->mixerDockVisible=true;app->leftPanelVisible=true;app->browserVisible=true;app->inspectorVisible=true;app->automationVisible=false;app->selected=0;app->mixerSelection={0};
        auto original=projectJson(app->project,app->root/L"unchanged.vamp");Json previews=Json::array(),metrics=Json::array();int cases=0;
        auto hit=[&](Action action,int index=-999){auto i=std::find_if(app->hits.begin(),app->hits.end(),[&](auto h){return h.action==action&&(index==-999||h.index==index);});require(i!=app->hits.end(),"Expected visible control");return *i;};
        auto overlap=[](auto a,auto b){return a.x<b.x+b.w-.1f&&b.x<a.x+a.w-.1f&&a.y<b.y+b.h-.1f&&b.y<a.y+a.h-.1f;};
        auto nativeClick=[&](Hit h){int x=(int)std::round((h.rect.x+h.rect.w*.5f)*app->scale-app->canvasScrollX),y=(int)std::round((h.rect.y+h.rect.h*.5f+26-app->headerLift())*app->scale-app->canvasScrollY);App::windowProc(app->window,WM_LBUTTONDOWN,0,MAKELPARAM(x,y));App::windowProc(app->window,WM_LBUTTONUP,0,MAKELPARAM(x,y));};
        auto render=[&](int w,int h,const std::wstring&name,bool save=false){
            RECT outer{0,0,w,h};AdjustWindowRectEx(&outer,WS_OVERLAPPEDWINDOW,FALSE,0);SetWindowPos(app->window,nullptr,0,0,outer.right-outer.left,outer.bottom-outer.top,SWP_NOACTIVATE|SWP_NOZORDER);
            HDC screen=GetDC(app->window),dc=CreateCompatibleDC(screen);HBITMAP bitmap=CreateCompatibleBitmap(screen,w,h);auto old=SelectObject(dc,bitmap);app->paint(dc);GdiFlush();
            if(save){Bitmap image(bitmap,nullptr);UINT n=0,bytes=0;GetImageEncodersSize(&n,&bytes);std::vector<BYTE>storage(bytes);auto codecs=(ImageCodecInfo*)storage.data();GetImageEncoders(n,bytes,codecs);auto file=path.parent_path()/L"compact-previews"/(name+L".png");fs::create_directories(file.parent_path());for(UINT i=0;i<n;i++)if(!wcscmp(codecs[i].MimeType,L"image/png"))require(image.Save(file.c_str(),&codecs[i].Clsid,nullptr)==Ok,"Full app preview saves");previews.push_back(utf8(file.wstring()));}
            SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(app->window,screen);cases++;
        };
        for(int language:{0,1})for(auto size:std::array<std::pair<int,int>,4>{{{1280,720},{1440,810},{1920,1080},{2560,1440}}})for(int mode:{0,1,2,3,7,9}){
            ui::language=language;app->mode=mode;app->transportCompact=false;app->openMenu=-1;app->deskOpen=false;app->mixerDockHeight=143;app->pianoEditorHeight=0;app->sequencerEditorWidth=0;
            report["current_case"]={{"width",size.first},{"height",size.second},{"language",language},{"mode",mode}};
            render(size.first,size.second,L"prepare");float expandedHeight=app->piano.h,expandedWork=app->work.h;
            if(mode==1){float previousGrid=app->height-202-231-app->pianoLaneHeight();require(expandedHeight-previousGrid>=80-.05f,"Shared geometry recovers 80 pixels over the previous full-height Piano roll");}
            auto undo=hit(Undo),redo=hit(Redo),first=hit(Tab,0);require(undo.rect.x<redo.rect.x&&redo.rect.x<first.rect.x,"Undo and Redo precede primary editors");
            require(std::count_if(app->hits.begin(),app->hits.end(),[](auto h){return h.action==Tab;})==5,"Only five primary editors occupy the navigation row");
            auto fold=hit(HeaderFold);nativeClick(fold);require(app->transportCompact,"Native click folds the transport");
            bool save=language==0&&size.first==1920&&(mode==0||mode==1||mode==2||mode==3);render(size.first,size.second,L"compact-"+number(mode),save);
            require(app->leftPanelVisible&&app->browserVisible&&app->inspectorVisible&&app->mixerDockVisible&&app->maximizedPane<0,"Compaction leaves working panels open");
            require(std::abs(app->work.h-expandedWork-36)<.05f,"Compact transport gives 36 logical pixels to the editor");
            if(mode==1)require(std::abs(app->piano.h-expandedHeight-36)<.05f,"Piano grid uses reclaimed transport height");
            for(auto action:{Play,Stop,Record,TempoDown,TempoUp,Loop,Motion,PatternPlayback,Open,Save,HeaderFold,StudioMenu,Devices,Plugins}){auto h=hit(action);require(h.rect.y-app->headerLift()>=0&&h.rect.x>=0&&h.rect.x+h.rect.w<=app->width,"Compact header retains transport and settings controls");}
            require(std::abs(app->tempoRect.y-hit(TempoDisplay).rect.y)<.01f,"Tempo wheel and right-click share drawn control coordinates");
            std::vector<Hit>nav;for(auto h:app->hits)if(h.action==Tab||h.action==StudioMenu||h.action==Undo||h.action==Redo||h.action==Devices||h.action==Plugins||h.action==ClickMenu)nav.push_back(h);
            for(size_t i=0;i<nav.size();i++)for(size_t j=i+1;j<nav.size();j++)require(!overlap(nav[i].rect,nav[j].rect),"Primary navigation buttons do not overlap");
            auto titleClose=hit(ClosePane,mode);for(auto h:app->hits)if(h.action==NewPattern||h.action==ZoomIn||h.action==BarsUp)require(!overlap(titleClose.rect,h.rect),"Window controls leave title controls accessible");
            if(mode==1&&app->pianoExpressionVisible){require(app->velocity.y>=app->piano.y+app->piano.h+47-.1f,"Piano scrollbar, splitter and property controls have separate rows");require(app->velocity.y+app->velocity.h<app->work.y+app->work.h,"Expression lane fits the workspace");}
            if(mode==0||mode==2){auto volume=hit(Volume,0);require(volume.rect.h>=25,"Mini mixer keeps usable fader travel");require(app->mixerStrips[0].y+app->mixerStrips[0].h<=app->height-34+.1f,"Mini mixer fits immediately above footer");}
            auto studio=hit(StudioMenu);nativeClick(studio);require(app->openMenu==8&&app->openCommands.size()==4,"Studio opens the secondary editors menu");render(size.first,size.second,L"menu");hit(MenuCommand,44);hit(MenuCommand,92);hit(MenuCommand,100);app->runCommand(44);require(app->mode==4&&app->editorVisible,"Sample Lab remains one menu selection away");app->mode=mode;app->openMenu=-1;
            render(size.first,size.second,L"refold");nativeClick(hit(HeaderFold));require(!app->transportCompact,"Native click restores full transport");render(size.first,size.second,L"expanded-"+number(mode),save);
            metrics.push_back({{"client_width",size.first},{"client_height",size.second},{"language",language},{"mode",mode},{"expanded_workspace_height",expandedWork},{"compact_gain",36}});
        }
        app->uiTheme=2;app->applyTheme();app->transportCompact=true;app->mode=0;render(1920,1080,L"gold-playlist",true);app->mode=1;render(1920,1080,L"gold-piano",true);
        // A binary toggle has no button face or outline in any state, including Cinema hover.
        app->mode=3;app->uiTheme=0;app->applyTheme();app->animationLevel=3;app->motion=true;app->mixerStrips[0]={10,10,90,80};
        for(auto action:{Mute,Solo,ArmAudio,MonitorAudio,MixerFreeze})for(bool active:{false,true}){
            Bitmap bitmap(120,100,PixelFormat32bppPARGB);{Graphics g(&bitmap);Painter p(g,app->fonts);p.fill({0,0,120,100},panel);app->hits.clear();app->mixerButton(p,action==Mute?L"M":action==Solo?L"S":action==MixerFreeze?L"❄":action==ArmAudio?L"REC":L"MON",{20,30,50,24},action,active,0);auto h=hit(action);app->cinemaClicked(h);app->cinemaModals(p);}
            for(auto point:std::array<std::pair<int,int>,4>{{{20,34},{69,34},{24,30},{65,30}}}){Color c;bitmap.GetPixel(point.first,point.second,&c);require(c.GetValue()==panel.GetValue(),"Mixer toggle perimeter remains frameless, including press animation");}
        }
        app->animationLevel=0;app->resetCinema();app->mode=0;app->transportCompact=true;app->project=demoProject();app->automationVisible=true;render(1440,810,L"inline-automation",true);
        require(app->autoLane.y>=app->arrangement.y+app->arrangement.h+46-.01f,"Inline automation header clears the Playlist scrollbar");
        app->loadingTasks={{1,L"Loading audio",L"Verification",.5}};RECT client{};GetClientRect(app->window,&client);auto footer=app->loadingFooterRect(client);require(footer.bottom==client.bottom&&footer.top>=client.bottom-(LONG)ceil(29*app->scale),"Loading status stays at the actual bottom when transport is compact");app->loadingTasks.clear();
        app->automationVisible=false;app->mode=1;app->transportCompact=true;app->saveSettings();auto loaded=std::make_unique<App>();loaded->stateRoot=app->stateRoot;loaded->loadSettings();require(loaded->transportCompact,"Compact preference persists");
        require(projectJson(app->project,app->root/L"unchanged.vamp")==original,"Layout and menu operations leave musical content unchanged");
        report.update({{"passed",true},{"full_window_render_cases",cases},{"layouts",metrics},{"native_window_click_mapping",true},{"settings_persistence",true},{"primary_navigation_priority",true},{"frameless_mixer_toggles",true},{"piano_grid_gain_over_0421",80},{"compact_additional_gain",36},{"previews",previews}});
    }catch(const std::exception&e){report["error"]=e.what();}
    if(app->window)DestroyWindow(app->window);app->window=nullptr;app.reset();fs::create_directories(path.parent_path());std::ofstream(path)<<report.dump(2);bool passed=report.value("passed",false);LocalFree(argv);CoUninitialize();return passed?0:1;
}
