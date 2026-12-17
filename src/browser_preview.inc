    // At most one decode in flight and one pending choice. Never run the
    // decoder on the UI or audio thread, even when holding an arrow key.
    struct BrowserPreviewJob{
        std::thread worker;
        std::atomic<bool> done{false};
        fs::path path,pending;
        std::shared_ptr<Sample> sample;
        std::array<float,256> shape{};
        std::string error;
        uint64_t generation=0,task=0;
        ~BrowserPreviewJob(){if(worker.joinable())worker.join();}
        void decode(){
            CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            try{
                sample=readAudio(path);
                if(!sample||sample->left.empty()||sample->rate<=0)throw std::runtime_error("Empty audio");
                float peak=0;
                for(size_t i=0;i<shape.size();++i){
                    const size_t n=sample->left.size(),first=i*n/shape.size();
                    auto range=waveformFrames(*sample,first,std::max(first+1,(i+1)*n/shape.size()));
                    shape[i]=std::max(std::abs(range.low),std::abs(range.high));
                    peak=std::max(peak,shape[i]);
                }
                if(peak>0)for(auto&v:shape)v/=peak;
            }catch(const std::exception&e){error=e.what();sample.reset();}
            catch(...){error="Cannot decode audio";sample.reset();}
            CoUninitialize();done.store(true,std::memory_order_release);
        }
    } browserJob;
    std::shared_ptr<Sample> browserSound;
    std::array<float,256> browserShape{};
    bool browserPlaying=false;
    float browserPreviewFraction=0;
    bool browserRowValid()const{return browserSelected>=0&&browserSelected<int(browserEntries.size());}
    bool browserHasSound()const{
        return browserTab==0&&browserRowValid()&&!browserEntries[browserSelected].folder
            &&browserSound&&browserEntries[browserSelected].path==browserSound->path;
    }
    void clearBrowserTask(){
        if(!browserJob.task)return;
        loadingTasks.erase(std::remove_if(loadingTasks.begin(),loadingTasks.end(),
            [&](const auto&t){return t.id==browserJob.task;}),loadingTasks.end());
        browserJob.task=0;
    }
    void cancelBrowserPreview(){
        browserJob.pending.clear();clearBrowserTask();
        if(browserPlaying)engine.stopAudition();
        browserPlaying=false;
    }
    void startBrowserDecode(){
        auto&job=browserJob;
        if(job.worker.joinable()||job.pending.empty())return;
        job.path=job.pending;job.done=false;job.error.clear();job.sample.reset();
        try{job.worker=std::thread([state=&job]{state->decode();});}
        catch(const std::exception&e){cancelBrowserPreview();notify(pluto::wide(e.what()));}
    }
    void playBrowserSound(float fraction=0){
        if(!browserHasSound())return;
        browserPreviewFraction=std::clamp(fraction,0.f,.9999f);
        double duration=browserSound->left.size()/double(browserSound->rate);
        previewSound(browserSound,browserPreviewFraction*duration);
        browserPlaying=engine.auditioning();
        InvalidateRect(window,nullptr,FALSE);
    }
    void requestBrowserPreview(bool toggle=false){
        if(browserTab!=0||!browserRowValid()||browserEntries[browserSelected].folder)return;
        const auto&path=browserEntries[browserSelected].path;
        bool stop=toggle&&((browserPlaying&&engine.auditioning())||browserJob.pending==path);
        cancelBrowserPreview();
        if(stop)return;
        if(browserHasSound()){playBrowserSound();return;}
        browserSound.reset();browserJob.pending=path;browserJob.generation=importGeneration;
        browserJob.task=++loadingId;
        loadingTasks.push_back({browserJob.task,d(L"Loading preview",L"Загрузка звука"),path.filename().wstring(),-1});
        startBrowserDecode();
    }
    void finishBrowserPreview(){
        if(browserPlaying&&!engine.auditioning()){browserPlaying=false;InvalidateRect(window,nullptr,FALSE);}
        auto&job=browserJob;
        if(!job.worker.joinable()||!job.done.load(std::memory_order_acquire))return;
        job.worker.join();
        auto sample=std::move(job.sample);
        if(job.pending.empty()||browserTab!=0||!browserRowValid()||!leftPanelVisible||!browserVisible||
            browserEntries[browserSelected].path!=job.pending||job.generation!=importGeneration){
            job.pending.clear();clearBrowserTask();return;
        }
        if(job.pending!=job.path){startBrowserDecode();return;}
        job.pending.clear();clearBrowserTask();
        if(!sample){notify(d(L"Preview failed · ",L"Ошибка прослушивания · ")+pluto::wide(job.error));return;}
        browserSound=std::move(sample);browserShape=job.shape;
        try{playBrowserSound();}catch(const std::exception&e){notify(pluto::wide(e.what()));}
    }
    void browserWaveform(Painter&p,Rect r){
        p.fill(r,bg,6);
        const auto&sample=*browserSound;
        double seconds=sample.left.size()/double(sample.rate);
        std::wstring time=number(seconds,seconds<10?2:1)+d(L" s",L" с");
        p.text(time,{r.x+6,r.y+1,r.w*.45f,16},10,textColor,false,0,false);
        auto rate=number(sample.rate/1000.,sample.rate%1000?1:0)+d(L" kHz",L" кГц");
        p.text(rate,{r.x+r.w*.45f,r.y+1,r.w*.55f-6,16},10,muted,false,2,false);
        const int bars=std::clamp(int((r.w-12)/2.5f),12,256);
        const float dx=(r.w-12)/bars,mid=r.y+31;
        for(int i=0;i<bars;i++){
            float peak=0;
            for(int j=i*256/bars;j<(i+1)*256/bars;j++)peak=std::max(peak,browserShape[j]);
            float x=r.x+6+dx*(i+.5f),h=std::max(.65f,peak*11.5f);
            p.line(x,mid-h,x,mid+h,i<float(bars)*browserPreviewFraction?muted:crimson,1.5f);
        }
        float seek=r.x+6+(r.w-12)*browserPreviewFraction;
        p.line(seek,r.y+18,seek,r.y+44,textColor,1.3f);
        addHit(BrowserPreview,{r.x+6,r.y+17,r.w-12,r.h-17},1);
    }
