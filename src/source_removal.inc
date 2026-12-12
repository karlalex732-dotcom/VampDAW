    int focusedSourceTrack=-1;
    bool hasTrackSource(int index)const{return index>=0&&index<(int)project.tracks.size()&&(!channelConst(index).zones.empty()||channelConst(index).sample||channelConst(index).audioInput||(pluginExists(index,0)&&(plugins[index][0]->instrument()||plugins[index][0]->araActive())));}
    void sourceRemoveButton(Painter&p,Rect r,int index){p.text(L"×",r,14,muted,false,1);addHit(ClearSource,r,index);}
    void removeSlotAutomation(Track&t,int slot){
        t.automationLanes.erase(std::remove_if(t.automationLanes.begin(),t.automationLanes.end(),[&](auto&lane){return lane.target==2&&lane.slot==slot;}),t.automationLanes.end());
        if(t.automationTarget!=2||t.automationSlot!=slot)return;
        t.automation.clear();t.automationTarget=0;t.automationSlot=-1;t.automationParam=0;t.automationName="Volume";t.automationEnabled=false;automationPoint=-1;
        auto saved=std::find_if(t.automationLanes.begin(),t.automationLanes.end(),[](auto&lane){return lane.target==0;});
        if(saved!=t.automationLanes.end()){t.automation=std::move(saved->points);t.automationEnabled=saved->enabled;t.automationLanes.erase(saved);}
    }
    void removeTrackSource(int index){
        if(!hasTrackSource(index)||frozenSource(index))return;
        if(audioRecording||sampleBusy||warpBusy){notify(L"Finish processing or recording before removing the source");return;}
        if(pluginExists(index,0)&&(plugins[index][0]->instrument()||plugins[index][0]->araActive())){editPlugin({RemovePlugin,{},index,0});focusedSourceTrack=-1;return;}
        finishMidiRecording();bool playing=engine.playing;engine.stop();engine.stopAudition();history();auto&t=channel(index);
        t.zones.clear();t.sample.reset();t.sampler=false;t.chromatic=false;t.oneShot=true;t.rootNote=36;t.slices.clear();t.sampleBpm=0;t.sampleKey.clear();t.sound=-1;t.audioInput=false;t.monitor=false;t.armed=false;t.external=false;
        selectedClip=-1;audioStart=audioSpan=audioSelectA=audioSelectB=0;audioAnalysisText.clear();auditionPitch=previewPitch=-1;focusedSourceTrack=-1;
        changed();publish();if(engine.hostWindow){engine.start(desiredAudio);restartInput();}engine.playing=playing;notify(L"Source removed · notes and patterns kept · Undo to restore");
    }
