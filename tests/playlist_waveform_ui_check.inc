if(argc>2&&std::wstring(argv[1])==L"--playlist-waveform-check"){
    auto path=fs::absolute(argv[2]);Json report={{"passed",false},{"desktop_interaction_tested",false}};auto app=std::make_unique<App>();
    try{
        auto require=[](bool ok,const char*why){if(!ok)throw std::runtime_error(why);};
        app->root=path.parent_path()/L"waveform-ui-data";app->stateRoot=app->root/L"settings";fs::create_directories(app->stateRoot);
        GdiplusStartupInput input;require(GdiplusStartup(&app->gdipToken,&input,nullptr)==Ok,"GDI+ startup");
        app->window=CreateWindowExW(0,L"STATIC",L"Hidden waveform UI check",WS_OVERLAPPEDWINDOW,0,0,1440,900,nullptr,nullptr,instance,nullptr);
        require(app->window!=nullptr,"Hidden parent");app->applyTheme();ui::language=0;app->introDismissed=true;app->mixerDockVisible=false;
        app->width=1440;app->height=900;app->work={24,168,1380,698};app->mode=0;app->project=Project{};app->project.bpm=120;app->project.bars=8;app->project.tracks.resize(1);
        app->editorVisible=true;app->playlistZoomY=.25;app->waveformZoom=1;app->viewStart=0;
        auto quiet=std::make_shared<Sample>();quiet->rate=48000;quiet->path=L"Quiet stereo.wav";quiet->left.resize(96000);quiet->right.resize(96000);
        for(int i=0;i<96000;i++){quiet->left[i]=(float)(.125*std::sin(i*6.283185307179586*220/48000));quiet->right[i]=(float)(.125*std::sin(i*6.283185307179586*330/48000));}
        // A fixed custom red ink keeps the pixel test independent of the current
        // palette. The second clip straddles the timeline slider's zoom centre.
        auto&track=app->project.tracks[0];track.name="Quiet stereo";track.color=0x1ff3030;
        track.sample=quiet;track.clips={{0,4},{14,4}};
        auto silence=std::make_shared<Sample>();silence->rate=quiet->rate;
        silence->left.resize(96000);silence->right.resize(96000);
        std::shared_ptr<const PlaylistWaveform>ready;auto deadline=GetTickCount64()+3000;
        while(!(ready=app->playlistWaveforms.get(quiet,app->window))&&GetTickCount64()<deadline)Sleep(2);
        require(ready&&std::abs(ready->peak-.125)<1e-6,"Quiet audio has a reusable peak reference");
        Sample impulse;impulse.left.resize(250003);impulse.right.resize(250003);impulse.left[12345]=1;impulse.right[200007]=-.9f;
        auto peaks=PlaylistWaveform::build(impulse);auto all=peaks->range(impulse,0,impulse.left.size());
        require(all.high==1&&std::abs(all.low+.9f)<1e-7,"Overview keeps one-frame impulses in either channel");
        for(size_t i=0;i<200;i++){size_t first=(i*7919)%impulse.left.size(),last=std::min(impulse.left.size(),first+(i*1237)%150000+1);auto exact=waveformFrames(impulse,first,last),fast=peaks->range(impulse,first,last);require(exact.valid==fast.valid&&exact.low==fast.low&&exact.high==fast.high,"Zoom ranges preserve exact stereo extrema");}
        std::atomic<bool>cancel{true};require(!PlaylistWaveform::build(impulse,&cancel),"Background waveform analysis is cancellable");
        Json previews=Json::array(),coverage=Json::array();int cases=0;
        auto canvas=[&](const std::wstring&name,int clipIndex=0){
            Bitmap bitmap(1440,900,PixelFormat32bppPARGB),reference(1440,900,PixelFormat32bppPARGB);
            auto paint=[&](Bitmap&target){
                app->hits.clear();app->navBars.clear();
                Graphics g(&target);Painter p(g,app->fonts);p.fill({0,0,1440,900},bg);app->header(p);app->playlist(p);
            };
            // Same borders, captions and handles, but zero signal. Those
            // decorations must never count as a full-height waveform.
            track.sample=silence;paint(reference);track.sample=quiet;paint(bitmap);
            float row=app->playlistLayout.height(0);
            auto rect=app->playlistClipRect(0,track.clips.at(clipIndex));
            float left=std::max(app->arrangement.x,rect.x),right=std::min(app->arrangement.x+app->arrangement.w,rect.x+rect.w);
            int x=(int)(left+(right-left)*.65f),top=900,bottom=-1;
            require(x+28<right,"Expected a visible 28-pixel waveform sample");
            for(int xx=x;xx<std::min(1440,x+28);xx++)for(int yy=(int)app->arrangement.y+4;yy<(int)(app->arrangement.y+row-3);yy++){
                Color pixel,base;
                require(bitmap.GetPixel(xx,yy,&pixel)==Ok&&reference.GetPixel(xx,yy,&base)==Ok,"Read waveform pixel");
                if(pixel.GetR()>base.GetR()+10&&pixel.GetR()>100&&pixel.GetR()>pixel.GetG()*1.5&&pixel.GetR()>pixel.GetB()*1.4){top=std::min(top,yy);bottom=std::max(bottom,yy);}
            }
            coverage.push_back({{"case",utf8(name)},{"origin_y",app->arrangement.y},{"height",row},{"visible_bars",app->visibleBars},{"waveform_pixels",bottom-top}});
            report["coverage"]=coverage;
            require(bottom-top>=row-13,"Waveform uses the current row height at this zoom");
            UINT n=0,size=0;GetImageEncodersSize(&n,&size);std::vector<BYTE>data(size);auto codecs=(ImageCodecInfo*)data.data();GetImageEncoders(n,size,codecs);auto file=path.parent_path()/L"waveform-previews"/(name+L".png");fs::create_directories(file.parent_path());
            for(UINT i=0;i<n;i++)if(!wcscmp(codecs[i].MimeType,L"image/png"))require(bitmap.Save(file.c_str(),&codecs[i].Clsid,nullptr)==Ok,"PNG save");
            previews.push_back(utf8(file.wstring()));cases++;
        };
        for(int height:{32,96,224})for(double bars:{8.,1.,.25}){track.playlistHeight=(float)height;app->visibleBars=bars;canvas(std::to_wstring(height)+L"-"+number(bars,2));}
        track.playlistHeight=96;app->visibleBars=8;canvas(L"before-drag");
        auto resize=std::find_if(app->hits.begin(),app->hits.end(),[](auto&h){return h.action==PlaylistTrackResize&&h.extra==0;});require(resize!=app->hits.end(),"Track resize handle");auto hit=*resize;
        app->mouseDown(hit.rect.x+10,hit.rect.y+3);app->mouseMove(hit.rect.x+10,hit.rect.y+93);app->mouseUp();require(track.playlistHeight==186,"Actual row drag changes height");canvas(L"after-drag");
        auto zoom=std::find_if(app->hits.begin(),app->hits.end(),[](auto&h){return h.action==ScalarSlider&&h.index==1;});
        require(zoom!=app->hits.end(),"Playlist time zoom slider");
        auto rail=zoom->rect;
        const float y=rail.y+rail.h*.5f;
        const double centre=app->viewStart+app->visibleBars*2;
        app->mouseDown(rail.x+rail.w*.5f,y);
        require(app->editGesture&&app->drag.action==ScalarSlider&&app->drag.index==1,"Actual time slider captured the gesture");
        app->mouseMove(rail.x+5+(rail.w-10)*.6f,y);app->mouseUp();
        require(std::abs(app->visibleBars-4)<.001&&std::abs(app->playlistZoomX-.6)<.0001,"Time slider zooms from eight to four bars");
        require(std::abs(app->viewStart+app->visibleBars*2-centre)<1e-5,"Slider preserves the timeline centre");
        canvas(L"after-slider",1);
        // SetKeyboardState affects this test thread's queue only. Restore on
        // exceptions as well. No system input is injected into the desktop.
        struct LocalKeys{
            BYTE original[256]{};
            bool saved=GetKeyboardState(original)!=FALSE;
            ~LocalKeys(){if(saved)SetKeyboardState(original);}
        } keys;
        require(keys.saved,"Read test thread keyboard state");
        BYTE state[256]{};
        state[VK_CONTROL]=state[VK_LCONTROL]=0x80;
        require(SetKeyboardState(state)&&(GetKeyState(VK_CONTROL)&0x8000),"Ctrl active for test thread");
        const auto plot=app->arrangement;
        const float px=plot.x+plot.w*.43f,py=plot.y+44;
        const double ratio=(px-plot.x)/plot.w;
        auto pointedBeat=[&]{return app->viewStart+ratio*app->visibleBars*4;};
        double before=app->visibleBars,origin=app->viewStart,anchor=pointedBeat();
        app->wheel(px,py,WHEEL_DELTA);
        require(std::abs(app->visibleBars-before*.8)<1e-6&&std::abs(pointedBeat()-anchor)<1e-5,"Ctrl+wheel zooms in at the pointed beat");
        canvas(L"after-ctrl-wheel",1);
        app->wheel(px,py,-WHEEL_DELTA);
        require(std::abs(app->visibleBars-before)<1e-6&&std::abs(app->viewStart-origin)<1e-5,"Inverse Ctrl+wheel restores the viewport");
        canvas(L"after-ctrl-wheel-out",1);
        state[VK_CONTROL]=state[VK_LCONTROL]=0;
        require(SetKeyboardState(state)&&!(GetKeyState(VK_CONTROL)&0x8000),"Ctrl released for test thread");
        app->wheel(px,py,WHEEL_DELTA);
        require(std::abs(app->visibleBars-before)<1e-6&&std::abs(app->viewStart-origin)<1e-5,"Ordinary wheel does not zoom time");
        require(track.playlistHeight==186&&app->waveformZoom==1,"Horizontal zoom preserves row and waveform gain");
        report.update({{"passed",true},{"layout_cases",cases},{"range_queries",200},{"single_frame_and_right_channel_peaks",true},{"quiet_audio_display_normalization",true},{"row_resize_mouse_callback",true},{"zoom_slider_callback",true},{"ctrl_wheel_callback",true},{"cursor_anchor",true},{"silent_reference",true},{"coverage",coverage},{"previews",previews}});
    }catch(const std::exception&e){report["error"]=e.what();}
    if(app->window)DestroyWindow(app->window);app->window=nullptr;app.reset();fs::create_directories(path.parent_path());std::ofstream(path)<<report.dump(2);bool passed=report.value("passed",false);LocalFree(argv);CoUninitialize();return passed?0:1;
}
