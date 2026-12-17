        {
            auto language=ui::language;
            auto isolated=[&](auto check,const char* name){
                auto test=std::make_unique<App>();
                test->window=app->window;test->root=app->root;test->stateRoot=app->stateRoot/name;
                test->paths.data=test->root;test->paths.state=test->stateRoot;test->paths.installed=false;
                fs::create_directories(test->stateRoot);test->settingsStore.initialize(test->settingsJson());
                test->introDismissed=true;test->animationLevel=0;test->motion=false;
                try{(test.get()->*check)();report[name]=true;}
                catch(const std::exception&e){report[name]=e.what();test->window=nullptr;throw;}
                test->window=nullptr;ui::language=language;
            };
            std::make_unique<App>()->checkPanels608();report["panels608"]=true;
            isolated(&App::checkImport608,"import608");
            isolated(&App::checkComposer608,"composer608");
            isolated(&App::checkMixer061,"mixer608");
            isolated(&App::checkPiano061,"piano608");
            isolated(&App::checkBrowser061,"browser608");
            isolated(&App::checkSequence061,"sequence608");
            isolated(&App::checkLab061,"lab608");
            isolated(&App::checkAutomation061,"automation608");
            auto test=std::make_unique<App>();
            auto& m=*test;m.window=app->window;m.project=App::emptyProject();
            m.project.bars=96;m.mode=0;m.project.tracks.resize(3);m.project.tracks[2].name="Midnight";
            m.project.tracks[1].clips.push_back({12,8});m.project.tracks[1].clips.push_back({35,3});
            m.project.markers.push_back({18,"Bridge",1});
            for(int locale:{1,0}){
                ui::language=locale;m.openQuickFind();
                auto find=[&](std::wstring words,App::QuickKind kind,int id){
                    m.quickQuery=words;m.quickFilter();
                    require(!m.quickResults.empty(),"Search returned no matches");
                    auto entry=m.quickList[m.quickResults.front()];
                    require(entry.kind==kind&&entry.id==id,"Unexpected first search result");
                };
                require(m.quickList.size()>65,"Missing command entries");
                find(L"РЕНДЕР",App::QuickKind::Command,5);
                find(L"LUFS",App::QuickKind::Production,20);
                find(L"Midni",App::QuickKind::Track,2);
                m.quickKey(VK_RETURN);require(m.selected==2&&!m.quickOpen,"Track search selects destination");
                m.openQuickFind();find(L"bridge",App::QuickKind::Marker,0);
                m.quickRun();require(m.engine.seek==18&&m.selectedMarker==0,"Marker jumps to requested beat");
                m.openQuickFind();m.quickQuery=L"zzz000zzz";m.quickFilter();m.quickKey(VK_RETURN);
                require(m.quickOpen&&m.quickResults.empty(),"Empty search cannot dispatch commands");
                m.quickKey(VK_ESCAPE);
            }
            ui::language=language;m.viewStart=24;m.visibleBars=8;m.arrangement={240,230,800,400};
            m.zoomPlaylistAt(440,WHEEL_DELTA);
            require(std::abs(m.viewStart+m.visibleBars-32)<1.e-6,"Zoom anchor stays under mouse");
            m.clipSelection={{1,1}};double old=m.visibleBars,at=m.viewStart;
            m.songViewAction(FitMusic);require(m.visibleBars<1&&m.viewStart<=35&&m.viewStart+4*m.visibleBars>=38,"Fit selected clips");
            m.songViewAction(FitMusic);require(m.viewStart==at&&m.visibleBars==old,"Restore previous view");
            m.playFollow=true;m.engine.playing=true;m.engine.beat=65;m.preparePlaylistView();
            require(m.viewStart<65&&m.viewStart+m.visibleBars*4>65,"Follow playback");
            m.editGesture=true;at=m.viewStart;m.engine.beat=120;m.preparePlaylistView();
            require(m.viewStart==at,"Following playback must not steal a drag");
            m.engine.playing=false;m.editGesture=false;m.rebuildSongMap();
            require(m.songMapCache.size()==2,"Song overview reads both clips");
            m.project.name="Keep me";
            for(int state:{0,1,2,3}){
                m.projectLoadGeneration=m.importGeneration;m.projectLoadRevision=m.projectRevision;
                m.projectLoadResult=std::make_unique<Project>(App::emptyProject());
                m.projectLoadBusy=true;m.projectLoadDone=true;
                if(state==0)++m.importGeneration;
                m.recording=state==1;m.exportBusy=state==2;m.editGesture=state==3;
                m.finishProjectLoad();
                require(m.project.name=="Keep me"&&!m.projectLoadBusy&&!m.projectLoadResult&&!m.exportControl.cancel,"Late load must preserve current project and render");
                m.recording=false;m.exportBusy=false;m.editGesture=false;
            }
            report["stale_load608"]=true;
            m.playlistTracksFocused=true;m.playlistSelectedTracks={1,2};m.pendingRevealTrack=2;
            ++m.importGeneration;m.select(0);
            require(!m.playlistTracksFocused&&m.playlistSelectedTracks.empty()&&m.pendingRevealTrack<0,"No stale playlist track selection");
            m.audioImports.push_back({L"never-open-this.wav",0,true,0,m.importGeneration-1});
            m.startAudioImport();
            require(m.audioImports.empty()&&!m.audioImportWorker.joinable(),"Old imports must be dropped before decoding");
            m.window=nullptr;report["search_and_playlist608"]=true;
        }
