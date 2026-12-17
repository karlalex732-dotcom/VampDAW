    bool usingAsio()const{
#ifdef __APPLE__
return true; // Core Audio exposes the active device channel array directly.
#else
return desiredAudio.rfind(L"asio:",0)==0;
#endif
}
    int inputTrack()const{if(audioRecordTrack>=0)return audioRecordTrack;for(int i=0;i<(int)project.tracks.size();i++)if(project.tracks[i].armed)return i;for(int i=0;i<(int)project.tracks.size();i++)if(project.tracks[i].monitor)return i;if(engine.recall.enabled&&recallTrack>=0&&recallTrack<(int)project.tracks.size())return recallTrack;return -1;}
    std::wstring inputLabel(const Track&t)const{int base=usingAsio()?t.asioInputPair:t.inputPair*2;return t.inputMode==0?L"Input "+number(base+1)+L" / "+number(base+2)+L" · Stereo":L"Input "+number(base+t.inputMode)+L" · Mono";}
    AudioCapture&sourceCapture(int pair){return pair>0?engine.extraCapture[pair-1]:engine.capture;}
    void mapActiveCaptureDevices(){if(usingAsio())return;std::wstring primary;for(int i=0;i<(int)project.tracks.size();i++){auto&t=project.tracks[i];if(t.audioInput&&t.inputPair==0&&(t.armed||t.monitor||i==recallTrack)){primary=t.inputDevice.empty()?desiredCapture:pluto::wide(t.inputDevice);if(primary.empty())primary=defaultAudioId(true);break;}}
        for(int i=0;i<(int)project.tracks.size();i++){auto&t=project.tracks[i];if(!t.audioInput||t.inputPair!=0||(!t.armed&&!t.monitor&&i!=recallTrack))continue;auto device=t.inputDevice.empty()?desiredCapture:pluto::wide(t.inputDevice);if(device.empty())device=defaultAudioId(true);if(device==primary)continue;int slot=-1;for(int n=0;n<3;n++)if(engine.aggregateInputIds[n]==device)slot=n;if(slot<0)for(int n=0;n<3;n++)if(engine.aggregateInputIds[n].empty()){slot=n;break;}if(slot<0)throw std::runtime_error("Use up to four WASAPI input devices; free an Aggregate Input slot first");engine.aggregateEnabled=true;engine.aggregateInputIds[slot]=device;t.inputPair=slot+1;t.inputDevice.clear();}
        if(recallTrack>=0&&recallTrack<(int)project.tracks.size())engine.recall.pair=project.tracks[recallTrack].inputPair;
    }
    void startCapture(const fs::path&unused={}){
        int index=inputTrack();const Track*t=index>=0?&project.tracks[index]:nullptr;if(!usingAsio())for(int i=0;i<(int)project.tracks.size();i++){auto&track=project.tracks[i];if(track.audioInput&&track.inputPair==0&&(track.armed||track.monitor||i==recallTrack)){t=&track;break;}}
        if(usingAsio()){if(t&&engine.asioInput<0)engine.asioInput=t->asioInputPair;engine.capture.startExternal(engine.rate.load());return;}
        if(t&&t->inputPair>0&&(!engine.aggregateEnabled||engine.aggregateInputIds[t->inputPair-1].empty()))throw std::runtime_error("Configure the selected aggregate input first");
        auto device=t&&!t->inputDevice.empty()?pluto::wide(t->inputDevice):desiredCapture;
        if(!device.empty()){auto ports=audioPorts(true);if(std::none_of(ports.begin(),ports.end(),[&](auto&p){return p.id==device;}))throw std::runtime_error("The track input device is disconnected. Choose Audio Input again.");}
        engine.capture.start(device,engine.rate.load());
        if(engine.aggregateEnabled)for(int i=0;i<3;i++)if(!engine.aggregateInputIds[i].empty())engine.extraCapture[i].start(engine.aggregateInputIds[i],engine.rate.load());
    }
    void restartInput(){if(audioRecording||!engine.hostWindow)return;bool playing=engine.playing;engine.stop();stopCaptures();try{mapActiveCaptureDevices();if(inputTrack()>=0)startCapture();}catch(const std::exception&e){notify(pluto::wide(e.what()));}engine.start(desiredAudio);engine.playing=playing;}
    void trackInputMenu(int index){if(index!=MasterChannel&&channel(index).frozen){notify(L"Unfreeze the track before recording or monitoring");return;}
        if(index==MasterChannel)return;if(audioRecording){notify(L"Заверши дубль перед сменой входа");return;}
        struct Choice{int pair,mode,asio;std::string device;};std::vector<Choice>choices;HMENU menu=CreatePopupMenu();auto&t=channel(index);
        auto add=[&](HMENU group,const std::wstring&name,int pair,int mode,int asio,const std::string&device){choices.push_back({pair,mode,asio,device});bool current=t.audioInput&&t.inputPair==pair&&t.inputMode==mode&&(usingAsio()?t.asioInputPair==asio:t.inputDevice==device);AppendMenuW(group,MF_STRING|(current?MF_CHECKED:0),1000+choices.size(),name.c_str());};
        if(usingAsio()){
            int count=std::min(64,engine.asioInputs.load());for(int i=0;i<count;i+=2){HMENU group=CreatePopupMenu();if(i+1<count)add(group,L"Stereo "+number(i+1)+L" / "+number(i+2),0,0,i,{});add(group,L"Mono input "+number(i+1),0,1,i,{});if(i+1<count)add(group,L"Mono input "+number(i+2),0,2,i,{});AppendMenuW(menu,MF_POPUP,(UINT_PTR)group,(L"ASIO inputs "+number(i+1)+(i+1<count?L" / "+number(i+2):L"")).c_str());}
            if(!count)AppendMenuW(menu,MF_STRING|MF_GRAYED,0,L"No ASIO inputs — select an audio interface in USB / MIDI");
        }else{
            auto deviceMenu=[&](const std::wstring&label,const std::string&device,int pair){HMENU group=CreatePopupMenu();add(group,L"Mono input 1 / Left",pair,1,0,device);add(group,L"Mono input 2 / Right",pair,2,0,device);add(group,L"Stereo inputs 1 / 2",pair,0,0,device);AppendMenuW(menu,MF_POPUP,(UINT_PTR)group,label.c_str());};
            deviceMenu(L"Configured input / USB · MIDI",{},0);for(auto&p:audioPorts(true))deviceMenu(p.name,utf8(p.id),0);
            if(engine.aggregateEnabled)for(int i=0;i<3;i++)if(!engine.aggregateInputIds[i].empty())deviceMenu(L"Aggregate input "+number(i*2+3)+L" / "+number(i*2+4),{},i+1);
        }
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,1,L"Audio device settings…");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==1){devices();return;}if(id<1001||id>1000+(int)choices.size())return;
        if(!plugins[index].empty()&&plugins[index][0]->instrument())editPlugin({RemovePlugin,{},index,0});
        history();auto&track=channel(index);track.audioInput=true;track.external=false;
        if(track.sample&&!track.sampler)for(auto&clip:track.clips)if(!clip.audio)clip.audio=track.sample;
        track.zones.clear();track.sampler=false;auto choice=choices[id-1001];track.inputPair=choice.pair;track.inputMode=choice.mode;track.asioInputPair=choice.asio;track.inputDevice=choice.device;
        
        select(index);changed();publish();restartInput();notify(L"Audio Input: "+inputLabel(track)+L". REC на дорожке → ● в Playlist. MON — слушать вход.");
    }
    void armAudio(int index){if(index!=MasterChannel&&channel(index).frozen){notify(L"Unfreeze the track before recording or monitoring");return;}if(index==MasterChannel)return;if(audioRecording){notify(L"Заверши текущий дубль кнопкой ● или ■");return;}if(!channel(index).audioInput){trackInputMenu(index);if(!channel(index).audioInput)return;}history();bool enabled=!channel(index).armed;channel(index).armed=enabled;select(index);changed();publish();restartInput();notify(enabled?L"REC: канал готов. Поставь курсор в Playlist и нажми ● сверху.":L"Готовность канала к записи выключена");}
    void monitorAudio(int index){if(index!=MasterChannel&&channel(index).frozen){notify(L"Unfreeze the track before recording or monitoring");return;}if(index==MasterChannel)return;if(!channel(index).audioInput){trackInputMenu(index);if(!channel(index).audioInput)return;}history();bool enabled=!channel(index).monitor;channel(index).monitor=enabled;changed();publish();restartInput();notify(enabled?L"MON: вход прослушивается через эффекты канала":L"Мониторинг выключен");}
    void beginAudioRecording(int index){
        if(engine.state!=1||sampleBusy){notify(L"Choose a ready audio device before recording");return;}std::vector<int>tracks;for(int i=0;i<(int)project.tracks.size();i++)if(project.tracks[i].armed&&project.tracks[i].audioInput&&!project.tracks[i].frozen)tracks.push_back(i);if(tracks.empty())return;if(tracks.size()>32){notify(L"Arm up to 32 audio tracks per take");return;}
        try{std::string primary;for(int id:tracks){auto&t=project.tracks[id];if(usingAsio()){if(t.asioInputPair>=std::min(64,engine.asioInputs.load())||(t.inputMode!=1&&t.asioInputPair+1>=std::min(64,engine.asioInputs.load())))throw std::runtime_error("An armed ASIO input is unavailable");}else{if(sourceCapture(t.inputPair).state!=1)throw std::runtime_error("An armed input device is not ready");if(t.inputPair==0){auto device=t.inputDevice.empty()?utf8(desiredCapture.empty()?defaultAudioId(true):desiredCapture):t.inputDevice;if(!primary.empty()&&primary!=device)throw std::runtime_error("Assign other devices to separate Aggregate Input slots first");primary=device;}}}
            bool wasPlaying=engine.playing;
            recordFirst=project.loopStart;recordLast=project.loopEnd;
            if(takeMode&&(!project.rangeEnabled||recordLast-recordFirst<.0625))throw std::runtime_error("Select a recording range on the ruler");
            audioRecordBeat=takeMode?recordFirst:engine.beat.load();engine.stop();
            auto time=songClock(project);
            engine.punchFirst=takeMode==1?time.seconds(recordFirst):-1;
            engine.punchLast=takeMode==1?time.seconds(recordLast):-1;engine.multiRecorders.clear();audioRecordTrack=tracks.front();patternPreview=false;mode=0;select(audioRecordTrack);
            fs::create_directories(root/L"projects/assets");for(int id:tracks){auto&t=project.tracks[id];auto take=std::make_unique<Engine::MultiRecording>();take->track=id;take->pair=t.inputPair;take->mode=t.inputMode;take->asio=t.asioInputPair;take->path=root/L"projects/assets"/(L"Take-"+number(GetCurrentProcessId())+L"-"+number(GetTickCount64())+L"-"+number(id+1)+L".wav");take->capture->startExternal(engine.rate.load(),take->path,t.inputMode==0?2:1);engine.multiRecorders.push_back(std::move(take));}
            engine.recordPair=usingAsio()?0:project.tracks[audioRecordTrack].inputPair;audioRecording=recording=true;publish();engine.beat=takeMode==1?std::max(0.,recordFirst-punchLead):audioRecordBeat;engine.seek=engine.beat.load();engine.start(desiredAudio);auto meter=songClock(project).meterAt(audioRecordBeat);double count=countInMidi&&!wasPlaying?countInBars*meter.numerator*4./meter.denominator:0;engine.countInRemaining=count;engine.countInRequest=count?count:-1;engine.recordInput=true;engine.playing=true;notify(L"Recording armed inputs to separate Playlist tracks");
        }catch(const std::exception&e){engine.recordInput=false;engine.stop();engine.punchFirst=engine.punchLast=-1;audioRecording=recording=false;for(auto&take:engine.multiRecorders)take->capture->stop();engine.multiRecorders.clear();audioRecordTrack=-1;publish();restartInput();error(e.what());}
    }
    void finishAudioRecording(){
        if(!audioRecording)return;stopSweepNote();engine.recordInput=false;engine.stop();engine.punchFirst=engine.punchLast=-1;audioRecording=recording=false;for(auto&take:engine.multiRecorders)take->capture->stop();bool saved=false;int errors=0;unsigned gaps=0;
        for(auto&take:engine.multiRecorders){gaps+=take->capture->droppedPackets.load();if(!take->capture->recordedFrames)continue;try{auto sample=readWav(take->path);if(take->track<0||take->track>=(int)project.tracks.size())continue;if(!saved){history();saved=true;}auto&t=project.tracks[take->track];double duration=sample->left.size()/double(sample->rate),latency=(engine.latencyMs.load()+(usingAsio()?engine.inputLatencyMs.load():sourceCapture(t.inputPair).latencyMs.load()+1000./30))/1000.;Clip clip;clip.beat=audioRecordBeat;clip.offset=takeMode?0:latency<duration*.5?latency:0;clip.length=songClock(project).beat(songClock(project).seconds(clip.beat)+duration-clip.offset)-clip.beat;clip.name=t.name+" / Take "+std::to_string(t.clips.size()+1);clip.audio=sample;
            if(takeMode){
                auto time=songClock(project);double lap=time.duration(recordFirst,recordLast);
                if(lap<=0)continue;
                if(duration/lap>1000)throw std::runtime_error("Too many takes. Original WAV retained.");
                int id=0;for(auto&c:t.clips)id=std::max(id,c.take);
                bool first=true;
                for(double off=clip.offset;off<duration-.005&&t.clips.size()<10000;off+=lap){
                    Clip part=clip;part.take=++id;part.offset=off;
                    part.length=std::min(recordLast-recordFirst,time.beat(time.seconds(recordFirst)+duration-off)-recordFirst);
                    if(part.length<.001)break;
                    part.name=t.name+" / Take "+std::to_string(id);
                    part.muted=!first&&duration-off<lap*.95;
                    if(!part.muted)for(auto&prior:t.clips)if(clipAudio(t,prior)&&prior.beat<recordFirst+part.length&&prior.beat+prior.length>recordFirst&&!prior.warp&&!prior.take)prior.take=++id;
                    t.clips.push_back(part);
                    if(!part.muted)setComp(t,part.take,recordFirst,recordFirst+part.length,time);
                    first=false;if(takeMode!=2)break;
                }
            }else t.clips.push_back(clip);project.bars=std::min(4096,std::max(project.bars,barsForEnd(clip.beat+clip.length)));}catch(...){errors++;}}
        engine.multiRecorders.clear();audioRecordTrack=-1;if(saved){changed();notify(errors?L"Some takes could not be read; the remaining takes were saved":gaps?L"Takes saved with disk queue gaps":L"Audio takes added to their armed tracks");}else notify(L"The take is empty; check the selected inputs");publish();restartInput();
    }
    void liveRecordingClip(Painter&p,int track,float y,float unit,float trackHeight){
        if(!audioRecording)return;auto found=std::find_if(engine.multiRecorders.begin(),engine.multiRecorders.end(),[&](auto&t){return t->track==track;});if(found==engine.multiRecorders.end())return;auto&rec=*(*found)->capture;if(engine.countInRemaining>0){float x=arrangement.x+(float)(audioRecordBeat-viewStart)*unit;p.fill({x,y+3,130,trackHeight-6},alpha(crimson,75),3);p.text(L"COUNT-IN / "+number(std::ceil(engine.countInRemaining.load())),{x+4,y+3,122,trackHeight-6},9,textColor,true);return;}double duration=rec.recordedFrames.load()/engine.rate.load();float x=arrangement.x+(float)(audioRecordBeat-viewStart)*unit,w=std::max(3.f,(float)(songClock(project).beat(songClock(project).seconds(audioRecordBeat)+duration)-audioRecordBeat)*unit);Rect rect{x+1,y+3,w-2,trackHeight-6};p.fill(rect,alpha(crimson,80),3);p.line(rect.x,rect.y,rect.x+rect.w,rect.y,crimson,2);
        auto count=rec.peakHistoryCount.load(std::memory_order_acquire);auto first=count>rec.peakHistory.size()?count-rec.peakHistory.size():0;for(auto n=first;n<count;n++){float xx=x+(float)(rec.peakHistoryFrame[n%rec.peakHistory.size()].load()/std::max(1.,duration*engine.rate.load()))*w;float peak=rec.peakHistory[n%rec.peakHistory.size()].load();float a=std::min(1.f,peak)*std::max(1.f,(rect.h-4)*.5f);p.line(xx,rect.y+rect.h*.5f-a,xx,rect.y+rect.h*.5f+a,crimson);}
        p.text(L"● REC  "+number(duration,1)+L" s",{rect.x+5,rect.y,rect.w-8,14},8,textColor,true);
    }
