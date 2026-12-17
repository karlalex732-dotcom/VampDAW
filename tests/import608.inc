// Include inside App after browser.inc. Run once on a disposable App with a
// borrowed hidden HWND and an existing private root under work/. No event pump
// is needed. The unique test directory and resulting WAVs are kept for review.
void checkImport608(){
    auto require=[](bool pass,const char*reason){if(!pass)throw std::runtime_error(reason);};
    require(window&&!IsWindowVisible(window),"Import check requires a hidden window");
    require(!audioImportWorker.joinable()&&audioImports.empty()&&!audioImportStage.owned&&
            !importFileId&&!recording&&!audioRecording&&undoStack.empty()&&redoStack.empty()&&
            project.tracks.size()==1&&!project.tracks[0].sample&&project.tracks[0].clips.empty(),
            "Import check requires a fresh App");
    require(!root.empty()&&fs::is_directory(root),"Import check needs an existing private root");
    const auto parent=fs::canonical(root);
    const auto run=parent/(L"import-check-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    require(fs::create_directory(run),"Import check must use a new directory");
    auto bindRoot=[](App&target,const fs::path&workspace){
        target.root=target.paths.data=workspace;
        target.stateRoot=target.paths.state=workspace/"state";
        target.recoveryPath=workspace/"projects"/"recovery.pluto";
        target.paths.installed=false;target.introDismissed=true;target.motion=false;
        fs::create_directories(target.stateRoot);
    };
    bindRoot(*this,run);
    const auto assets=run/"projects"/"assets";
    const auto source=run/"stereo-pulse.wav";
    constexpr int rate=48000,frames=48000;
    {
        // A full second with two independent channels and a partial final block.
        std::vector<float>left(frames),right(frames);
        for(int i=0;i<frames;++i){
            left[i]=float(.5*std::sin(6.283185307179586*220*i/rate));
            right[i]=float(.25*std::sin(6.283185307179586*440*i/rate));
        }
        left[frames-1]=.625f;right[frames-1]=-.375f;
        WaveWriter writer(source,rate);writer.write(left.data(),right.data(),frames);writer.finish();
    }
    auto verifyWave=[&](const fs::path&file){
        auto sample=readWav(file);
        require(sample&&sample->rate==rate&&sample->left.size()==frames&&sample->right.size()==frames&&
                std::abs(sample->left.back()-.625f)<.00001f&&std::abs(sample->right.back()+.375f)<.00001f,
                "Stereo source, final partial block or sample rate changed");
    };
    auto waitForStage=[&](App&target){
        require(target.audioImportWorker.joinable(),"Audio import worker did not start");
        const auto start=GetTickCount64();
        while(!target.audioImportDone.load(std::memory_order_acquire)){
            require(GetTickCount64()-start<15000,"Timed out waiting for audio import");
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        if(target.audioImportFailure)std::rethrow_exception(target.audioImportFailure);
        const auto&stage=target.audioImportStage;
        require(stage.owned&&target.importedAudio&&fs::is_regular_file(stage.temporary)&&
                !fs::exists(stage.destination)&&stage.destination.parent_path()==target.root/"projects"/"assets",
                "Worker must stage a private WAV until the UI accepts the result");
    };
    auto verifyAssets=[&](const fs::path&folder,size_t expected){
        size_t count=0;
        if(fs::exists(folder))for(const auto&entry:fs::directory_iterator(folder)){
            require(entry.is_regular_file()&&entry.path().extension()==".wav","Unexpected import directory or partial file");
            ++count;
        }
        require(count==expected,"Unexpected number of published assets");
    };
    auto idle=[&]{
        require(audioImports.empty()&&!audioImportWorker.joinable()&&!audioImportStage.owned&&
                !importedAudio&&!audioImportFailure,"Audio import retained work after completion");
    };
    select(0);importAudioFile(source,true,3.5);waitForStage(*this);
    const auto first=audioImportStage.destination;
    finishAudioImport();idle();verifyAssets(assets,1);verifyWave(first);
    require(project.tracks.size()==1&&project.tracks[0].sample&&project.tracks[0].sample->path==first&&
            project.tracks[0].clips.size()==1&&project.tracks[0].clips[0].beat==3.5&&
            selected==0&&selectedClip==0&&undoStack.size()==1,"Successful import must commit once at the requested beat");

    // Cancel after the worker has finished but before the UI publishes. A full
    // queue of obsolete jobs must not prevent a new generation from entering.
    importAudioFile(source,true,5);waitForStage(*this);
    const auto cancelled=audioImportStage.destination;
    const auto abandoned=audioImportStage.directory;
    for(int i=0;i<32;++i)importAudioFile(source,true,6+i);
    require(audioImports.size()==32,"Could not fill the pending import queue");
    ++importGeneration;
    importAudioFile(source,true,42);
    require(audioImportCancel&&audioImports.size()==1&&audioImports.front().generation==importGeneration&&
            audioImports.front().beat==42,"Current import was rejected or stale jobs survived cancellation");
    finishAudioImport();
    require(!fs::exists(abandoned)&&!fs::exists(cancelled)&&importFileId==3&&
            project.tracks.size()==1&&undoStack.size()==1,"Cancelled worker published an asset or edited the project");
    waitForStage(*this);
    const auto second=audioImportStage.destination;
    finishAudioImport();idle();verifyAssets(assets,2);verifyWave(second);
    require(project.tracks.size()==2&&project.tracks[1].sample&&project.tracks[1].sample->path==second&&
            project.tracks[1].clips.size()==1&&project.tracks[1].clips[0].beat==42&&
            undoStack.size()==2&&importFileId==3,"Only the newest queued job should be imported");

    // No new import enqueued: finishAudioImport itself must discard old work.
    importAudioFile(source,true);importAudioFile(source,true);++importGeneration;
    pruneAudioImports();
    require(audioImports.empty()&&audioImportCancel,"Project change did not request worker cancellation");
    const auto until=GetTickCount64();
    while(!audioImportDone.load(std::memory_order_acquire)){
        require(GetTickCount64()-until<15000,"Cancelled audio import failed to stop");
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    finishAudioImport();idle();verifyAssets(assets,2);
    require(importFileId==4&&undoStack.size()==2&&project.tracks.size()==2,
            "Cancelled pending jobs were started after project change");

    // Exercise the real destructor twice, including a deterministic pending
    // result that owns a temporary file. No worker message is pumped here.
    for(bool staged:{false,true}){
        auto folder=run/(staged?"close-staged":"close-active");
        require(fs::create_directory(folder),"Shutdown check must use a fresh directory");
        {
            auto child=std::make_unique<App>();bindRoot(*child,folder);child->window=window;
            child->importAudioFile(source,true);child->importAudioFile(source,true);
            require(child->audioImports.size()==1&&child->audioImportWorker.joinable(),
                    "Shutdown check needs one active worker and one queued import");
            if(staged)waitForStage(*child);
        }
        verifyAssets(folder/"projects"/"assets",0);
    }
    verifyWave(source);verifyWave(first);verifyWave(second);verifyAssets(assets,2);
}
