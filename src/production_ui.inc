#include "production_session.inc"
    int takeMode=0,productionTool=1,toolIndex=0,scene=0,liveScene=-1,nextScene=-1,toolGroup=1;
    int zoneRoot=60,zoneLow=1,zoneHigh=127,exprMode=0,sweepTrack=-1,sweepKey=-1,sweepStep=12,sweepChannel=0,sweepNotes=0;
    double recordFirst=0,recordLast=0,monitorLimit=0,sceneAt=0,scenePrevious=0,linkTempo=0,referenceLufs=-120,matchTarget=-14;
    double tailTime=2,lastMasterLufs=-120,lastMasterPeak=-120,lastInputLufs=-120,lastTargetLufs=-14;
    bool stemDry=false,unitInstruments=true;
    std::set<int>stemTracks;uint64_t toolGeneration=0;
    LinkSync linkSync;
    uint64_t lastSyncTick=0,lastLinkCorrection=0;
    std::vector<uint64_t>sweepFrames;
    std::future<std::vector<Note>>analysisJob;
    std::future<double>referenceJob;
    uint64_t analysisGeneration=0;
    double analysisBeat=0;
    std::vector<UnitChoice>unitList;
    Rect toolCanvas;
    int toolDrag=-1;
    double toolFrom=0,toolTo=0,toolBegin=0,toolEnd=0;
    std::vector<ExpressionPoint>curveInput;
    std::wstring toolName(int i,int language=-1){
        static const wchar_t*en[]={L"",L"Plug-in isolation",L"Takes & comping",L"Punch recording",L"Crossfades",L"Input latency",L"Audio to MIDI",L"Chord track",L"MIDI effects",L"Sample layers",L"Auto sampler",L"Note expression",L"Articulations",L"Scenes",L"Ableton Link",L"Audio Units",L"DAWproject",L"VCA groups",L"Reference",L"Stem export",L"Master loudness"};
        static const wchar_t*ru[]={L"",L"Изоляция плагинов",L"Дубли и компинг",L"Запись по диапазону",L"Кроссфейды",L"Задержка входа",L"Аудио в MIDI",L"Аккорды",L"MIDI-эффекты",L"Слои сэмплера",L"Автосэмплер",L"Экспрессия нот",L"Артикуляции",L"Сцены",L"Ableton Link",L"Audio Units",L"DAWproject",L"VCA-группы",L"Референс",L"Экспорт дорожек",L"Громкость мастера"};
        return (language<0?ui::language:language)?ru[i]:en[i];
    }
    int toolCategory(){return productionTool<=5?0:productionTool<=12?1:productionTool<=16?2:3;}
    std::vector<int>takeIds(){
        std::set<int>ids;for(auto&c:channel(selected).clips)if(c.take)ids.insert(c.take);
        return {ids.begin(),ids.end()};
    }
    std::set<int>chosenNotes(){
        auto ids=noteSelection;if(ids.empty()&&selectedNote>=0)ids.insert(selectedNote);
        if(selected==MasterChannel)return {};
        for(auto it=ids.begin();it!=ids.end();)if(*it<0||*it>=(int)editNotes(channel(selected)).size())it=ids.erase(it);else ++it;
        return ids;
    }
    void stopSweepNote(){
        if(midiOut&&sweepKey>=0)midiOutShortMsg(midiOut,0x80|sweepChannel|(sweepKey<<8));
        sweepKey=-1;
    }
    void tickSweep(){
        if(sweepTrack<0)return;
        if(!audioRecording||!engine.playing||engine.multiRecorders.empty()||!midiOut){stopSweepNote();sweepTrack=-1;takeMode=sweepSavedMode;return;}
        auto frame=engine.multiRecorders[0]->capture->recordedFrames.load();
        if(!frame||engine.countInRemaining>0)return;
        auto rate=engine.rate.load();
        if(sweepKey>=0&&frame>=sweepFrames.back()+rate*sweepHold)stopSweepNote();
        if(!sweepFrames.empty()&&frame<sweepFrames.back()+rate*(sweepHold+sweepTail))return;
        int n=(int)sweepFrames.size();
        if(n<sweepNotes){
            sweepKey=sweepLow+(n/sweepLayers)*sweepStep;
            int velocity=sweepLayers==1?100:(int)std::round(40+76.*(n%sweepLayers)/(sweepLayers-1));
            midiOutShortMsg(midiOut,0x90|sweepChannel|(sweepKey<<8)|(velocity<<16));
            sweepFrames.push_back(frame);return;
        }
        int source=sweepTrack;sweepTrack=-1;
        size_t count=channel(source).clips.size();finishAudioRecording();takeMode=sweepSavedMode;
        if(count>=channel(source).clips.size()||project.tracks.size()>=TrackCount)return;
        auto audio=channel(source).clips.back().audio;if(!audio)return;
        Track layer;layer.name=channel(source).name+" / Keys";
        for(int i=0;i<n;i++){
            size_t a=sweepFrames[i],b=std::min<size_t>(a+(size_t)(rate*(sweepHold+sweepTail)),std::min(audio->left.size(),audio->right.size()));
            if(b<=a)continue;
            auto sample=std::make_shared<Sample>();sample->rate=audio->rate;
            sample->left.assign(audio->left.begin()+a,audio->left.begin()+b);
            sample->right.assign(audio->right.begin()+a,audio->right.begin()+b);
            int k=i%sweepLayers;layer.zones.push_back({sweepLow+(i/sweepLayers)*sweepStep,1+127*k/sweepLayers,127*(k+1)/sweepLayers,sample});
        }
        if(!layer.zones.empty()){history();project.tracks.push_back(std::move(layer));select((int)project.tracks.size()-1);changed();}
    }
    void launchScene(int index){
        auto plan=scenePreview(project,plugins,index,engine.rate);
        logSection();sceneDuration=lastSceneBeat=0;pendingPublish=false;
        engine.publish(std::move(plan));engine.seek=0;engine.playing=true;liveScene=index;nextScene=-1;scenePrevious=0;
    }
    void stopScene(){
        nextScene=-1;
        if(sceneCapture)savePerformance();
        if(liveScene>=0){liveScene=-1;engine.playing=false;engine.seek=0;publish();}
    }
    void productionTick(){
        try{
            if(toolGeneration!=importGeneration){toolGeneration=importGeneration;stemTracks.clear();liveScene=nextScene=-1;sceneLog.clear();sceneCapture=false;engine.referenceOn=false;takeMode=0;}
            tickSweep();
            using namespace std::chrono;
            if(!recording&&!audioRecording&&!exportBusy&&analysisJob.valid()&&analysisJob.wait_for(milliseconds(0))==std::future_status::ready){
                auto notes=analysisJob.get();
                if(analysisGeneration==importGeneration&&!notes.empty()&&project.tracks.size()<TrackCount&&!exportBusy&&!recording){
                    history();appendTrack(project);auto&t=project.tracks.back();t.name="Melody";t.notes=std::move(notes);
                    t.patternLength=std::min(1024.,4*std::ceil((t.notes.back().beat+t.notes.back().length)/4));t.clips={{analysisBeat,t.patternLength}};
                    project.bars=std::min(4096,std::max(project.bars,barsForEnd(analysisBeat+t.patternLength)));select((int)project.tracks.size()-1);changed();
                    notify(d(L"MIDI track added",L"Добавлена дорожка MIDI"));
                }else notify(d(L"No melody added",L"Мелодия не добавлена"));
            }
            if(referenceJob.valid()&&referenceJob.wait_for(milliseconds(0))==std::future_status::ready){referenceLufs=referenceJob.get();matchReference();}
            if(exportBusy)return;
            if(liveScene>=0&&sceneCapture&&engine.seek.load()<0){
                double now=engine.beat.load(),delta=now-lastSceneBeat;
                if(delta<-.001)delta+=sceneLength(project,liveScene);
                sceneDuration+=std::max(0.,delta);lastSceneBeat=now;
            }
            if(nextScene>=0&&(!engine.playing||engine.beat>=sceneAt||engine.beat.load()+.1<scenePrevious))launchScene(nextScene);
            scenePrevious=engine.beat;
            if(liveScene>=0&&(!engine.playing||recording||pendingPublish)){if(sceneCapture)savePerformance();liveScene=nextScene=-1;pendingPublish=true;}
            if(GetTickCount64()-lastSyncTick<300)return;
            lastSyncTick=GetTickCount64();pollFailed();
            if(linkSync.enabled()&&!recording&&!audioRecording){
                if(!linkAllowed()){linkSync.disable();return;}
                if(linkAlign&&engine.playing&&liveScene<0&&linkSync.peers()>0&&engine.seek.load()<0&&GetTickCount64()-lastLinkCorrection>1500){
                    double at=engine.beat.load(),shift=std::remainder(linkSync.phase(linkQuantum,engine.latencyMs.load()/1000.)-at,linkQuantum);
                    if(std::abs(shift)>.12&&at+shift>=0&&at+shift<project.bars*4){engine.seek=at+shift;lastLinkCorrection=GetTickCount64();}
                }
                double bpm=linkSync.tempo();
                if(std::abs(project.bpm-linkTempo)>.005){linkSync.setTempo(project.bpm);linkTempo=project.bpm;}
                else if(std::abs(bpm-linkTempo)>.005&&bpm>=10&&bpm<=999){project.bpm=linkTempo=bpm;changed();}
            }
            if(deskOpen&&deskTab==6)InvalidateRect(window,nullptr,FALSE);
        }catch(const std::exception&e){stopSweepNote();if(sweepTrack>=0)takeMode=sweepSavedMode;sweepTrack=nextScene=-1;notify(pluto::wide(e.what()));}
    }
    bool linkAllowed(){
        if(!project.tempoMap.empty())return false;
        for(auto&t:project.tracks){if(t.frozen)return false;for(auto&c:t.clips)if(c.warp)return false;}
        return true;
    }
    void matchReference(){engine.referenceGain=referenceLufs<=-100?1.f:(float)std::pow(10.,clamp(matchTarget-referenceLufs,-36,12)/20.);}
    void switchIsolation(bool restart){
        auto&chain=plugins[selected];if(toolIndex>=(int)chain.size())return;
        auto&plug=chain[toolIndex];auto&t=channel(selected);
        if(plug->path.empty()||plug->native||plug->unit||plug->araActive())throw std::runtime_error("Select a stereo VST2 or VST3 plug-in");
        for(auto&tr:project.tracks)if(tr.pluginSourceTrack==selected&&tr.pluginSourceSlot==toolIndex)throw std::runtime_error("Disconnect extra plug-in outputs before isolation");
        bool playing=engine.playing;engine.stop();
        try{
            capturePluginStates();std::string message;
            auto next=std::make_shared<Plugin>();auto state=plug->state();
            if(plug->bridge&&!restart){
                if(!next->load(plug->path,engine.rate,message))throw std::runtime_error(message);
                next->restore(state);
            }else if(!next->openIsolated(plug->path,engine.rate,state,message))throw std::runtime_error(message);
            history();plug=next;t.isolated.resize(chain.size());t.isolated[toolIndex]=!!next->bridge;changed();publish();
        }catch(...){engine.start(desiredAudio);engine.playing=playing;throw;}
        engine.start(desiredAudio);engine.playing=playing;
    }
    void startStemBatch(){
        if(exportBusy||stemTracks.empty())return;
        auto ids=stemTracks;for(int id:ids)if(id<0||id>=(int)project.tracks.size())throw std::runtime_error("Select the tracks again");
        auto folder=root/L"renders"/(L"Stems-"+number(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
        fs::create_directories(folder);
        ExportOptions o;o.rate=(int)engine.rate.load();o.tailSeconds=tailTime;o.endBeat=project.bars*4;o.bits=stemBits;o.dither=stemBits==16;
        if(stemRange){if(!project.rangeEnabled||project.loopEnd<=project.loopStart)throw std::runtime_error("Select a range on the ruler");o.startBeat=project.loopStart;o.endBeat=project.loopEnd;}
        closeDesk();exportResume=engine.playing;engine.stop();engine.stopAudition();
        try{
            capturePluginStates();if(exportWorker.joinable())exportWorker.join();
            exportError.clear();exportDone=false;exportControl.progress=0;exportControl.phase=0;exportControl.cancel=false;
            exportPath=folder;exportStarted=GetTickCount64();exportBusy=true;exportSettingsOpen=false;
            exportWorker=std::thread([this,p=project,ids,o,folder,dry=stemDry]{
                CoInitializeEx(nullptr,COINIT_MULTITHREADED);
                try{exportChannels(p,plugins,ids,dry,folder,o,exportControl);}
                catch(const std::exception&e){exportError=e.what();}CoUninitialize();exportDone=true;
            });
        }catch(...){exportBusy=false;restoreAfterExport();throw;}
    }
    std::wstring chordName(const ChordChange&c){
        static const wchar_t*roots[]={L"C",L"C#",L"D",L"Eb",L"E",L"F",L"F#",L"G",L"Ab",L"A",L"Bb",L"B"};
        static const wchar_t*q[]={L"",L"m",L"7",L"m7",L"sus4"};
        return std::wstring(roots[c.root])+q[c.quality];
    }
    void selectTool(int i){
        productionTool=i;toolIndex=0;
#ifdef __APPLE__
        if(i==15){unitList=audioUnits();unitList.erase(std::remove_if(unitList.begin(),unitList.end(),[&](auto&u){return u.instrument!=unitInstruments||(!unitQuery.empty()&&lower(pluto::wide(u.name)).find(lower(unitQuery))==std::wstring::npos);}),unitList.end());}
#endif
    }
    fs::path chooseSound(){return fileDialog(false,L"Audio\0*.wav;*.mp3;*.flac;*.ogg;*.aif;*.aiff\0\0",L"wav",root/L"User Sounds");}
    void productionAction(int cmd){
        if(cmd<=1020){selectTool(cmd-1000);return;}
        if(cmd>=2000&&cmd<2008){scene=cmd-2000;return;}
        if(cmd>=3000&&cmd<3000+TrackCount){int i=cmd-3000;if(!stemTracks.erase(i))stemTracks.insert(i);return;}
        if(cmd>=4000&&cmd<4000+TrackCount){select(cmd-4000);toolIndex=0;return;}
        if(cmd>=6000&&cmd<6032){
            int i=toolIndex*4+(cmd-6000)/8;if(i>=(int)project.tracks.size())return;
            if(sceneCapture||liveScene>=0)throw std::runtime_error("Stop scene playback before editing");
            auto&t=channel(i);if(!t.frozen){history();scene=(cmd-6000)%8;auto&pat=t.scenes[scene];pat=pat==t.activePattern+1?0:t.activePattern+1;changed();}return;
        }
        int c=cmd-1100;
        if(c==90||c==91){toolIndex=std::max(0,toolIndex+(c==90?-1:1));return;}
        if(c==92||c==93){if(!project.tracks.empty()){int k=selected==MasterChannel?0:selected+(c==92?-1:1);select(std::clamp(k,0,(int)project.tracks.size()-1));toolIndex=0;}return;}
        if(c==94){select(MasterChannel);toolIndex=0;return;}
        auto&t=channel(selected);
        if((selected==MasterChannel||t.frozen)&&((productionTool>=6&&productionTool<=12)||productionTool==2||productionTool==17||productionTool==1&&t.frozen))throw std::runtime_error("Select an unfrozen track");
        auto input=[&](const std::wstring&label,double v,double lo,double hi){return deskNumber(label,v,lo,hi);};
        auto selectedNotes=[&](auto action){
            auto ids=chosenNotes();if(ids.empty())throw std::runtime_error("Select notes in the piano roll first");
            history();for(int i:ids)action(editNotes(t)[i]);changed();
        };
        switch(productionTool){
        case 1:switchIsolation(c==2);break;
        case 2:
            if(c==1){takeMode=takeMode==2?0:2;break;}
            if(c==2){auto ids=takeIds();if(!project.rangeEnabled||project.loopEnd<=project.loopStart)throw std::runtime_error("Select a range on the ruler");
                if(toolIndex<(int)ids.size()){history();setComp(t,ids[toolIndex],project.loopStart,project.loopEnd,songClock(project));changed();}}
            break;
        case 3:if(c==3){if(auto v=input(d(L"Pre-roll (beats)",L"Проиграть до записи (доли)"),punchLead,0,32))punchLead=*v;}else takeMode=c==1?1:0;break;
        case 4:
            if(c==4){
                if(auto v=input(d(L"Limit (ms) · 0 = full overlap",L"Длина (мс) · 0 = всё перекрытие"),project.crossfadeLimit*1000,0,30000)){history();project.crossfadeLimit=*v/1000;changed();}
                break;
            }
            if(c==2&&(t.frozen||selected==MasterChannel))throw std::runtime_error("Select an unfrozen track");
            history();
            if(c==1)project.crossfades=!project.crossfades;
            if(c==2)autoCrossfade(t,songClock(project),project.crossfadeShape,project.crossfadeLimit);
            if(c==3)project.crossfadeShape=(project.crossfadeShape+1)%3;
            changed();break;
        case 5:if(c==1)monitorLimit=0;else if(c==2)monitorLimit=5;else if(c==3)monitorLimit=10;
            else if(auto ms=input(d(L"Latency limit (ms)",L"Предел задержки (мс)"),monitorLimit,0,500))monitorLimit=*ms;
            publish();break;
        case 6:{
            if(analysisJob.valid())return;
            if(c==2){if(auto v=input(d(L"Noise gate (dB)",L"Порог (дБ)"),thresholdDb,-80,-10))thresholdDb=*v;break;}
            if(c==3){if(auto v=input(d(L"Minimum note (ms)",L"Длина ноты от (мс)"),minimumNoteMs,15,500))minimumNoteMs=*v;break;}
            if(c==4){quantizeMidi=quantizeMidi==0?.25:quantizeMidi==.25?.5:quantizeMidi==.5?1:0;break;}
            if(c==5){pitchProfile=(pitchProfile+1)%3;break;}
            auto*clip=editingClip();auto sample=clip?clipAudio(t,*clip):t.sample;
            if(!sample||sample->missing)throw std::runtime_error("Select a monophonic audio clip");
            if(project.tracks.size()>=TrackCount)throw std::runtime_error("Track limit reached");
            analysisGeneration=importGeneration;analysisBeat=clip?clip->beat:0;
            double offset=clip?clip->offset:0,seconds=clip?songClock(project).duration(clip->beat,clip->beat+clip->length):90;
            double bpm=songClock(project).bpmAt(analysisBeat);
            analysisJob=std::async(std::launch::async,[sample,offset,seconds,bpm,clock=songClock(project),start=analysisBeat,db=thresholdDb,ms=minimumNoteMs,q=quantizeMidi,profile=pitchProfile]{
                auto notes=detectMelody(*sample,offset,seconds,bpm,std::pow(10.,db/20),ms*.001,profile==1?40:24,profile==2?60:profile==1?88:100);
                std::vector<Note>out;
                auto convert=[&](double beat){return clock.beat(clock.seconds(start)+beat*60/bpm)-start;};
                for(auto n:notes){
                    double end=convert(n.beat+n.length),at=std::max(0.,convert(n.beat));
                    if(q){at=std::round(at/q)*q;end=std::max(at+q,std::round(end/q)*q);}
                    if(at>=1024||end<=at)continue;
                    n.beat=at;n.length=std::min(end,1024.)-at;
                    if(!out.empty()&&at<=out.back().beat+.00001)out.pop_back();
                    if(!out.empty())out.back().length=std::min(out.back().length,at-out.back().beat);
                    out.push_back(n);
                }return out;
            });break;}
        case 7:{
            auto&ch=project.chords;
            if(c==1){
                auto beat=input(d(L"Position in beats, starting at 0",L"Позиция в долях, начиная с 0"),project.rangeEnabled?project.loopStart:engine.beat.load(),0,project.bars*4.);
                if(!beat)break;
                int key=generatorPick({L"C",L"C#",L"D",L"Eb",L"E",L"F",L"F#",L"G",L"Ab",L"A",L"Bb",L"B"});if(key<0)break;
                int q=generatorPick({d(L"Major",L"Мажор"),d(L"Minor",L"Минор"),L"7",L"m7",L"sus4"});if(q<0)break;
                if(ch.size()>=4096&&std::none_of(ch.begin(),ch.end(),[&](auto&m){return std::abs(m.beat-*beat)<.001;}))throw std::runtime_error("Chord limit reached");
                history();ch.erase(std::remove_if(ch.begin(),ch.end(),[&](auto&m){return std::abs(m.beat-*beat)<.001;}),ch.end());
                auto at=std::lower_bound(ch.begin(),ch.end(),*beat,[](auto&a,double b){return a.beat<b;});toolIndex=(int)(at-ch.begin());ch.insert(at,{*beat,key,q});changed();
            }else if(c==2&&toolIndex<(int)ch.size()){history();ch.erase(ch.begin()+toolIndex);changed();}
            else if(c==5){history();t.chordRoot=!t.chordRoot;if(t.chordRoot)t.followChords=true;changed();}
            else if(c==3){history();t.followChords=!t.followChords;changed();}
            else if(c==4)selectedNotes([](Note&n){n.fixedPitch=!n.fixedPitch;});
            break;}
        case 8:
            if(c==1){if(auto value=input(d(L"Transpose (semitones)",L"Сдвиг в полутонах"),t.transpose,-48,48)){history();t.transpose=(int)*value;changed();}}
            if(c==2){if(auto value=input(d(L"Velocity (%)",L"Сила нажатия (%)"),t.dynamics*100,1,200)){history();t.dynamics=(float)(*value/100);changed();}}
            if(c==3){history();t.arp=(t.arp+1)%5;changed();}
            if(c==6){history();t.arpOrder=(t.arpOrder+1)%3;changed();}
            if(c==7){if(auto value=input(d(L"Gate (%)",L"Длительность (%)"),t.arpGate*100,5,100)){history();t.arpGate=float(*value/100);changed();}}
            if(c==4||c==5){
                if(c==4){
                    auto copy=t;copy.notes=midiChain(t,t.notes,t.patternLength);
                    for(auto&pat:copy.patterns)pat.notes=midiChain(t,pat.notes,pat.length);
                    history();t=std::move(copy);
                }else history();
                t.transpose=t.arp=t.arpOrder=0;t.dynamics=1;t.arpGate=.88f;noteSelection.clear();selectedNote=-1;changed();}
            break;
        case 9:
            if(c==1){if(auto v=input(d(L"Root key",L"Основная нота"),zoneRoot,0,127))zoneRoot=(int)*v;}
            if(c==2){if(auto v=input(d(L"Minimum velocity",L"Минимальная сила"),zoneLow,1,zoneHigh))zoneLow=(int)*v;}
            if(c==3){if(auto v=input(d(L"Maximum velocity",L"Максимальная сила"),zoneHigh,zoneLow,127))zoneHigh=(int)*v;}
            if(c==4){
                if(t.audioInput||t.sample||(!plugins[selected].empty()&&plugins[selected][0]->instrument()))throw std::runtime_error("Select a track with no other instrument or audio source");
                if(t.zones.size()>=128)throw std::runtime_error("Layer limit reached");
                auto path=chooseSound();if(path.empty())break;auto sample=readAudio(path);
                history();t.external=false;toolIndex=(int)t.zones.size();t.zones.push_back({zoneRoot,zoneLow,zoneHigh,sample});changed();}
            if(c==6)applyZone(t);if(c==7)autoMap(t);
            if(c==5&&toolIndex<(int)t.zones.size()){history();t.zones.erase(t.zones.begin()+toolIndex);changed();}
            break;
        case 10:
            if(c==1){sweepStep=sweepStep==12?6:sweepStep==6?3:12;break;}
            if(c==3){if(auto v=input(d(L"First note",L"Нижняя нота"),sweepLow,0,sweepHigh))sweepLow=(int)*v;break;}
            if(c==4){if(auto v=input(d(L"Last note",L"Верхняя нота"),sweepHigh,sweepLow,127))sweepHigh=(int)*v;break;}
            if(c==5){sweepLayers=sweepLayers%4+1;break;}
            if(c==6){if(auto v=input(d(L"Hold (seconds)",L"Удержание (с)"),sweepHold,.1,10))sweepHold=*v;break;}
            if(c==7){if(auto v=input(d(L"Release (seconds)",L"Затухание (с)"),sweepTail,.05,10))sweepTail=*v;break;}
            if(!midiOut||!t.audioInput||!t.armed||project.tracks.size()>=TrackCount)throw std::runtime_error("Connect a MIDI output and arm one audio input");
            for(auto&other:project.tracks)if(&t!=&other&&other.armed)throw std::runtime_error("Arm only the synth return");
            sweepNotes=sweepLayers*((sweepHigh-sweepLow)/sweepStep+1);if(sweepNotes>128)throw std::runtime_error("Select up to 128 samples");sweepSavedMode=takeMode;sweepFrames.clear();sweepChannel=(t.midiChannel-1)&15;takeMode=0;
            closeDesk();beginAudioRecording(selected);if(audioRecording)sweepTrack=selected;else takeMode=sweepSavedMode;
            break;
        case 11:
            if(c==1){history();t.mpe=!t.mpe;changed();}
            if(c>=2&&c<=4)exprMode=c-2;
            if(c==5)selectedNotes([](Note&n){n.expression.clear();});
            if(c==6)selectedNotes([&](Note&n){auto&v=n.expression;v.erase(std::remove_if(v.begin(),v.end(),[&](auto&pt){return (pt.message&240)==curveStatus();}),v.end());});
            if(c==7)selectedNotes([&](Note&n){for(auto&pt:n.expression)if((pt.message&240)==curveStatus())
                pt.message^=exprMode==0?0x7f7f00:exprMode==1?0x7f00:0x7f0000;});
            break;
        case 12:
            if(c==1){
                auto label=TextPrompt::show(window,d(L"Articulation",L"Название штриха"),L"Legato");if(!label||label->empty())break;
                auto key=input(d(L"Keyswitch (MIDI)",L"Нота переключения MIDI"),24,0,127);if(!key)break;
                for(auto&item:t.articulations)if(item.second==int(*key))throw std::runtime_error("Keyswitch already assigned");
                history();toolIndex=(int)t.articulations.size();t.articulations.emplace_back(utf8(*label),(int)*key);changed();}
            if(c==2&&toolIndex<(int)t.articulations.size())selectedNotes([&](Note&n){n.articulation=t.articulations[toolIndex].second;});
            if(c==3)selectedNotes([](Note&n){n.articulation=-1;});
            if(c==4&&toolIndex<(int)t.articulations.size()){history();int k=t.articulations[toolIndex].second;
                auto clear=[&](auto&notes){for(auto&n:notes)if(n.articulation==k)n.articulation=-1;};clear(t.notes);for(auto&pat:t.patterns)clear(pat.notes);
                t.articulations.erase(t.articulations.begin()+toolIndex);changed();}
            if(c==5)changeArticulation(t);
            break;
        case 13:
            if(c==1){
                if(!engine.playing)launchScene(scene);else{nextScene=scene;sceneAt=(std::floor(engine.beat.load()/4)+1)*4;scenePrevious=engine.beat;}}
            if(c==2)stopScene();
            if(c==3&&!sceneCapture){
                if(sceneLength(project,scene)<=0)throw std::runtime_error("Add a pattern to this scene first");
                auto copy=project;appendScene(copy,scene,nextSection(copy),sceneLength(copy,scene));history();project=std::move(copy);changed();}
            if(c==4){
                if(sceneCapture){stopScene();break;}
                sceneLog.clear();sceneAnchor=nextSection(project);launchScene(scene);sceneCapture=true;
            }
            if(c==5&&!sceneCapture){
                auto&name=project.sceneNames[scene];
                if(auto s=TextPrompt::show(window,d(L"Scene name",L"Название сцены"),pluto::wide(name))){auto value=utf8(*s);if(value.size()>256)throw std::runtime_error("Name too long");history();name=value;changed();}
            }
            break;
        case 14:
            if(c==1){
                if(linkSync.enabled())linkSync.disable();
                else{if(!linkAllowed())throw std::runtime_error("Use constant tempo and unfreeze tracks before enabling Link");linkSync.enable(project.bpm);linkTempo=project.bpm;}
            }else if(c==3)linkQuantum=linkQuantum==4?6:linkQuantum==6?8:linkQuantum==8?3:4;
            else if(c==4)linkAlign=!linkAlign;
            else if(linkSync.enabled()){engine.seek=std::floor(engine.beat.load()/linkQuantum)*linkQuantum+linkSync.phase(linkQuantum,engine.latencyMs.load()/1000.);engine.playing=true;lastLinkCorrection=GetTickCount64();}
            break;
#ifdef __APPLE__
        case 15:
            if(c<3){unitInstruments=c==1;selectTool(15);}
            else if(c==4){if(auto v=TextPrompt::show(window,d(L"Find Audio Unit",L"Поиск Audio Unit"),unitQuery)){unitQuery=*v;selectTool(15);}}
            else if(toolIndex<(int)unitList.size()){auto path=fs::u8path(unitList[toolIndex].code);closeDesk();loadPlugin(path);}
            break;
#endif
        case 16:
            if(c==1){closeDesk();chooseForeignProject();}
            else{
                auto folder=root/L"renders"/(L"Exchange-"+std::to_wstring(GetTickCount64()));fs::create_directories(folder);
                auto source=folder/L"source.plutoexchange";saveProject(project,source);
                auto tools=workerToolsDirectory(paths.binaries);
                projectImporter.start(workerPythonPath(tools/L"stems"),tools/L"project-import/import_project.py",audioEncoderPath(),fs::absolute(source),folder,window);closeDesk();}
            break;
        case 17:
            if(c==1)toolGroup=toolGroup%8+1;
            if(c==2||c==3){
                history();auto group=mixerSelection;if(!group.count(selected))group={selected};
                for(int id:group)if(id>=0&&id<(int)project.tracks.size())channel(id).vca=c==2?toolGroup:0;changed();}
            if(c==4){auto&db=project.vcaDb[toolGroup-1];if(auto v=input(L"VCA · dB",db,-60,12)){history();db=(float)*v;changed();}}
            if(c==5){auto&name=project.vcaNames[toolGroup-1];if(auto v=TextPrompt::show(window,d(L"Group name",L"Название группы"),pluto::wide(name))){auto value=utf8(*v);if(value.size()>256)throw std::runtime_error("Name too long");history();name=value;changed();}}
            if(c==6){history();project.vcaDb[toolGroup-1]=0;changed();}
            if(c==7){mixerSelection.clear();for(int i=0;i<(int)project.tracks.size();i++)if(channel(i).vca==toolGroup)mixerSelection.insert(i);}
            break;
        case 18:
            if(c==1){
                if(referenceJob.valid())return;
                auto path=chooseSound();if(path.empty())break;auto sample=readAudio(path);
                if(!sample||sample->left.empty()||sample->right.size()!=sample->left.size())throw std::runtime_error("Invalid reference audio");
                bool was=engine.playing;engine.stop();engine.referenceOn=false;engine.reference=sample;engine.referenceFrame=refCue=0;engine.referenceElapsed=0;engine.referenceSeek=-1;engine.referenceBlend=0;
                engine.referenceGain=1;referenceLufs=-120;engine.start(desiredAudio);engine.playing=was;
                referenceJob=std::async(std::launch::async,[sample]{return sampleLevel(*sample);});}
            if(c==2)engine.referenceOn=false;
            if(c==3&&engine.reference){engine.referenceOn=true;engine.playing=true;}
            if(c==4){if(auto v=input(L"LUFS",matchTarget,-50,-3)){matchTarget=*v;matchReference();}}
            if(c==6)measureMix();
            if(c==7&&engine.reference&&!referenceJob.valid()){
                auto sample=engine.reference;
                if(auto v=input(d(L"Reference start (seconds)",L"Начало референса (с)"),refCue,0,std::max(0.,sample->left.size()/double(sample->rate)-.1))){
                    engine.referenceSeek=refCue=*v;
                    referenceJob=std::async(std::launch::async,[sample,start=refCue]{return sampleLevel(*sample,start);});
                }
            }
            if(c==8&&engine.reference&&!referenceJob.valid()){
                bool was=engine.playing;engine.stop();engine.referenceOn=false;engine.reference.reset();engine.referenceBlend=0;refCue=0;referenceLufs=-120;engine.start(desiredAudio);engine.playing=was;}
            if(c==5&&lastMasterLufs>-100){matchTarget=lastMasterLufs;matchReference();}
            break;
        case 19:
            if(c==1){stemTracks.clear();for(int i:stemList())stemTracks.insert(i);}
            if(c==2)stemTracks.clear();
            if(c==3)stemDry=!stemDry;
            if(c==4){if(auto v=input(d(L"Tail (seconds)",L"Хвост (секунды)"),tailTime,0,60))tailTime=*v;}
            if(c==5)startStemBatch();
            if(c==6)stemBits=stemBits==24?32:stemBits==32?16:24;
            if(c==7)stemRange=!stemRange;
            if(c==8){stemOnlyBus=!stemOnlyBus;toolIndex=0;stemTracks.clear();}
            break;
        case 20:
            if(c==1){if(auto v=input(L"LUFS",exportOptions.targetLufs,-36,-5))exportOptions.targetLufs=*v;}
            if(c==2){if(auto v=input(L"dBTP",exportOptions.ceiling,-10,0))exportOptions.ceiling=*v;}
            if(c>=3&&c<=5){exportOptions.targetLufs=c==3?-14:c==4?-16:-23;exportOptions.ceiling=c==5?-2:-1;}
            if(c==6||c==7){exportOptions.loudness=c==6;exportOptions.normalize=false;closeDesk();exportAudio();}
            break;
        }
    }
    unsigned curveStatus(){return exprMode==0?224:exprMode==1?208:176;}
    void toolMove(float x,float y){
        toolTo=clamp((x-toolCanvas.x)/toolCanvas.w,0,1);
        double v=clamp(1-(y-toolCanvas.y)/toolCanvas.h,0,1);
        if(toolDrag==11){
            int pitch=(int)std::round(v*16383),value=(int)std::round(v*127);
            unsigned message=curveStatus()|(exprMode==0?((pitch&127)<<8)|((pitch>>7)<<16):exprMode==1?(value<<8):(74<<8)|(value<<16));
            if(curveInput.size()<1024)curveInput.push_back({toolTo,message});
        }
        if(toolDrag==17){project.vcaDb[toolGroup-1]=(float)(toolTo*72-60);changed();}
        InvalidateRect(window,nullptr,FALSE);
    }
    void endToolDrag(){
        int dragId=toolDrag;toolDrag=-1;ReleaseCapture();
        if(!deskOpen||selected==MasterChannel)return;
        auto&t=channel(selected);
        if(dragId==2){
            auto ids=takeIds();if(toolIndex>=(int)ids.size())return;
            double a=std::min(toolFrom,toolTo),b=std::max(toolFrom,toolTo);if(b-a<.004){a=0;b=1;}
            history();setComp(t,ids[toolIndex],toolBegin+a*(toolEnd-toolBegin),toolBegin+b*(toolEnd-toolBegin),songClock(project));changed();
        }else if(dragId==11&&!chosenNotes().empty()){
            history();t.mpe=true;
            for(int i:chosenNotes()){
                auto&n=editNotes(t)[i];auto&pts=n.expression;
                pts.erase(std::remove_if(pts.begin(),pts.end(),[&](auto&pt){return (pt.message&240)==curveStatus();}),pts.end());
                for(auto pt:curveInput)if(pts.size()<4096){pt.beat*=n.length*.99999;pts.push_back(pt);}
                std::stable_sort(pts.begin(),pts.end(),[](auto&a,auto&b){return a.beat<b.beat;});
            }changed();
        }
        curveInput.clear();InvalidateRect(window,nullptr,FALSE);
    }
    void productionOverlay(Painter&p){
        hits.clear();navBars.clear();p.fill({0,-workspaceTop(),width,height+workspaceTop()},Color(182,0,0,0));
        float w=std::min(880.f,width-24.f),h=std::min(476.f,height-10.f);
        deskBox={(width-w)*.5f,(height-h)*.5f,w,h};auto r=deskBox;
        float x=r.x+18,y=r.y+12,sidebar=std::min(208.f,w*.26f),a=x+sidebar+20,b=w-sidebar-56;
        float pitch=std::min(42.f,(h-124)/7);
        glassCard(p,r,crimson);
        p.bat(x+17,y+17,.5f,crimson);
        p.text(d(L"Production Tools",L"Создание музыки"),{x+44,y,260,32},18,textColor,true,0,false);
        auto&t=channel(selected);
        auto key=[&](std::wstring s,Rect box,int id,bool active=false){
            button(p,s,box,DeskCommand,active,id);
        };
        key(L"‹",{r.x+w-364,y,28,30},1192);
        p.text(pluto::wide(t.name),{r.x+w-330,y,160,30},13,textColor,true,1,false);
        key(L"›",{r.x+w-164,y,28,30},1193);key(L"Master",{r.x+w-129,y,71,30},1194,selected==MasterChannel);
        key(L"×",{r.x+w-47,y,30,30},0);
        const int first[]={1,6,13,17,21};
        std::wstring groups[]={d(L"Recording",L"Запись"),d(L"Writing",L"Композиция"),d(L"Live & exchange",L"Сцена и обмен"),d(L"Mix & export",L"Сведение и экспорт")};
        for(int i=0;i<4;i++)key(groups[i],{x+(w-30)/4*i,y+42,(w-30)/4-6,32},1000+first[i],i==toolCategory());
        y+=91;
        int n=0;
        for(int i=first[toolCategory()];i<first[toolCategory()+1];i++){
#ifndef __APPLE__
            if(i==15)continue;
#endif
            Rect box{x,y+pitch*n++,sidebar,pitch-4};
            if(i==productionTool){p.fill(box,alpha(crimson,34),6);p.fill({box.x,box.y+6,3,box.h-12},crimson,1);}
            p.text(toolName(i),{box.x+12,box.y,box.w-21,box.h},13,i==productionTool?crimson:textColor,i==productionTool,0,false);
            addHit(DeskCommand,box,1000+i);
        }
        p.line(a-11,y,a-11,r.y+h-20,lineColor);
        p.text(toolName(productionTool),{a+5,y,b-10,32},19,textColor,true,0,false);
        auto row=[&](float i){return y+pitch*(1+i);};
        auto label=[&](float i,std::wstring s,bool hot=false){p.text(s,{a+5,row(i),b-10,pitch-4},13,hot?textColor:muted,hot,0,false);};
        auto cell=[&](float i,int col,int count,std::wstring s,int c,bool active=false){float unit=(b+6)/count;key(s,{a+unit*col,row(i),unit-6,pitch-6},1100+c,active);};
        auto nav=[&](float i,size_t count){
            toolIndex=(int)clamp(toolIndex,0,std::max(0,(int)count-1));float top=row(i);
            p.fill({a,top,b,pitch-5},bg,6);
            if(count>1){
                key(L"‹",{a+b-72,top+2,30,pitch-9},1190);key(L"›",{a+b-35,top+2,30,pitch-9},1191);
                p.text(number(toolIndex+1)+L" / "+number(count),{a+b-172,top,94,pitch-5},11,muted,false,1,false);
            }
        };
        auto title=[&](float i,std::wstring s){p.text(s,{a+12,row(i),b-185,pitch-5},13,textColor,true,0,false);};
        auto graph=[&](float i,float size){toolCanvas={a,row(i),b,pitch*size-7};p.fill(toolCanvas,bg,6);
            for(int j=1;j<8;j++)p.line(a+j*b/8,toolCanvas.y+3,a+j*b/8,toolCanvas.y+toolCanvas.h-3,lineColor);
            addHit(DeskCommand,toolCanvas,7900);};
        if((selected==MasterChannel||t.frozen)&&((productionTool>=6&&productionTool<=12)||productionTool==2||productionTool==17||productionTool==1&&t.frozen)){
            label(0,d(L"Choose an unfrozen track with the arrows above.",L"Стрелками сверху выбери дорожку без заморозки."));return;}
        switch(productionTool){
        case 1:{
            auto&chain=plugins[selected];nav(0,chain.size());
            if(chain.empty()){title(0,d(L"No plug-ins",L"Нет плагинов"));label(1,d(L"Insert a stereo VST2 or VST3 on this channel.",L"Добавь стереоплагин VST2 или VST3 на канал."));break;}
            auto&plug=chain[toolIndex];title(0,pluto::wide(plug->info.name));
            label(1,plug->bridgeFailed()?d(L"Worker stopped. Reload the last saved state.",L"Процесс остановлен. Восстанови сохранённые настройки."):plug->bridge?d(L"Running in a separate process",L"Работает в отдельном процессе"):d(L"Running in Pluto",L"Работает внутри Pluto"),true);
            cell(2,0,2,plug->bridge?d(L"Return to Pluto",L"Вернуть в Pluto"):d(L"Isolate",L"Изолировать"),1,!!plug->bridge);
            if(plug->bridge)cell(2,1,2,d(L"Restart",L"Перезапустить"),2);
            label(4,d(L"Automation stays active. Return to Pluto to edit the plug-in.",L"Автоматизация работает. Для настройки верни плагин в Pluto."));break;}
        case 2:{
            cell(0,0,2,d(L"Loop takes",L"Запись дублей"),1,takeMode==2);cell(0,1,2,d(L"Use ruler range",L"Вставить по диапазону"),2);
            auto ids=takeIds();if(ids.empty()){label(1,d(L"Set a loop range, arm the input and start recording.",L"Выдели диапазон, включи вход и начни запись."));break;}
            nav(1,ids.size());title(1,d(L"Take ",L"Дубль ")+number(ids[toolIndex]));graph(2,3);
            drawTakes(p,t,ids);
            label(5,d(L"Drag a phrase to use it. Click to keep the whole take.",L"Выдели фразу мышью или нажми, чтобы взять дубль целиком."));break;}
        case 3:label(0,d(L"Select the recording range on the playlist ruler.",L"Выдели границы записи на линейке плейлиста."));
            label(1,project.rangeEnabled?number(project.loopStart,2)+L"     →     "+number(project.loopEnd,2)+d(L" beats",L" долей"):d(L"No active range",L"Нет активного диапазона"),true);
            cell(2,0,2,d(L"Punch in / out",L"По диапазону"),1,takeMode==1);cell(2,1,2,d(L"Normal",L"Обычная запись"),2,!takeMode);
            cell(4,0,1,d(L"Pre-roll (beats)   ",L"До начала записи (доли)   ")+number(punchLead,2),3);break;
        case 4:label(0,d(L"Blend overlapping audio clips.",L"Плавный переход между перекрывающимися аудиоклипами."));
            for(int j=0;j<90;j++){float x0=a+j*b/90,x1=x0+b/90;
                for(int sign:{1,-1}){auto shape=[&](int k){return row(1)+pitch*1.7f*(1.f-fadeValue((sign>0?k:90-k)/90.,project.crossfadeShape));};p.line(x0,shape(j),x1,shape(j+1),sign>0?crimson:muted,2);}}
            cell(3,0,2,d(L"Auto crossfades",L"Автопереходы"),1,project.crossfades);cell(3,1,2,d(L"Write fades to clips",L"Записать в клипы"),2);
            cell(4,0,2,project.crossfadeShape==1?d(L"Equal power",L"Постоянная мощность"):project.crossfadeShape==2?d(L"S-curve",L"S-кривая"):d(L"Linear",L"Линейный"),3);
            cell(4,1,2,project.crossfadeLimit?number(1000*project.crossfadeLimit)+L" ms":d(L"Full overlap",L"Всё перекрытие"),4);
            label(5,d(L"Shift + double-click a fade handle to change its curve.",L"Shift и двойной щелчок по краю фейда меняют форму кривой."));break;
        case 5:{
            label(0,d(L"Monitoring budget for armed channels and their outputs",L"Задержка при мониторинге и записи с учётом выходных шин"));
            cell(1,0,4,d(L"Off",L"Выкл."),1,!monitorLimit);cell(1,1,4,L"5 ms",2,monitorLimit==5);cell(1,2,4,L"10 ms",3,monitorLimit==10);cell(1,3,4,number(monitorLimit,1)+L" ms",4);
            auto plan=engine.uiSnapshot();if(plan&&!plan->liveBypass.empty()){nav(3,plan->liveBypass.size());auto [id,k]=plan->liveBypass[toolIndex];if((id==MasterChannel||id<(int)project.tracks.size())&&k<(int)plugins[id].size())title(3,number(plugins[id][k]->latency()*1000./engine.rate.load(),1)+L" ms   ·   "+pluto::wide(channel(id).name+" / "+plugins[id][k]->info.name));}
            else label(3,d(L"No effects bypassed",L"Все эффекты работают"));
            label(4,d(L"Offline export always includes the full chain.",L"При экспорте используется полная цепочка."));break;}
        case 6:label(0,d(L"Select a vocal or bass clip with one note at a time.",L"Выбери клип с одноголосным вокалом или басом."));
            label(1,d(L"Up to 90 seconds from the start of the selected clip.",L"До 90 секунд с начала выбранного клипа."));
            cell(2,0,2,d(L"Gate   ",L"Порог   ")+number(thresholdDb)+L" dB",2);
            cell(2,1,2,d(L"Min. note   ",L"Мин. длина   ")+number(minimumNoteMs)+L" ms",3);
            cell(3,0,2,pitchProfile==0?d(L"Auto",L"Авто"):pitchProfile==1?d(L"Voice",L"Голос"):d(L"Bass",L"Бас"),5);
            cell(3,1,2,d(L"Quantize   ",L"Сетка   ")+(quantizeMidi?L"1/"+number(4/quantizeMidi):d(L"Off",L"Выкл.")),4,quantizeMidi>0);
            cell(4,0,1,analysisJob.valid()?d(L"Analyzing",L"Анализ"):d(L"Create MIDI track",L"Создать MIDI-дорожку"),1,true);break;
        case 7:{
            auto&ch=project.chords;nav(0,ch.size());title(0,ch.empty()?d(L"No chords",L"Аккордов нет"):chordName(ch[toolIndex])+L"   ·   "+number(ch[toolIndex].beat,2));
            cell(1,0,2,d(L"Add / replace",L"Добавить или заменить"),1);cell(1,1,2,d(L"Remove",L"Удалить"),2);
            cell(2,0,1,d(L"Follow root only · Bass",L"Только основной тон · Бас"),5,t.chordRoot&&t.followChords);
            cell(3,0,2,d(L"Follow chords",L"Следовать аккордам"),3,t.followChords);cell(3,1,2,d(L"Lock / unlock notes",L"Закрепить или отпустить ноты"),4);
            label(4,d(L"Lock selected notes to preserve their pitch.",L"У закреплённых нот высота сохраняется."));break;}
        case 8:{
            const wchar_t*arp[]={L"Off",L"1/8",L"1/16",L"1/32",L"1/8T"};
            std::wstring names[]={d(L"Transpose",L"Транспозиция"),d(L"Velocity",L"Динамика"),d(L"Arpeggiator",L"Арпеджиатор")};
            for(int j=0;j<3;j++)p.text(names[j],{a+(b+6)*j/3,row(0),(b+6)/3-6,pitch-6},13,muted,false,1,false);
            cell(1,0,3,number(t.transpose)+L" st",1);cell(1,1,3,number(t.dynamics*100)+L"%",2);cell(1,2,3,arp[t.arp],3,t.arp!=0);
            cell(2,0,2,t.arpOrder==0?d(L"Ascending",L"Вверх"):t.arpOrder==1?d(L"Descending",L"Вниз"):d(L"Up & down",L"Вверх и вниз"),6);
            cell(2,1,2,d(L"Gate   ",L"Длительность   ")+number(t.arpGate*100)+L"%",7);
            cell(3,0,2,d(L"Print all patterns",L"Применить ко всем паттернам"),4);cell(3,1,2,d(L"Reset",L"Сбросить"),5);break;}
        case 9:
            cell(0,0,3,d(L"Root ",L"Нота ")+number(zoneRoot),1);cell(0,1,3,L"Min "+number(zoneLow),2);cell(0,2,3,L"Max "+number(zoneHigh),3);
            cell(1,0,2,d(L"Add layer",L"Добавить слой"),4);cell(1,1,2,d(L"Remove layer",L"Удалить слой"),5);
            nav(3,t.zones.size());if(t.zones.empty())title(3,d(L"No layers",L"Нет слоёв"));else{auto&z=t.zones[toolIndex];title(3,number(z.root)+L"   ·   "+number(z.low)+L" – "+number(z.high)+L"   "+z.sample->path.filename().wstring());}
            if(!t.zones.empty()){
                auto&z=t.zones[toolIndex];cell(2,0,2,L"MIDI "+number(z.first)+L" – "+number(z.last)+L"   ·   "+number(20*std::log10(std::max(.001f,z.gain)),1)+L" dB",6);
                cell(2,1,2,d(L"Map by root key",L"Разложить по клавишам"),7);}
            label(4,d(L"Matching layers alternate on each note.",L"Слои с одинаковыми настройками чередуются."));break;
        case 10:label(0,d(L"Connect MIDI out and arm only the synth return.",L"Подключи MIDI-выход и включи запись только для синтезатора."));
            cell(1,0,3,d(L"First   ",L"От   ")+number(sweepLow),3);cell(1,1,3,d(L"Last   ",L"До   ")+number(sweepHigh),4);
            cell(1,2,3,d(L"Layers   ",L"Слоёв   ")+number(sweepLayers),5);
            cell(3,0,2,d(L"Hold   ",L"Удержание   ")+number(sweepHold,2)+L" s",6);cell(3,1,2,d(L"Release   ",L"Затухание   ")+number(sweepTail,2)+L" s",7);
            label(5,L"MIDI "+number(t.midiChannel)+L"    ·    "+number(sweepLayers*((sweepHigh-sweepLow)/sweepStep+1))+d(L" samples    ·    ",L" сэмплов    ·    ")+number(sweepLayers*((sweepHigh-sweepLow)/sweepStep+1)*(sweepHold+sweepTail),1)+L" s",true);
            cell(2,0,2,d(L"Step ",L"Шаг ")+number(sweepStep)+L" st",1);cell(2,1,2,d(L"Record layers",L"Записать слои"),2,true);
            label(4,d(L"Stop cancels sampling and keeps the recording.",L"При остановке сохранится исходная запись."));break;
        case 11:{
            cell(0,0,4,L"MPE",1,t.mpe);cell(0,1,4,d(L"Pitch",L"Высота"),2,!exprMode);cell(0,2,4,d(L"Pressure",L"Давление"),3,exprMode==1);cell(0,3,4,d(L"Timbre",L"Тембр"),4,exprMode==2);
            graph(1,3);p.line(a,toolCanvas.y+toolCanvas.h/2,a+b,toolCanvas.y+toolCanvas.h/2,alpha(muted,139));auto notes=chosenNotes();if(!notes.empty()){
                auto&n=editNotes(t)[*notes.begin()];float px=0,py=0;
                for(auto&pt:(toolDrag==11?curveInput:n.expression))if((pt.message&240)==curveStatus()){
                    int m=pt.message;double value=exprMode==0?(((m>>8)&127)+128*((m>>16)&127))/16383.:((m>>(exprMode==1?8:16))&127)/127.;
                    float xx=a+b*clamp(pt.beat/(toolDrag==11?1:n.length),0,1),yy=toolCanvas.y+(1-value)*toolCanvas.h;
                    if(px)p.line(px,py,xx,yy,crimson,2);else p.fill({xx-2,yy-2,4,4},textColor,2);px=xx;py=yy;
                }}
            label(4,notes.empty()?d(L"Select notes in the piano roll first.",L"Сначала выдели ноты в пиано-ролле."):d(L"Draw a curve for the selected notes.",L"Нарисуй кривую для выделенных нот."));
            cell(5,0,3,d(L"Invert",L"Инвертировать"),7);cell(5,1,3,d(L"Clear curve",L"Стереть кривую"),6);cell(5,2,3,d(L"Clear all expression",L"Сбросить все кривые"),5);break;}
        case 12:{
            auto&map=t.articulations;nav(0,map.size());title(0,map.empty()?d(L"No articulations",L"Нет артикуляций"):pluto::wide(map[toolIndex].first)+L"   ·   MIDI "+number(map[toolIndex].second));
            cell(1,0,2,d(L"New articulation",L"Новая артикуляция"),1);cell(1,1,2,d(L"Remove from map",L"Удалить из карты"),4);
            if(!map.empty())cell(2,0,1,d(L"Edit name and keyswitch",L"Изменить название и ноту"),5);
            cell(3,0,2,d(L"Assign to notes",L"Назначить нотам"),2);cell(3,1,2,d(L"Clear assignment",L"Снять назначение"),3);
            label(4,d(L"A keyswitch is sent before each assigned note.",L"Перед каждой нотой отправляется команда смены штриха."));break;}
        case 13:case 19:{
            bool scenes=productionTool==13;auto ids=scenes?std::vector<int>{}:stemList();
            int total=scenes?(int)project.tracks.size():(int)ids.size();
            float left=b*.32f,u=(b-left)/8;
            if(scenes){
                key(project.sceneNames[scene].empty()?d(L"Name scene ",L"Назвать сцену ")+number(scene+1):pluto::wide(project.sceneNames[scene]),{a+b*.51f,y,b*.49f,pitch-7},1105);
                p.text(sceneCapture?d(L"Recording",L"Идёт запись"):d(L"Track  /  Pattern",L"Трек  /  Паттерн"),{a+5,row(0),left-10,pitch-6},12,sceneCapture?crimson:muted,true,0,false);
                for(int j=0;j<8;j++)key(number(j+1)+(liveScene==j?L" •":nextScene==j?L" +":L""),{a+left+j*u,row(0),u-4,pitch-6},2000+j,j==scene);
            }
            else{cell(0,0,3,d(L"All",L"Все"),1);cell(0,1,3,d(L"None",L"Снять выбор"),2);cell(0,2,3,stemDry?d(L"Pre FX",L"До эффектов"):d(L"Post FX",L"После эффектов"),3,!stemDry);}
            if(!scenes){
                float uw=b*.18f;
                key(stemOnlyBus?d(L"Buses",L"Шины"):d(L"Tracks",L"Дорожки"),{a+b-3*uw,y,uw-4,pitch-9},1108,stemOnlyBus);
                key(stemRange?d(L"Range",L"Отрезок"):d(L"Song",L"Весь трек"),{a+b-2*uw,y,uw-4,pitch-9},1107,stemRange);
                key(number(stemBits)+L" bit",{a+b-uw,y,uw-4,pitch-9},1106);
                if(!total)label(2,d(L"No buses in this session.",L"В проекте нет шин."));
            }
            int per=scenes?4:8;toolIndex=std::min(toolIndex,std::max(0,(total-1)/per));
            for(int j=0;j<per;j++){
                int k=toolIndex*per+j;if(k>=total)break;if(!scenes)k=ids[k];
                auto&tr=project.tracks[k];float yy=row(1+j%4);
                std::wstring name=number(k+1)+L"   "+pluto::wide(tr.name);
                if(scenes){
                    key(name,{a,yy,left-5,pitch-6},4000+k,k==selected);
                    for(int col=0;col<8;col++){
                        int pat=tr.scenes[col];key(pat?number(pat):L"+",{a+left+u*col,yy,u-4,pitch-6},6000+j*8+col,pat!=0);
                    }
                }else{
                    Rect tile{a+(j/4)*b*.5f,yy,b*.5f-5,pitch-6};
                    bool on=stemTracks.count(k)!=0;auto tone=trackColor(k);
                    p.fill(tile,blend(raised,tone,on?.18f:.025f),6);
                    float cx=tile.x+16,cy=tile.y+tile.h*.5f;
                    p.fill({cx-7,cy-7,14,14},on?tone:muted,4);
                    if(on){p.line(cx-4,cy,cx-1,cy+3,bg,1.8f);p.line(cx-1,cy+3,cx+4,cy-3,bg,1.8f);}
                    else p.fill({cx-6,cy-6,12,12},panel,3);
                    p.text(name,{tile.x+31,tile.y,tile.w-39,tile.h},12,on?textColor:blend(muted,textColor,.48f),on,0,false);
                    addHit(DeskCommand,tile,3000+k,0,name);
                }
            }
            key(L"‹",{a,row(5),32,pitch-6},1190);key(L"›",{a+38,row(5),32,pitch-6},1191);
            float v=(b-78)/(scenes?4:2);
            auto bottom=[&](int pos,std::wstring s,int id){key(s,{a+78+pos*v,row(5),v-5,pitch-6},1100+id,scenes&&(pos==0||pos==3&&sceneCapture));};
            if(scenes){bottom(0,d(L"Launch",L"Запустить"),1);bottom(1,d(L"Stop",L"Стоп"),2);bottom(2,d(L"Append",L"В плейлист"),3);bottom(3,sceneCapture?d(L"Finish",L"Завершить"):d(L"Record",L"Записать"),4);}
            else{bottom(0,d(L"Tail ",L"Хвост ")+number(tailTime,1)+L" s",4);if(!stemTracks.empty())bottom(1,d(L"Export ",L"Экспорт ")+number(stemTracks.size()),5);
                else p.text(d(L"Select tracks to export",L"Выбери дорожки для экспорта"),{a+78+v,row(5),v-5,pitch-6},11,muted,false,1,false);}
            break;}
        case 14:label(0,linkSync.enabled()?number(linkSync.tempo(),2)+L" BPM      ·      "+d(L"Peers ",L"Подключений ")+number(linkSync.peers()):d(L"Sync with apps on the same local network.",L"Синхронизация с приложениями в локальной сети."),true);
            cell(2,0,2,linkSync.enabled()?d(L"Disconnect",L"Отключить"):d(L"Enable Link",L"Включить Link"),1,linkSync.enabled());
            cell(2,1,2,d(L"Align & play",L"Синхронизировать и играть"),2);
            cell(3,0,2,d(L"Cycle (beats)   ",L"Цикл (доли)   ")+number(linkQuantum),3);
            cell(3,1,2,d(L"Correct drift",L"Коррекция сдвига"),4,linkAlign);
            label(4,d(L"Requires constant tempo. Drift correction can reposition playback.",L"Нужен постоянный темп. Коррекция может сдвинуть позицию проигрывания."));break;
        case 15:
            cell(0,0,2,d(L"Instruments",L"Инструменты"),1,unitInstruments);cell(0,1,2,d(L"Effects",L"Эффекты"),2,!unitInstruments);
            cell(1,0,1,unitQuery.empty()?d(L"Find Audio Unit",L"Поиск Audio Unit"):unitQuery,4,!unitQuery.empty());
            nav(2,unitList.size());title(2,unitList.empty()?d(L"No components",L"Нет компонентов"):pluto::wide(unitList[toolIndex].name));
            if(!unitList.empty())cell(3,0,1,d(L"Load Audio Unit",L"Загрузить Audio Unit"),3,true);break;
        case 16:
            label(0,d(L"Exchange clips, MIDI and supported automation.",L"Обмен клипами, MIDI и поддерживаемой автоматизацией."));
            label(1,d(L"Check the transfer report for unsupported devices.",L"Проверь список неперенесённых устройств в отчёте."));
            cell(3,0,2,d(L"Import",L"Импорт"),1);cell(3,1,2,d(L"Export",L"Экспорт"),2);break;
        case 17:{
            auto gain=project.vcaDb[toolGroup-1];cell(0,0,2,L"VCA "+number(toolGroup)+L"   "+pluto::wide(project.vcaNames[toolGroup-1]),1,true);cell(0,1,2,number(gain,1)+L" dB",4);
            graph(1,1);float xx=a+(float)clamp((gain+60)/72,0,1)*b,yy=row(1)+(pitch-7)/2;
            p.line(a,yy,xx,yy,crimson,3);p.fill({xx-4,yy-11,8,22},textColor,3);
            cell(2,0,2,d(L"Assign mixer selection",L"Назначить выбранным"),2,t.vca==toolGroup);cell(2,1,2,d(L"Unlink",L"Отвязать"),3);
            cell(3,0,3,d(L"Rename",L"Название"),5);cell(3,1,3,L"0 dB",6);cell(3,2,3,d(L"Select members",L"Выбрать группу"),7);
            std::wstring names;for(auto&tr:project.tracks)if(tr.vca==toolGroup&&names.size()<90)names+=(names.empty()?L"":L"   ·   ")+pluto::wide(tr.name);
            label(4,names.empty()?d(L"No tracks assigned",L"Дорожки не назначены"):names);break;}
        case 18:
            cell(0,0,1,engine.reference?engine.reference->path.filename().wstring():d(L"Choose reference",L"Выбрать референс"),1);
            cell(1,0,2,d(L"A   Mix",L"A   Микс"),2,!engine.referenceOn);cell(1,1,2,d(L"B   Reference",L"B   Референс"),3,engine.referenceOn);
            if(engine.reference)label(2,referenceJob.valid()?d(L"Measuring",L"Измерение"):number(engine.referenceElapsed.load(),1)+L" s    ·    "+number(referenceLufs,1)+L" LUFS    ·    "+number(20*std::log10(std::max(.001f,engine.referenceGain.load())),1)+L" dB");
            cell(3,0,2,number(matchTarget,1)+L" LUFS",4);cell(3,1,2,d(L"Match last export",L"Как в последнем экспорте"),5);
            if(engine.reference){cell(4,0,3,d(L"Match mix",L"Сравнять с миксом"),6);cell(4,1,3,d(L"Cue   ",L"Начало   ")+number(refCue,1)+L" s",7);cell(4,2,3,d(L"Unload",L"Убрать"),8);}
            label(5,d(L"Bypasses the master and stays out of exports.",L"Идёт в обход мастера и не попадает в экспорт."));break;
        case 20:
            cell(0,0,2,number(exportOptions.targetLufs,1)+L" LUFS",1);cell(0,1,2,number(exportOptions.ceiling,1)+L" dBTP",2);
            cell(1,0,3,L"−14 LUFS",3);cell(1,1,3,L"−16 LUFS",4);cell(1,2,3,L"−23 LUFS",5);
            label(2,d(L"The peak ceiling takes priority over loudness.",L"Ограничение пиков имеет приоритет над громкостью."));
            cell(4,0,2,d(L"Apply and export",L"К экспорту с настройками"),6,true);cell(4,1,2,d(L"Without adjustment",L"Без коррекции"),7);
            if(lastMasterLufs>-100)label(5,d(L"Last export   ",L"Экспорт   ")+number(lastInputLufs,1)+L" → "+number(lastMasterLufs,1)+L" LUFS    ·    "+number(lastMasterPeak,1)+L" dBTP    ·    Δ "+number(lastMasterLufs-lastTargetLufs,1)+L" LU");
            break;
        }
    }
