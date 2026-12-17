{
    auto sample=std::make_shared<Sample>();sample->rate=48000;
    for(int i=0;i<96000;i++){float value=.25f*std::sin(6.28318530718*440*i/sample->rate);sample->left.push_back(value);sample->right.push_back(value);}
    auto notes=detectMelody(*sample,0,2,120);
    require(!notes.empty()&&notes[0].pitch==69&&notes[0].length>3.9,"Monophonic pitch and timing");
    double measured=sampleLevel(*sample);require(measured>-16&&measured<-10,"Integrated level");
    auto folder=app->root/"production";fs::create_directories(folder);
    Project song;song.tracks.clear();appendTrack(song);appendTrack(song);song.bpm=120;song.bars=2;song.crossfades=true;
    auto&t=song.tracks[0];t.vca=2;song.vcaDb[1]=-3;t.name="Test";t.notes=notes;t.notes[0].articulation=20;
    t.articulations={{"Legato",20}};t.mpe=true;t.notes[0].expression={{.2,0x4000e1}};t.scenes[1]=1;
    t.followChords=true;song.chords={{0,0,0}};t.transpose=2;t.arp=1;t.clips={{0,4}};
    require(harmonizedPitch(61,song.chords,0)==60&&midiChain(t,notes,4).size()==8,"Chords and arpeggiation");
    t.zones={{60,1,63,sample},{60,64,127,sample},{60,64,127,sample}};
    require(chooseZone(t.zones,61,100,0)!=chooseZone(t.zones,61,100,1),"Velocity layer round robin");
    auto&u=song.tracks[1];u.clips={{0,3},{2,3}};for(auto&c:u.clips)c.audio=sample;
    autoCrossfade(u,songClock(song));require(std::abs(u.clips[0].fadeOut-.5)<1e-5,"Automatic crossfade");
    u.clips[0].take=1;u.clips[1].take=2;setComp(u,2,2,3,songClock(song));require(u.clips.size()==4&&u.clips[1].muted,"Take comping");
    auto file=folder/"review.pluto";saveProject(song,file);
    auto restored=loadProject(file);auto&r=restored.tracks.at(0);
    require(r.mpe&&r.notes.at(0).expression.size()==1&&r.articulations.size()==1&&r.zones.size()==3&&r.scenes[1]==1&&r.vca==2&&restored.tracks.at(1).clips.at(0).take==1,"Production project round trip");
    auto scene=scenePreview(restored,app->plugins,1,48000);require(!scene->events.empty()&&scene->loop,"Scene preview");
    ExportOptions opt;opt.rate=48000;opt.endBeat=5;opt.loudness=true;opt.targetLufs=-18;ExportControl ctl;
    renderWav(*compile(song),folder/"master.wav",opt,&ctl);auto master=readWav(folder/"master.wav");
    require(std::abs(sampleLevel(*master)+18)<.35&&ctl.measuredPeak<-.95,"Loudness normalization and true peak");
    auto stems=folder/("batch-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));fs::create_directories(stems);
    opt.loudness=false;opt.startBeat=1;opt.endBeat=4;opt.bits=16;exportChannels(song,app->plugins,{0,1},false,stems,opt,ctl);
    require(readWav(stems/safeStemName(t,0))->left.size()==readWav(stems/safeStemName(u,1))->left.size(),"Aligned stem export");
    require(fs::is_regular_file(stems/"channels.json")&&std::abs(int(readWav(stems/safeStemName(t,0))->left.size())-72000)<2,"Selected stem range and manifest");
    require(ctl.inputLufs>-100&&std::abs(ctl.measuredLufs+18)<.35,"Before and after loudness");
    auto plan=compile(song);require(mixLevel(*plan,48000,0,ctl)>-100&&sampleLevel(*sample,.5)>-100,"Mix and reference windows");
    auto copy=song;auto&voice=copy.tracks[0];voice.arpOrder=2;voice.arpGate=.5f;voice.chordRoot=true;
    voice.zones[0].first=48;voice.zones[0].last=68;voice.zones[0].gain=.7f;
    copy.crossfadeShape=2;copy.crossfadeLimit=.025;copy.vcaNames[1]="Strings";copy.sceneNames[1]="Verse";
    appendScene(copy,1,nextSection(copy),6.5);
    require(voice.clips.back().name=="Verse"&&voice.clips.back().length==6.5&&voice.clips.back().beat==8,"Timed scene capture");
    saveProject(copy,folder/"extended.pluto");auto again=loadProject(folder/"extended.pluto");auto&saved=again.tracks[0];
    require(again.vcaNames[1]=="Strings"&&again.sceneNames[1]=="Verse"&&again.crossfadeShape==2&&std::abs(again.crossfadeLimit-.025)<1e-5&&saved.chordRoot&&saved.arpOrder==2&&saved.arpGate==.5f,"Extended project round trip");
    require(!chooseZone(saved.zones,30,30,0)&&chooseZone(saved.zones,48,30,0)&&std::abs(saved.zones[0].gain-.7)<1e-4,"Layer key range and gain");
    require(harmonizedPitch(65,song.chords,0,true)==60&&harmonizedPitch(65,song.chords,0)==64,"Root-only bass");
    voice.transpose=0;voice.notes[0].pitch=60;auto extra=voice.notes[0];extra.pitch=67;extra.beat=.5;extra.length=.75;
    voice.notes.push_back(extra);auto ordered=midiChain(voice,voice.notes,2);
    require(ordered.size()==4&&ordered[0].pitch==60&&ordered[1].pitch==67&&ordered[2].pitch==60&&ordered[0].length==.25,"Staggered held notes and gate");
    auto&layer=copy.tracks[1];layer.clips={{0,4},{3,2}};for(auto&c:layer.clips)c.audio=sample;
    autoCrossfade(layer,songClock(copy),2,.02);require(std::abs(layer.clips[0].fadeOut-.02)<1e-6&&layer.clips[1].fadeShape==2,"Fade length and shape");
    layer.clips={{0,4},{0,1}};layer.clips[0].take=1;layer.clips[1].take=2;setComp(layer,2,0,4,songClock(copy));
    require(layer.clips.size()==3&&!layer.clips[1].muted&&layer.clips[1].beat==1,"Partial last take keeps the previous ending");
    layer.armed=voice.armed=true;int masterLatency=-1;
    auto skip=monitorRouting(copy,10,[&](int i,int&used,int budget,auto&skipped){
        if(i==MasterChannel)masterLatency=used;
        int ms=i==0?6:i==1?8:3;if(ms+used>budget)skipped.emplace_back(i,0);else used+=ms;});
    require(skip.size()==1&&skip[0].first==MasterChannel&&masterLatency==8,"Independent paths merge by maximum");
    require(detectMelody(*sample,0,2,120,.5).empty(),"Melody gate");
    auto old=app->project;int oldId=app->selected;app->project=song;app->selected=0;
    app->runCommand(108);app->selectTool(2);app->productionAction(1101);require(app->takeMode==2,"Loop take toggle");
    app->selectTool(3);app->productionAction(1101);require(app->takeMode==1,"Punch toggle");app->productionAction(1102);
    app->selectTool(8);auto&tr=app->project.tracks[0];tr.patterns.push_back({"Second",4,tr.notes});app->productionAction(1104);
    require(!tr.arp&&tr.notes.size()==8&&tr.patterns[0].notes.size()==8,"Print all patterns");
    app->selectTool(10);app->productionAction(1105);require(app->sweepLayers==3,"Sampling layers");
    app->selectTool(11);app->noteSelection={0};app->productionAction(1102);app->productionAction(1107);
    require(tr.notes[0].expression.size()==1&&tr.notes[0].expression[0].message!=0x4000e1,"Expression invert");
    app->selectTool(12);app->productionAction(1104);require(tr.notes[0].articulation==-1&&tr.patterns[0].notes[0].articulation==-1,"Delete keyswitch");
    app->selectTool(13);app->productionAction(6003);require(tr.scenes[3]==1,"Scene cell");
    app->productionAction(1103);require(app->project.tracks[0].clips.back().beat==8,"Append scene");
    app->selectTool(14);app->productionAction(1103);app->productionAction(1104);require(app->linkAlign&&app->linkQuantum==6,"Link options");
    app->selectTool(17);app->productionAction(1101);app->productionAction(1107);require(app->mixerSelection.count(0),"VCA membership");
    app->selectTool(19);app->project.tracks[1].bus=true;app->productionAction(1108);app->productionAction(1101);
    require(app->stemTracks.size()==1&&app->stemTracks.count(1),"Only buses");
    app->closeDesk();app->project=std::move(old);app->selected=oldId;
    report["production_extended"]=true;
    report["production_audio"]=true;
    auto fixture=fs::current_path()/"build"/"vst2-fixture-0.dll";
    if(fs::is_regular_file(fixture)){
        Plugin test;std::string err;
        if(!test.openIsolated(fixture,48000,Json{},err))throw std::runtime_error("Worker: "+err);
        std::vector<Point>curve={{0,.35f},{2,.85f}};
        for(int i=0;i<96;i++){
            float l[128]={},r[128]={};l[0]=r[0]=.5f;test.process(l,r,128,nullptr,0,i/48.,120,true,&curve,0);
            if(test.bridgeFailed())throw std::runtime_error("Isolated worker missed block "+std::to_string(i));
        }
        require(!test.bridgeFailed(),"Worker rendered first audio block");report["isolated_vst"]=true;
    }
}