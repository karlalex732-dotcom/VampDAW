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
    auto file=folder/"review.vamp";saveProject(song,file);
    auto restored=loadProject(file);auto&r=restored.tracks.at(0);
    require(r.mpe&&r.notes.at(0).expression.size()==1&&r.articulations.size()==1&&r.zones.size()==3&&r.scenes[1]==1&&r.vca==2&&restored.tracks.at(1).clips.at(0).take==1,"Production project round trip");
    auto scene=scenePreview(restored,app->plugins,1,48000);require(!scene->events.empty()&&scene->loop,"Scene preview");
    ExportOptions opt;opt.rate=48000;opt.endBeat=5;opt.loudness=true;opt.targetLufs=-18;ExportControl ctl;
    renderWav(*compile(song),folder/"master.wav",opt,&ctl);auto master=readWav(folder/"master.wav");
    require(std::abs(sampleLevel(*master)+18)<.35&&ctl.measuredPeak<-.95,"Loudness normalization and true peak");
    opt.loudness=false;exportChannels(song,app->plugins,{0,1},false,folder,opt,ctl);
    require(readWav(folder/safeStemName(t,0))->left.size()==readWav(folder/safeStemName(u,1))->left.size(),"Aligned stem export");
    report["production_audio"]=true;
    auto fixture=fs::current_path()/"build"/"vst2-fixture-0.dll";
    if(fs::is_regular_file(fixture)){
        Plugin test;std::string err;
        if(!test.openIsolated(fixture,48000,Json{},err))throw std::runtime_error("Worker: "+err);
        float l[128]={},r[128]={};l[0]=r[0]=.5f;test.process(l,r,128,nullptr,0,0,120,true);
        require(!test.bridgeFailed(),"Worker rendered first audio block");report["isolated_vst"]=true;
    }
}