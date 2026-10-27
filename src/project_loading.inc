    std::thread projectLoadWorker;std::atomic<bool>projectLoadDone{false};bool projectLoadBusy=false;
    fs::path projectLoadPath;std::unique_ptr<Project>projectLoadResult;std::string projectLoadError;uint64_t projectRevision=0,projectLoadRevision=0;
    void beginProjectLoad(const fs::path&path){
        if(projectLoadBusy){notify(L"A project is already loading");return;}
        if(projectLoadWorker.joinable())projectLoadWorker.join();projectLoadPath=path;projectLoadResult.reset();projectLoadError.clear();projectLoadDone=false;projectLoadRevision=projectRevision;projectLoadBusy=true;
        projectLoadWorker=std::thread([this,path]{CoInitializeEx(nullptr,COINIT_MULTITHREADED);SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);try{projectLoadResult=std::make_unique<Project>(loadProject(path));}catch(const std::exception&e){projectLoadError=e.what();}CoUninitialize();projectLoadDone.store(true,std::memory_order_release);PostMessageW(window,WM_APP+36,0,0);});
        notify(L"Loading project in background: "+path.filename().wstring());
    }
    void finishProjectLoad(){
        if(!projectLoadBusy||!projectLoadDone.load(std::memory_order_acquire))return;projectLoadWorker.join();projectLoadBusy=false;
        auto loaded=std::move(projectLoadResult);if(!projectLoadError.empty()){error(projectLoadError);return;}if(!loaded)return;
        try{LoadingOperation loading(*this,L"Opening project",projectLoadPath.filename().wstring());compile(*loaded);collectPluginEdits();if(projectRevision!=projectLoadRevision||pluginEditsPending)if(!ensureSaved())return;
            ++importGeneration;finishMidiRecording();finishAudioRecording();engine.stop();engine.beat=0;patternPreview=false;project=std::move(*loaded);dirtyPluginStates.clear();pluginEditsPending=false;uiClockDirty=true;playlistRowOffset=projectTreeScroll=0;mixerPeakHold.fill(0);projectTreeFolder=-1;projectPath=projectLoadPath;
            syncPlugins();modified=false;undoStack.clear();redoStack.clear();select(0);notify(L"Opened "+projectPath.filename().wstring());notifyProjectAudio();
        }catch(const std::exception&e){error(e.what());}
    }
