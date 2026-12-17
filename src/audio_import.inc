    struct AudioImport {fs::path source;int target=0;bool newTrack=true;double beat=0;uint64_t generation=0;};
    std::deque<AudioImport>audioImports;AudioImport activeAudioImport;std::thread audioImportWorker;
    std::atomic<bool>audioImportDone{false},audioImportCancel{false};
    uint64_t importGeneration=0,importFileId=0;
    std::shared_ptr<Sample>importedAudio;
    std::exception_ptr audioImportFailure;

    // Only the worker touches staging until it is joined. Creating a private
    // directory exclusively avoids truncating a pre-existing file on collision.
    struct AudioImportStage {
        fs::path directory,temporary,destination;
        bool owned=false;
        void open(const fs::path&path){
            destination=path;directory=path;directory+=L".importing";temporary=directory/L"audio.part";
            fs::create_directories(path.parent_path());
            if(!fs::create_directory(directory))throw std::runtime_error("Audio import staging directory already exists");
            owned=true;
        }
        void publish(){
            if(!owned)throw std::runtime_error("Audio import staging file is missing");
            // Do not replace existing audio, even if an old session happens to
            // have generated the same final filename.
#ifdef _WIN32
            if(!MoveFileExW(temporary.c_str(),destination.c_str(),0))
                throw std::runtime_error("Cannot publish imported WAV");
#elif defined(__APPLE__) && defined(RENAME_EXCL)
            if(::renamex_np(temporary.c_str(),destination.c_str(),RENAME_EXCL)!=0)
                throw std::runtime_error("Cannot publish imported WAV");
#else
            fs::create_hard_link(temporary,destination);
#endif
        }
        void discard()noexcept{
            if(!owned)return;
            std::error_code ec;
            fs::remove(temporary,ec);
            fs::remove(directory,ec); // empty private directory only, never recurse
            owned=false;
        }
    } audioImportStage;
    void pruneAudioImports(){
        // importGeneration belongs to the UI thread. A job already running
        // receives cancellation through its own atomic flag instead.
        if(audioImportWorker.joinable()&&activeAudioImport.generation!=importGeneration)
            audioImportCancel.store(true,std::memory_order_release);
        while(!audioImports.empty()&&audioImports.front().generation!=importGeneration)
            audioImports.pop_front();
    }
    void stopAudioImports(){
        audioImportCancel.store(true,std::memory_order_release);
        if(audioImportWorker.joinable())audioImportWorker.join();
        audioImportStage.discard();audioImports.clear();importedAudio.reset();audioImportFailure=nullptr;
    }
    void importAudioFile(const fs::path&path,bool newTrack,double beat=0){
        if(audioRecording){notify(L"Finish the recording before importing audio");return;}finishMidiRecording();
        pruneAudioImports();
        if(audioImports.size()>=32){notify(L"Audio import queue is full; wait for the current files");return;}
        int target=selected==MasterChannel?liveTrack.load():selected;audioImports.push_back({path,target,newTrack,beat,importGeneration});startAudioImport();
    }
    void stageImportedAudio(const fs::path&source,const fs::path&destination){
        if(audioImportCancel.load(std::memory_order_acquire))return;
        auto sample=readAudio(source);
        if(audioImportCancel.load(std::memory_order_acquire))return;
        if(!sample||sample->left.empty()||sample->left.size()!=sample->right.size()||sample->rate<=0)
            throw std::runtime_error("Audio file is empty or invalid");
        audioImportStage.open(destination);
        WaveWriter writer(audioImportStage.temporary,sample->rate);
        for(size_t at=0;at<sample->left.size();at+=MaxBlock){
            if(audioImportCancel.load(std::memory_order_acquire))return;
            writer.write(sample->left.data()+at,sample->right.data()+at,(int)std::min<size_t>(MaxBlock,sample->left.size()-at));
        }
        writer.finish();
        sample->path=destination;importedAudio=std::move(sample);
    }
    void reportAudioImportFailure(std::exception_ptr failure){
        auto message=d(L"Audio import failed",L"Не удалось импортировать аудио");
        try{std::rethrow_exception(failure);}
        catch(const std::exception&e){message+=L" · "+pluto::wide(e.what());}
        catch(...){}
        notify(message);
    }
    void startAudioImport(){
        pruneAudioImports();
        while(!audioImportWorker.joinable()&&!audioImports.empty()){
            activeAudioImport=std::move(audioImports.front());audioImports.pop_front();
            audioImportDone=false;audioImportCancel=false;importedAudio.reset();audioImportFailure=nullptr;
            try{
                auto source=activeAudioImport.source;
                auto destination=root/L"projects/assets"/(L"Audio-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(++importFileId)+L".wav");
                audioImportWorker=std::thread([this,source,destination,hwnd=window]{
                    const auto com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
                    SetThreadPriority(GetCurrentThread(),THREAD_MODE_BACKGROUND_BEGIN);
                    try{stageImportedAudio(source,destination);}
                    catch(...){audioImportFailure=std::current_exception();}
                    SetThreadPriority(GetCurrentThread(),THREAD_MODE_BACKGROUND_END);
                    if(SUCCEEDED(com))CoUninitialize();
                    audioImportDone.store(true,std::memory_order_release);
                    if(hwnd&&!audioImportCancel.load(std::memory_order_acquire))PostMessageW(hwnd,WM_APP+9,0,0);
                });
            }catch(...){reportAudioImportFailure(std::current_exception());continue;}
            notify(d(L"Loading audio · ",L"Загрузка аудио · ")+activeAudioImport.source.filename().wstring());
        }
    }
    void finishAudioImport(){
        pruneAudioImports();
        if(!audioImportWorker.joinable()||!audioImportDone.load(std::memory_order_acquire))return;
        audioImportWorker.join();auto sample=std::move(importedAudio);auto job=std::move(activeAudioImport);
        if(job.generation!=importGeneration||audioImportCancel)
            notify(d(L"Project changed. Audio import cancelled.",L"Проект изменился. Импорт аудио отменён."));
        else if(audioImportFailure)reportAudioImportFailure(audioImportFailure);
        else if(sample)try{
            int target=job.target;bool occupied=target<0||target>=(int)project.tracks.size();if(!occupied){auto&t=project.tracks[target];occupied=t.frozen||t.sample||!t.notes.empty()||!t.clips.empty()||!plugins[target].empty()||t.audioInput;}
            if(occupied){if(project.tracks.size()>=TrackCount)throw std::runtime_error("No empty track available");target=(int)project.tracks.size();}
            auto name=utf8(job.source.stem().wstring());
            double length=std::min(16384.,audioBeatLength(project,job.beat,sample->left.size()/double(sample->rate)));
            std::vector<Clip>clips={{job.beat,length}};
            audioImportStage.publish();
            history();if(target==(int)project.tracks.size())appendTrack(project);auto&t=project.tracks[target];t.zones.clear();t.sample=sample;t.sampler=false;t.chromatic=false;t.slices.clear();t.external=false;t.audioInput=false;t.name=std::move(name);t.notes.clear();t.patterns.clear();t.activePattern=0;
            t.clips=std::move(clips);project.bars=std::max(project.bars,barsForEnd(job.beat+length));select(target);selectedClip=0;audioStart=audioSelectA=audioSelectB=0;audioSpan=sample->left.size()/double(sample->rate);audioAnalysisText.clear();changed();notify(d(L"Audio imported",L"Аудио импортировано"));
        }catch(...){reportAudioImportFailure(std::current_exception());}
        audioImportStage.discard();audioImportFailure=nullptr;
        startAudioImport();
    }
