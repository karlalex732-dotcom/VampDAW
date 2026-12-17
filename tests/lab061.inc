    // The test runner supplies a private App, a hidden HWND and a GDI+ token.
    void checkLab061(){
        auto require=[](bool pass,const char*message){if(!pass)throw std::runtime_error(message);};
        auto s=std::make_shared<Sample>();s->rate=48000;s->left.assign(48000,0.f);s->right=s->left;
        s->left[765]=.97f;s->right[2123]=-.61f;
        const auto cache=LabPeaks::build(*s);
        require(cache.query(*s,0,9,4203).high==.97f&&cache.query(*s,0,9,4203).low==0,
                "Sample Lab preserves single-frame transients on the left");
        require(cache.query(*s,1,9,4203).high==0&&cache.query(*s,1,9,4203).low==-.61f,
                "Sample Lab keeps stereo extrema independent");
        for(size_t n=0;n<2300;n+=17){
            size_t end=std::min(n+2245,s->left.size());
            for(int ch=0;ch<2;ch++){
                auto& data=ch?s->right:s->left;
                auto actual=cache.query(*s,ch,n,end);
                auto ref=std::minmax_element(data.begin()+n,data.begin()+end);
                require(actual.valid&&actual.low==*ref.first&&actual.high==*ref.second,"Sample Lab peak block edges");
            }
        }
        Sample phase;phase.left={1,.8f,.3f,.03f,-.01f,-.7f,-.8f};
        for(float v:phase.left)phase.right.push_back(-v);
        require(labZeroFrame(phase,2,3)==4&&labZeroFrame(phase,2,1)==2,"Stereo zero snap search window");
        require(labZeroFrame(phase,0,6)==0&&labZeroFrame(phase,7,6)==7,"Zero snap preserves file endpoints");
        project=emptyProject();selected=0;selectedClip=-1;mode=4;stemLabTab=false;
        auto& t=channel(0);
        const int language=ui::language;
        Bitmap image(1600,970,PixelFormat32bppPARGB);Graphics g(&image);Painter painter(g,fonts);
        for(int locale:{0,1})for(float width:{626.f,990.f,1480.f}){
            ui::language=locale;work={18,134,width,width==626?622.f:790.f};
            t.sample.reset();hits.clear();audioEditor(painter);
            require(std::any_of(hits.begin(),hits.end(),[](auto&h){return h.action==LabControl&&h.index==LabBrowse;}),"Import CTA visible on an empty track");
            t.sample=s;t.slices=sliceSample(*s,32);hits.clear();audioEditor(painter);
            int pads=0;
            for(size_t i=0;i<hits.size();i++){
                auto r=hits[i].rect;
                if(hits[i].action==AudioPad)pads++;
                require(r.x>=work.x&&r.y>=work.y&&r.x+r.w<=work.x+work.w+.01f&&r.y+r.h<=work.y+work.h,"Sample Lab actions fit");
                for(size_t j=0;j<i;j++){
                    auto prior=hits[j].rect;
                    require(r.x+r.w<=prior.x||r.y+r.h<=prior.y||r.x>=prior.x+prior.w||r.y>=prior.y+prior.h,"Sample Lab targets do not overlap");
                }
            }
            require(pads==32,"32 assigned pads");
            require(std::any_of(labPixels[0].begin(),labPixels[0].end(),[](auto& r){return r.high==.97f;}),
                    "Waveform shows transient at all viewport widths");
            stemLabTab=true;hits.clear();audioEditor(painter);
            for(auto&h:hits)require(h.rect.y+h.rect.h<work.y+36,"Stems window never occludes header");
            stemLabTab=false;
        }
        ui::language=language;
        audioSelectA=.6;audioSelectB=.25;
        labControl({LabControl,{},LabFocus});
        require(audioStart<.25&&audioStart+audioSpan>.6&&audioSpan<.5,"Focus selection leaves both handles visible");
        labControl({LabControl,{},LabReset});
        require(audioStart==0&&audioSpan==1,"Reset focus fits whole clip");
        drag={None,audioWave,selected,30};audioSelectA=.55;
        dragLabSelection(audioWave.x+audioWave.w*.125f);
        require(audioRange().first==.125&&audioRange().second==.55,"Frame-accurate reverse selection");
        labControl({LabControl,{},LabClear});
        require(audioSelectA==audioSelectB&&audioRange().second==1,"Clear restores whole-file operations");
        s->rate=192000;audioSelectA=1./s->rate;audioSelectB=2./s->rate;
        require(labSampleFrame(*s,audioRange().second)==2,"One-frame selection never falls back to the whole sample at 192 kHz");
        s->rate=48000;audioSelectA=audioSelectB=0;
        auto other=std::make_shared<Sample>();other->rate=48000;
        other->left.assign(200000,0.f);other->right=other->left;other->right[137364]=.83f;
        labRefresh(other);
        labRefresh(s); // the old request must not install its peaks in the new view
        if(labPending.valid())labPending.wait();
        tickLabWave();labRefresh(s);
        require(labLoaded.lock()==s&&!labPeaks.levels[0].empty()&&labPeaks.query(*s,0,9,4203).high==.97f,
                "Changing samples discards pending peaks and rebuilds the current waveform");
        labRefresh(other);if(labPending.valid())labPending.wait();tickLabWave();
        require(labLoaded.lock()==other&&labPeaks.query(*other,1,100000,197002).high==.83f,"Asynchronous stereo cache includes late transients");
        labRefresh(s);
        auto idle=[&]{
            return !sampleBusy&&!sampleDone&&!sampleWorker.joinable()&&!labWorkerFailure&&
                   !sampleResult&&!sampleWorkSource&&sampleTarget==-1&&sampleTargetClip==-1;
        };
        auto complete=[&]{
            require(sampleBusy&&sampleWorker.joinable(),"Sample Lab starts a new job after an earlier failure");
            sampleWorker.join();finishSampleWork();
            require(idle(),"Sample Lab releases worker state and sample references");
        };
        const auto candidate=[other](const Sample&){return other;};
        launchSampleWork(candidate,[](auto)->std::thread{throw std::runtime_error("test thread unavailable");});
        require(idle()&&status.find(L"test thread unavailable")!=std::wstring::npos,
                "A failed worker launch releases busy state and reports the error");
        startSampleWork([](const Sample&)->std::shared_ptr<Sample>{throw 42;});
        complete();
        startSampleWork([](const Sample&){return std::shared_ptr<Sample>{};});
        complete();
        t.sampler=false;t.clips={{0,1},{2,1}};
        for(auto&clip:t.clips)clip.audio=s;
        selectedClip=1;
        const auto priorEdits=sampleGeneration;
        startSampleWork(candidate);selectedClip=0;
        require(labTargetUnchanged()&&sampleTargetClip==1,"Changing focus alone keeps the original edit target");
        ++importGeneration;complete(); // project restored with the same shared samples
        selectedClip=1;
        startSampleWork(candidate);++projectRevision;complete();
        startSampleWork(candidate);t.frozen=true;complete();t.frozen=false;
        startSampleWork(candidate);t.clips[1].gain=.7f;complete();
        startSampleWork(candidate);t.clips[1].offset=.1;complete();
        startSampleWork(candidate);std::swap(t.clips[0],t.clips[1]);complete();
        startSampleWork(candidate);t.clips[1].araId="replacement";complete();
        startSampleWork(candidate);t.clips.pop_back();selectedClip=0;complete();
        require(sampleGeneration==priorEdits&&t.sample==s&&t.clips.front().audio==s&&selectedClip==0,
                "Stale edits never write assets or redirect results to a different clip");
        t.clips.clear();selectedClip=-1;
        t.sampler=true;t.chromatic=true;t.rootNote=109;
        sampleToPattern();
        require(!t.chromatic&&t.notes.size()==32&&t.notes.back().pitch==127,"Slices trigger distinct valid MIDI notes");
    }
