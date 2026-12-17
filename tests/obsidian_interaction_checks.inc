        // Functional colours are independent of the user theme and agree between
        // the inspector, transport and custom mixer-strip button wrappers.
        using Tone=ui::ButtonTone;
        require(app->buttonActionTone(MixerFreeze)==Tone::Freeze&&app->buttonActionTone(Play)==Tone::Positive,"Freeze has its own ice-blue role, distinct from playback green");
        require(app->buttonActionTone(Mute)==Tone::Warning&&app->buttonActionTone(Solo)==Tone::Solo&&app->buttonActionTone(MonitorAudio)==Tone::Monitor,"Mute, Solo and Monitor use distinct roles");
        require(app->buttonActionTone(Record)==Tone::Record&&app->buttonActionTone(ArmAudio)==Tone::Record&&app->buttonActionTone(Tab)==Tone::Accent&&app->buttonActionTone(PianoTool)==Tone::Accent,"Recording stays red; navigation keeps the theme accent");
        int semanticCases=0;
        for(int theme=0;theme<8;theme++){
            app->uiTheme=theme;app->applyTheme();auto palette=app->buttonPalette();std::set<COLORREF>selectedColours;
            for(auto tone:{Tone::Positive,Tone::Record,Tone::Warning,Tone::Solo,Tone::Monitor,Tone::Blue,Tone::Purple,Tone::Freeze}){
                ui::ButtonState on;on.selected=true;on.tone=tone;auto fill=ui::buttonColours(palette,on).face;selectedColours.insert(fill);auto ink=ui::buttonInk(palette,on);double a=ui::buttonLuminance(ink),b=ui::buttonLuminance(fill);require((std::max(a,b)+.05)/(std::min(a,b)+.05)>=4.5,"Semantic active labels stay readable in every theme");
                auto off=on;off.selected=false;require(ui::buttonColours(palette,off).face==ui::buttonColours(palette).face,"Deactivated buttons return to graphite");on.enabled=false;ui::ButtonState disabled;disabled.enabled=false;require(ui::buttonColours(palette,on).face==ui::buttonColours(palette,disabled).face&&ui::buttonColours(palette,on).face!=fill,"Disabled controls cannot appear active");semanticCases++;
            }
            require(selectedColours.size()==8,"Functional colours, including Freeze, remain distinct in every theme");
        }
        app->uiTheme=0;app->applyTheme();app->animationLevel=2;
        {Bitmap b(1000,156,PixelFormat32bppPARGB);Graphics g(&b);Painter p(g,app->fonts);p.fill({0,0,1000,156},bg);const wchar_t*labels[]={L"Freeze",L"Play",L"Mute",L"Solo",L"Monitor",L"Loop",L"REC"};Action actions[]={MixerFreeze,Play,Mute,Solo,MonitorAudio,Loop,Record};for(int i=0;i<7;i++){app->button(p,labels[i],{16+i*140.f,43,128,33},actions[i],true);app->button(p,labels[i],{16+i*140.f,89,128,33},actions[i],false);}images.push_back(save(b,L"functional-colours"));}

        auto savedProject=app->project;auto savedData=projectJson(savedProject,app->root/L"state.pluto");app->project=App::emptyProject();app->project.tracks.resize(12);app->project.tracks[0].name="Kick";app->project.tracks[1].name="Bass";app->project.tracks[2].name="Vocal";app->project.tracks[3].name="Pad";
        for(int i=1;i<=7;i++){app->project.tracks[0].sends.push_back({i,i==1?.5f:std::min(1.5f,i*.2f),true,i%2==0});}
        app->project.tracks[1].frozen=true;app->project.tracks[2].mute=true;app->project.tracks[3].solo=true;app->project.tracks[4].monitor=true;app->project.tracks[5].armed=true;app->selected=0;app->mode=3;app->height=900;app->trackOffset=0;
        int routeLayouts=0;
        for(int language:{0,1})for(int width:{600,900,1380})for(int page:{0,1,2,99}){
            ui::language=language;app->work={24,168,(float)width,698};app->width=width+48;app->sidechainPage=page;app->hits.clear();Bitmap b(width+48,900,PixelFormat32bppPARGB);{Graphics g(&b);Painter p(g,app->fonts);p.fill({0,0,(float)width+48,900},bg);app->mixer(p,false);}
            int count=0;for(auto&h:app->hits)if(h.action==SidechainGain||h.action==SidechainMode||h.action==SidechainLinkMenu||h.action==SidechainRemove){require(h.rect.x>=app->work.x&&h.rect.x+h.rect.w<=app->work.x+app->work.w&&h.rect.y+h.rect.h<app->height-59,"Sidechain controls fit every tested layout");if(h.action==SidechainGain)count++;}require(count==(page>=2?1:3),"Sidechain paging keeps all routes accessible");routeLayouts++;
            if(width==1380&&language==0&&page==0)images.push_back(save(b,L"mixer-sidechain"));
        }
        for(int height:{790,850,900})for(int page:{0,99}){
            app->height=(float)height;app->width=948;app->work={24,168,900,(float)height-202};app->sidechainPage=page;app->hits.clear();Bitmap b(948,height,PixelFormat32bppPARGB);{Graphics g(&b);Painter p(g,app->fonts);p.fill({0,0,948,(float)height},bg);app->mixer(p,false);}
            int count=0;for(const auto&h:app->hits)if(h.action==SidechainGain){count++;require(h.rect.y>=168&&h.rect.y+h.rect.h<height-59,"Sidechain rows fit short application windows");}require(count>=1&&count<=app->sidechainRows(),"Short windows retain access to every route through paging");float routeHeight=55+48*app->sidechainRows(),faderTop=168+65+124+app->mixerFxRows*26+56,faderBottom=height-67-routeHeight-98;require(faderBottom-faderTop>=24,"Sidechain panel leaves usable mixer fader travel on short windows");routeLayouts++;
        }
        app->height=900;app->project.tracks[1].frozen=false; // The static state preview above has no rendered freeze cache.
        app->width=1440;app->work={24,168,1380,698};app->sidechainPage=0;ui::language=0;app->hits.clear();{Bitmap b(1440,900,PixelFormat32bppPARGB);Graphics g(&b);Painter p(g,app->fonts);app->mixer(p,false);}
        auto gainHit=std::find_if(app->hits.begin(),app->hits.end(),[](const auto&h){return h.action==SidechainGain&&h.index==0&&h.extra==0;});require(gainHit!=app->hits.end(),"Visible route has an Amount target");auto gh=*gainHit;float x=gh.rect.x+10,y=gh.rect.y+20;app->mouseDown(x,y);app->mouseMove(x,y-25);app->mouseUp();require(std::abs(app->project.tracks[0].sends[0].gain-.75f)<.0001f,"Amount vertical drag updates the actual send");app->wheel(x,y,WHEEL_DELTA);require(std::abs(app->project.tracks[0].sends[0].gain-.775f)<.0001f,"Amount wheel updates the actual send");
        bool pre=app->project.tracks[0].sends[0].preFader;app->action({SidechainMode,{},0,0});require(app->project.tracks[0].sends[0].preFader!=pre&&app->project.tracks[0].sends.size()==7,"PRE / POST toggles the existing route");app->action({SidechainRemove,{},0,6});require(app->project.tracks[0].sends.size()==6,"Remove deletes only the chosen route");
        app->project=savedProject;app->pendingPublish=false;app->selected=0;app->mode=0;app->sidechainFocusSource=app->sidechainFocusSlot=-1;app->trackOffset=0;app->mixerSelection={0};app->engine.playing=false;

        // Deterministic animation time: compare entry/mid/settled pixels without
        // sleeping or pumping a live desktop. Static content and hit geometry
        // must match once a transition finishes, and OFF must paint no effects.
        app->animationLevel=3;app->motion=true;app->leftPanelVisible=app->inspectorVisible=false;app->settingsOpen=app->exportSettingsOpen=app->generatorOpen=app->deskOpen=false;app->openMenu=-1;app->work={24,168,1380,698};
        auto pixels=[](Bitmap&b){BitmapData data{};Gdiplus::Rect r(0,0,(INT)b.GetWidth(),(INT)b.GetHeight());std::vector<BYTE>out(b.GetWidth()*b.GetHeight()*4);if(b.LockBits(&r,ImageLockModeRead,PixelFormat32bppPARGB,&data)!=Ok)throw std::runtime_error("Animation pixel lock");for(UINT y=0;y<b.GetHeight();y++)memcpy(out.data()+y*b.GetWidth()*4,(BYTE*)data.Scan0+y*data.Stride,b.GetWidth()*4);b.UnlockBits(&data);return out;};
        int cinemaViews=0;
        for(int mode:{0,1,2,3,4,7,9}){
            app->resetCinema();app->mode=mode;app->cinemaClockOverride=10000;std::vector<BYTE>entry,mid,settled,later;auto prior=projectJson(app->project,app->root/L"state.pluto");
            for(int tick:{0,200,700,1000}){
                app->cinemaClockOverride=10000+tick;app->hits.clear();app->navBars.clear();Bitmap b(1440,900,PixelFormat32bppPARGB);
                {Graphics g(&b);Painter p(g,app->fonts);p.fill({0,0,1440,900},bg);app->header(p);if(mode==0)app->playlist(p);if(mode==1)app->pianoRoll(p);if(mode==2)app->sequencer(p);if(mode==3)app->mixer(p,false);if(mode==4)app->audioEditor(p);if(mode==7)app->automationEditor(p);if(mode==9)app->arrangerView(p);app->cinemaPanels(p);app->cinemaModals(p);}
                auto data=pixels(b);if(tick==0)entry=data;if(tick==200)mid=data;if(tick==700)settled=data;if(tick==1000)later=data;
                if(tick==200)images.push_back(save(b,L"cinema-view-"+number(mode)));
            }
            require(entry!=mid&&mid!=settled,"Cinema reveals change smoothly between frames");require(settled==later&&!app->cinemaAnimating(),"Cinema settles to identical pixels and stops requesting frames");require(projectJson(app->project,app->root/L"state.pluto")==prior,"Cinema does not edit project content");cinemaViews++;
        }
        {Bitmap b(400,200,PixelFormat32bppPARGB);Graphics g(&b);Painter p(g,app->fonts);p.fill({0,0,400,200},panel);auto original=pixels(b);app->animationLevel=0;app->cinemaEntrance(p,0,999,{10,10,200,120});app->cinemaClicked({Mute,{10,10,100,30}});app->cinemaModals(p);require(pixels(b)==original&&!app->cinemaAnimating(),"OFF disables entrances, click effects and scheduling completely");}
        app->cinemaClockOverride=0;app->resetCinema();app->animationLevel=2;app->project=savedProject;require(projectJson(app->project,app->root/L"state.pluto")==savedData,"Interaction checks restore the fixture");
        report["semantic_colour_cases"]=semanticCases;report["semantic_active_colours"]=true;report["sidechain_layouts"]=routeLayouts;report["sidechain_drag_wheel_pre_post_remove"]=true;report["cinema_main_views"]=cinemaViews;report["cinema_finite_and_off"]=true;
