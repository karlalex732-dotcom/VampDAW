    int failedTrack=-1,failedSlot=-1,compFirst=0,compRows=0;
    double punchLead=4,thresholdDb=-46,minimumNoteMs=35,quantizeMidi=0,linkQuantum=4,refCue=0,measuredMix=-120;
    bool linkAlign=false,measuringMix=false,stemRange=false,sceneCapture=false,stemOnlyBus=false;
    int pitchProfile=0,sweepLow=36,sweepHigh=72,sweepLayers=2,stemBits=24,sweepSavedMode=0;
    double sweepHold=.85,sweepTail=.5,lastSceneBeat=0,sceneDuration=0,sceneAnchor=0;
    std::wstring unitQuery;
    std::vector<std::pair<int,double>>sceneLog;
    std::vector<int>stemList(){
        std::vector<int>ids;
        for(int i=0;i<(int)project.tracks.size();i++)if(!stemOnlyBus||project.tracks[i].bus)ids.push_back(i);
        return ids;
    }
    void pollFailed(){
        int track=-1,slot=-1;
        for(int i=0;i<=(int)project.tracks.size()&&track<0;i++){
            int id=i==(int)project.tracks.size()?MasterChannel:i;
            for(int j=0;j<(int)plugins[id].size();j++)if(plugins[id][j]&&plugins[id][j]->bridgeFailed()){
                track=id;slot=j;break;
            }
        }
        if(track>=0&&(failedTrack!=track||failedSlot!=slot))
            notify(pluto::wide(plugins[track][slot]->info.name)+d(L" stopped · Open Production Tools to restart",L" остановлен · Нажми звёзды для перезапуска"));
        failedTrack=track;failedSlot=slot;
    }
    void focusFailed(){
        pollFailed();if(failedTrack<0)return;
        select(failedTrack);selectTool(1);toolIndex=failedSlot;
    }
    bool productionKey(int key){
        if(key==VK_LEFT||key==VK_RIGHT){deskAction(key==VK_LEFT?1190:1191);return true;}
        if(key==VK_TAB||key==VK_UP||key==VK_DOWN){
            int dir=key==VK_UP||(key==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000))?-1:1;
            int k=productionTool;
            if(key==VK_TAB){
                int first[]={1,6,13,17};k=first[(toolCategory()+dir+4)%4];
            }else k=(k-1+dir+20)%20+1;
#ifndef __APPLE__
            if(k==15)k+=dir;
#endif
            deskAction(1000+k);return true;
        }
        if(key==VK_RETURN&&productionTool==13){deskAction(1101);return true;}
        if(key==VK_DELETE){
            int commands[]={0,0,0,0,0,0,0,2,0,5,0,5,4,0,0,0,0,0,8,2,0};
            int cmd=commands[productionTool];if(cmd)deskAction(1100+cmd);return true;
        }
        if(productionTool==13&&key>='1'&&key<='8'){deskAction(2000+key-'1');return true;}
        return false;
    }
    void chooseTakeAt(float y){
        if(compRows>0)toolIndex=compFirst+(int)clamp((y-toolCanvas.y)*compRows/toolCanvas.h,0,compRows-1);
    }
    void drawTakes(Painter&p,Track&t,const std::vector<int>&ids){
        compFirst=(toolIndex/4)*4;compRows=std::min(4,(int)ids.size()-compFirst);if(compRows<1)return;
        double lo=1e9,hi=0;for(auto&c:t.clips)if(c.take){lo=std::min(lo,c.beat);hi=std::max(hi,c.beat+c.length);}
        if(hi<=lo)return;toolBegin=lo;toolEnd=hi;
        auto clock=songClock(project);float height=toolCanvas.h/compRows;
        auto x=[&](double beat){return toolCanvas.x+float((beat-lo)/(hi-lo))*toolCanvas.w;};
        if(project.rangeEnabled&&project.loopEnd>lo&&project.loopStart<hi)
            p.fill({x(std::max(lo,project.loopStart)),toolCanvas.y,x(std::min(hi,project.loopEnd))-x(std::max(lo,project.loopStart)),toolCanvas.h},alpha(crimson,22));
        for(int j=0;j<compRows;j++){
            float y=toolCanvas.y+j*height;int id=ids[compFirst+j];
            if(toolIndex==compFirst+j)p.fill({toolCanvas.x,y,toolCanvas.w,height-1},alpha(crimson,22),4);
            p.line(toolCanvas.x,y+height-1,toolCanvas.x+toolCanvas.w,y+height-1,lineColor);
            for(auto&c:t.clips)if(c.take==id){
                auto sample=clipAudio(t,c);if(!sample||sample->left.empty())continue;
                auto&s=*sample;float start=x(c.beat),span=x(c.beat+c.length)-start;
                if(span<.001f)continue;
                if(!c.muted)p.fill({start,y+1,span,height-3},alpha(crimson,39),2);
                for(float dx=0;dx<span;dx+=2){
                    auto k=(size_t)((c.offset+clock.duration(c.beat,c.beat+c.length*dx/span))*s.rate);
                    if(k>=s.left.size())break;
                    float peak=0;for(size_t z=k;z<std::min(k+80,s.left.size());z++)peak=std::max(peak,std::abs(s.left[z]));
                    float mid=y+height/2,sz=(float)clamp(peak*height,1,height*.42);
                    p.line(start+dx,mid-sz,start+dx,mid+sz,c.muted?muted:crimson,1.3f);
                }
            }
            p.fill({toolCanvas.x+2,y+2,29,height-5},alpha(panel,222),4);
            p.text(number(id),{toolCanvas.x+2,y+2,29,height-5},11,textColor,true,1);
        }
        if(toolDrag==2)p.fill({x(lo+std::min(toolFrom,toolTo)*(hi-lo)),toolCanvas.y+height*(toolIndex-compFirst),float(std::abs(toolFrom-toolTo))*toolCanvas.w,height},alpha(crimson,105));
    }
    void measureMix(){
        if(!engine.reference||referenceJob.valid())return;
        double start=engine.beat.load();int rate=int(engine.rate.load());
        exportResume=engine.playing;engine.stop();engine.stopAudition();
        try{
            auto plan=compile(project,plugins,nullptr,rate);
            closeDesk();if(exportWorker.joinable())exportWorker.join();
            exportError.clear();exportDone=false;exportControl.progress=0;exportControl.phase=0;exportControl.cancel=false;
            exportPath=fs::path(L"Reference LUFS");exportStarted=GetTickCount64();exportBusy=measuringMix=true;
            exportWorker=std::thread([this,plan=std::move(plan),rate,start]{
                CoInitializeEx(nullptr,COINIT_MULTITHREADED);
                try{measuredMix=mixLevel(*plan,rate,start,exportControl);}
                catch(const std::exception&e){exportError=e.what();}
                CoUninitialize();exportDone=true;
            });
        }catch(...){measuringMix=exportBusy=false;restoreAfterExport();throw;}
    }
    void finishMatching(){
        measuringMix=false;restoreAfterExport();
        if(exportError.empty()&&measuredMix>-100&&referenceLufs>-100){
            matchTarget=measuredMix;matchReference();notify(d(L"Reference matched · ",L"Уровень референса · ")+number(measuredMix,1)+L" LUFS");
        }else notify(exportError.empty()?d(L"Signal too low to match",L"Слишком тихо для сравнения"):pluto::wide(exportError));
        runCommand(108);selectTool(18);
    }
    void logSection(){
        if(!sceneCapture||liveScene<0)return;
        double span=std::round(sceneDuration*16)/16;
        if(span>=.0625)sceneLog.emplace_back(liveScene,span);
        sceneDuration=0;
    }
    void savePerformance(){
        logSection();sceneCapture=false;
        if(sceneLog.empty())return;
        auto copy=project;double at=sceneAnchor;
        for(auto&item:sceneLog){appendScene(copy,item.first,at,item.second);at+=item.second;}
        history();project=std::move(copy);sceneLog.clear();changed();
        notify(d(L"Scenes added to the playlist",L"Сцены добавлены в плейлист"));
    }
    void applyZone(Track&t){
        if(toolIndex>=(int)t.zones.size())return;
        auto z=t.zones[toolIndex];
        auto first=deskNumber(d(L"Lowest MIDI note",L"Нижняя нота MIDI"),z.first,0,127);if(!first)return;
        auto last=deskNumber(d(L"Highest MIDI note",L"Верхняя нота MIDI"),z.last,*first,127);if(!last)return;
        auto gain=deskNumber(d(L"Layer level (dB)",L"Уровень слоя (дБ)"),20*std::log10(std::max(.001f,z.gain)),-60,12);if(!gain)return;
        history();z.first=int(*first);z.last=int(*last);z.gain=(float)std::pow(10.,*gain/20.);
        t.zones[toolIndex]=z;changed();
    }
    void autoMap(Track&t){
        if(t.zones.empty())return;
        history();for(auto&z:t.zones){
            z.first=0;z.last=127;
            for(auto&other:t.zones){
                int split=(other.root+z.root)/2;
                if(other.root<z.root)z.first=std::max(z.first,split+1);
                if(other.root>z.root)z.last=std::min(z.last,split);
            }
        }changed();
    }
    void changeArticulation(Track&t){
        if(toolIndex>=(int)t.articulations.size())return;
        auto&pair=t.articulations[toolIndex];
        auto name=TextPrompt::show(window,d(L"Articulation",L"Название штриха"),pluto::wide(pair.first));
        if(!name||name->empty())return;
        auto key=deskNumber(d(L"Switch note",L"Нота переключения"),pair.second,0,127);if(!key)return;
        for(auto&item:t.articulations)if(&item!=&pair&&item.second==int(*key))throw std::runtime_error("Keyswitch already assigned");
        history();for(auto&note:t.notes)if(note.articulation==pair.second)note.articulation=int(*key);
        for(auto&pat:t.patterns)for(auto&note:pat.notes)if(note.articulation==pair.second)note.articulation=int(*key);
        pair={utf8(*name),int(*key)};changed();
    }
