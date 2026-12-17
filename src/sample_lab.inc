    #include "lab_wave.inc"
    std::pair<double,double> audioRange()const{
        auto sample=editingSample();
        if(!sample||sample->rate<=0)return {0,0};
        size_t first=labSampleFrame(*sample,std::min(audioSelectA,audioSelectB));
        size_t last=labSampleFrame(*sample,std::max(audioSelectA,audioSelectB));
        if(first==last)return {0,sample->left.size()/double(sample->rate)};
        return {double(first)/sample->rate,double(last)/sample->rate};
    }
    #include "lab_view.inc"
    void commitAudio(std::shared_ptr<Sample>sample,bool resetSlices=false){
        if(!sample||selected==MasterChannel||!editingSample())return;auto&t=channel(selected);auto previous=editingSample();double before=previous->left.size()/double(previous->rate),after=sample->left.size()/double(sample->rate);if(sample->left.empty())throw std::runtime_error("Edit would leave an empty sample");
        auto file=root/L"projects/assets"/(L"Edit-"+number(GetTickCount64())+L"-"+number(++sampleGeneration)+L".wav");fs::create_directories(file.parent_path());WaveWriter writer(file,sample->rate);for(size_t i=0;i<sample->left.size();i+=MaxBlock)writer.write(sample->left.data()+i,sample->right.data()+i,(int)std::min<size_t>(MaxBlock,sample->left.size()-i));writer.finish();sample->path=file;history();double ratio=before>0?after/before:1;
        bool independent=!t.sampler&&editingClip()&&editingClip()->audio;int clipIndex=selectedClip<0?0:selectedClip;if(!independent)t.sample=sample;
        if(!t.sampler)for(int i=0;i<(int)t.clips.size();i++){auto&c=t.clips[i];if(independent?i!=clipIndex:c.audio!=nullptr)continue;if(independent)c.audio=sample;c.warp=false;c.warpPoints.clear();c.warpAudio.reset();c.warpReference.reset();c.offset=resetSlices?0:clamp(c.offset*ratio,0,std::max(0.,after-.001));c.length=std::max(.001,std::min(c.length*ratio,audioBeatLength(project,c.beat,after-c.offset)));project.bars=std::max(project.bars,barsForEnd(c.beat+c.length));}
        if(resetSlices)t.slices=t.sampler?sliceSample(*sample,1):std::vector<Slice>{};else for(auto&slice:t.slices){slice.start*=ratio;slice.end*=ratio;}if(t.sampleBpm>0)t.sampleBpm/=ratio;audioSelectA=audioSelectB=audioStart=0;audioSpan=after;audioAnalysisText.clear();changed();
    }
    void audioEditCommand(int command){if(frozenSource())return;if(selected==MasterChannel||!editingSample()||sampleBusy)return;auto source=editingSample();auto range=audioRange();size_t first=labSampleFrame(*source,range.first),last=labSampleFrame(*source,range.second);if((command==12||command==13)&&audioSelectA==audioSelectB)first=labSampleFrame(*source,audioSelectA);try{if(command==20){audioSelectA=0;audioSelectB=source->left.size()/double(source->rate);InvalidateRect(window,nullptr,FALSE);return;}if(command==10||command==11){audioClipboard=extractSample(*source,first,last);if(command==10)commitAudio(editSample(*source,SampleEdit::Delete,first,last),true);return;}if(command==12||command==13){if(audioClipboard)commitAudio(pasteSample(*source,*audioClipboard,first,command==13),true);return;}if(command==21){audioSelectA=audioSelectB=0;InvalidateRect(window,nullptr,FALSE);return;}if(command>=1&&command<=9){SampleEdit action=command==1?SampleEdit::Trim:command==2?SampleEdit::Delete:command==3?SampleEdit::Silence:command==4?SampleEdit::Reverse:command==5?SampleEdit::Normalize:command==6?SampleEdit::FadeIn:command==7?SampleEdit::FadeOut:command==8?SampleEdit::RemoveDC:SampleEdit::Gain;double value=command==5?.98:1;if(command==9){auto text=TextPrompt::show(window,L"Усиление выделения, dB",L"0");if(!text)return;value=std::pow(10.,clamp(std::stod(*text),-60,24)/20.);}commitAudio(editSample(*source,action,first,last,value),command==1||command==2);}}catch(const std::exception&e){error(e.what());}}
    void audioToolsMenu(){HMENU menu=CreatePopupMenu();const wchar_t*names[]={L"Обрезать до выделения / Ctrl+Delete",L"Удалить / Delete",L"Заменить тишиной / Shift+Delete",L"Reverse",L"Normalize — −0.2 dB",L"Fade in",L"Fade out",L"Remove DC",L"Gain…",L"Вырезать / Ctrl+X",L"Копировать / Ctrl+C",L"Вставить / Ctrl+V",L"Вставить с заменой / Alt+V"};for(int i=0;i<13;i++)AppendMenuW(menu,MF_STRING,i+1,names[i]);AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,30,L"Свойства клипа: trim / length / gain / fades…");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==30){if(editingClip())audioParameter(0);}else if(id>0)audioEditCommand(id);}
    void sliceMenu(){if(frozenSource())return;if(selected==MasterChannel||!editingSample()){importWav();return;}HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,100,L"Auto / transients — до 32 срезов");for(int count:{4,8,16,32})AppendMenuW(menu,MF_STRING,count,(L"Grid / "+number(count)+L" равных срезов").c_str());AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,101,channel(selected).sampler?L"Режим аудиоклипа":L"Включить MIDI Sampler");AppendMenuW(menu,MF_STRING,102,channel(selected).oneShot?L"One-shot → Gate":L"Gate → One-shot");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(!id)return;auto&t=channel(selected);history();if(id<=32||id==100){t.slices=sliceSample(*editingSample(),id==100?32:id,id==100);t.chromatic=false;t.rootNote=36;activePad=0;}else if(id==101){auto source=editingSample();t.sampler=!t.sampler;if(t.sampler){t.audioInput=false;t.armed=false;t.monitor=false;t.sample=source;}if(t.sampler){if(t.slices.empty())t.slices=sliceSample(*editingSample(),16);t.notes.clear();t.patterns.clear();t.activePattern=0;t.clips.clear();}}else if(id==102)t.oneShot=!t.oneShot;changed();}
    void playPad(int index){if(selected==MasterChannel)return;auto&t=channel(selected);if(!editingSample()||index<0||index>=(int)t.slices.size())return;activePad=index;auto&s=t.slices[index];audioSelectA=s.start;audioSelectB=s.end;if(t.sampler&&!t.chromatic&&t.rootNote+index<=127){auditionPitch=t.rootNote+index;auditionTrack=selected;midi(0x90|(auditionPitch<<8)|(110<<16));}else previewSound(editingSample(),s.start,s.end);InvalidateRect(window,nullptr,FALSE);}
    void padMenu(int pad){if(frozenSource())return;if(selected==MasterChannel||pad>=(int)channel(selected).slices.size())return;activePad=pad;HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Границы = выделение");AppendMenuW(menu,MF_STRING,2,L"Pitch, полутона…");AppendMenuW(menu,MF_STRING,3,L"Gain, dB…");AppendMenuW(menu,MF_STRING,4,L"Reverse / вперёд");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(!id)return;auto&slice=channel(selected).slices[pad];if(id==1){auto range=audioRange();history();slice.start=range.first;slice.end=range.second;}else if(id==4){history();slice.reverse=!slice.reverse;}else{auto text=TextPrompt::show(window,id==2?L"Pitch среза, полутона":L"Gain среза, dB",number(id==2?slice.semitones:20*std::log10(std::max(.0001f,slice.gain)),2));if(!text)return;try{double value=std::stod(*text);history();if(id==2)slice.semitones=(float)clamp(value,-48,48);else slice.gain=(float)std::pow(10.,clamp(value,-60,12)/20);}catch(...){return;}}changed();}
    void sampleToPattern(){if(frozenSource())return;if(selected==MasterChannel||!editingSample())return;auto&t=channel(selected);if(t.slices.empty()){history();t.slices=sliceSample(*editingSample(),16);}else history();auto source=editingSample();t.sample=source;t.audioInput=false;t.armed=false;t.monitor=false;t.zones.clear();t.sampler=true;t.chromatic=false;t.rootNote=std::clamp(t.rootNote,0,128-int(t.slices.size()));t.notes.clear();t.patterns.clear();t.activePattern=0;t.patternLength=4;for(size_t i=0;i<t.slices.size();i++){double beat=t.slices[i].start*project.bpm/60.;if(beat>=256)break;t.notes.push_back({beat,std::max(.01,(t.slices[i].end-t.slices[i].start)*project.bpm/60.),t.rootNote+(int)i,.9f});t.patternLength=std::min(256.,std::max(4.,std::ceil((beat+t.notes.back().length)/4)*4));}t.clips={{0,t.patternLength}};project.bars=std::max(project.bars,barsForEnd(t.patternLength));mode=1;octave=t.rootNote;pianoStart=0;pianoSpan=std::min(16.,t.patternLength);changed();}
    void analyzeAudio(){
        auto source=editingSample();if(!source||sampleBusy)return;
        auto&t=channel(selected);auto result=analyzeSample(*source);
        if(!t.frozen&&(t.sampleBpm!=result.bpm||t.sampleKey!=result.key)){
            history();t.sampleBpm=result.bpm;t.sampleKey=result.key;changed();
        }
        auto summary=d(L"Tempo confidence  ",L"Уверенность в темпе  ")+number(result.tempoConfidence*100)+L"%";
        summary+=d(L"     ·     Key confidence  ",L"     ·     Уверенность в тональности  ")+number(result.keyConfidence*100)+L"%";
        audioAnalysisText=utf8(summary);InvalidateRect(window,nullptr,FALSE);
    }
    // Clip indices are valid only within a project generation and revision. Also
    // check the live trim/position, since a drag can still be in progress.
    struct LabEditTarget {
        uint64_t generation=0,revision=0;
        size_t clipCount=0;
        bool sampler=false,independent=false,audioInput=false,warp=false;
        double beat=0,length=0,offset=0,fadeIn=0,fadeOut=0;
        float gain=1;
        std::string trackName,araId;
    } labEditTarget;
    std::exception_ptr labWorkerFailure;
    bool labTargetUnchanged()const{
        const auto& saved=labEditTarget;
        if(importGeneration!=saved.generation||projectRevision!=saved.revision||
           sampleTarget<0||sampleTarget>=(int)project.tracks.size())return false;
        const auto&t=channel(sampleTarget);
        if(t.frozen||t.sampler!=saved.sampler||t.clips.size()!=saved.clipCount||
           t.name!=saved.trackName||t.audioInput!=saved.audioInput||sampleWorkSource->missing)return false;
        if(sampleTargetClip<0)return !saved.independent&&t.sample==sampleWorkSource;
        if(sampleTargetClip>=(int)t.clips.size())return false;
        const auto&clip=t.clips[sampleTargetClip];
        return clip.araId==saved.araId&&clip.beat==saved.beat&&clip.length==saved.length&&
               clip.offset==saved.offset&&bool(clip.audio)==saved.independent&&clip.warp==saved.warp&&
               clip.fadeIn==saved.fadeIn&&clip.fadeOut==saved.fadeOut&&clip.gain==saved.gain&&
               (clip.audio?clip.audio:t.sample)==sampleWorkSource;
    }
    void resetLabWork(){
        sampleBusy=0;sampleDone=false;sampleResult.reset();sampleWorkSource.reset();
        sampleTarget=sampleTargetClip=-1;sampleError.clear();labWorkerFailure=nullptr;labEditTarget={};
    }
    void labWorkFailed(std::exception_ptr failure,bool startup){
        auto message=startup?d(L"Could not start audio processing",L"Не удалось начать обработку аудио")
                            :d(L"Audio processing failed",L"Ошибка обработки аудио");
        try{if(failure)std::rethrow_exception(failure);}
        catch(const std::exception&e){message+=L" · "+pluto::wide(e.what());}
        catch(...){}
        notify(message);
    }
    using LabOperation=std::function<std::shared_ptr<Sample>(const Sample&)>;
    template<class Launch> void launchSampleWork(LabOperation operation,Launch launch){
        if(sampleBusy||selected<0||selected>=(int)project.tracks.size()||frozenSource())return;
        auto source=editingSample();if(!source)return;
        if(sampleWorker.joinable())sampleWorker.join();
        resetLabWork();
        try{
            const auto&t=channel(selected);
            sampleTarget=selected;sampleWorkSource=source;
            labEditTarget.generation=importGeneration;labEditTarget.revision=projectRevision;
            labEditTarget.clipCount=t.clips.size();labEditTarget.sampler=t.sampler;
            labEditTarget.trackName=t.name;labEditTarget.audioInput=t.audioInput;
            if(!t.sampler&&!t.clips.empty()){
                sampleTargetClip=std::clamp(selectedClip,0,int(t.clips.size())-1);
                const auto&clip=t.clips[sampleTargetClip];
                labEditTarget.independent=bool(clip.audio);labEditTarget.araId=clip.araId;
                labEditTarget.beat=clip.beat;labEditTarget.length=clip.length;labEditTarget.offset=clip.offset;
                labEditTarget.fadeIn=clip.fadeIn;labEditTarget.fadeOut=clip.fadeOut;
                labEditTarget.warp=clip.warp;labEditTarget.gain=clip.gain;
            }
            sampleWorker=launch([this,source,operation=std::move(operation)]{
                try{sampleResult=operation(*source);}
                catch(...){labWorkerFailure=std::current_exception();}
                sampleDone.store(true,std::memory_order_release);
            });
            sampleBusy=1;
        }catch(...){resetLabWork();labWorkFailed(std::current_exception(),true);return;}
        notify(d(L"Processing audio in the background",L"Обработка аудио в фоне"));
    }
    void startSampleWork(LabOperation operation){
        launchSampleWork(std::move(operation),[](auto job){return std::thread(std::move(job));});
    }
    void finishSampleWork(){
        if(!sampleBusy||!sampleDone.load(std::memory_order_acquire))return;
        if(sampleWorker.joinable())sampleWorker.join();
        if(labWorkerFailure||!sampleResult||sampleResult->left.empty()||
           sampleResult->left.size()!=sampleResult->right.size()||sampleResult->rate<=0){
            auto failure=labWorkerFailure;resetLabWork();labWorkFailed(failure,false);return;
        }
        if(!labTargetUnchanged()){
            resetLabWork();
            notify(d(L"Project changed during processing. Audio left unchanged.",
                     L"Проект изменился во время обработки. Аудио оставлено без изменений."));
            return;
        }
        const int oldTrack=selected,oldClip=selectedClip;
        const bool sameView=oldTrack==sampleTarget&&(labEditTarget.sampler||sampleTargetClip<0||
                                                    std::max(0,oldClip)==sampleTargetClip);
        const double start=audioStart,span=audioSpan,a=audioSelectA,b=audioSelectB;
        std::string analysis;
        if(!sameView)analysis.swap(audioAnalysisText);
        selected=sampleTarget;selectedClip=sampleTargetClip;
        std::exception_ptr failure;
        try{commitAudio(sampleResult,false);}catch(...){failure=std::current_exception();}
        selected=oldTrack;selectedClip=oldClip;
        if(!sameView){
            audioStart=start;audioSpan=span;audioSelectA=a;audioSelectB=b;
            analysis.swap(audioAnalysisText);
        }
        resetLabWork();
        if(failure){labWorkFailed(failure,false);return;}
        notify(d(L"Audio processed. Ctrl+Z to undo.",L"Аудио обработано. Ctrl+Z — отменить."));
    }
    void processAudioPitch(){
        auto text=TextPrompt::show(window,d(L"Pitch in semitones, keep duration (−24 to +24)",
                                         L"Высота без изменения длины, полутона (от −24 до +24)"),L"0");
        if(!text)return;
        double semitones=0;
        try{
            std::replace(text->begin(),text->end(),L',',L'.');
            size_t end=0;
            semitones=std::stod(*text,&end);
            if(!std::isfinite(semitones)||text->find_first_not_of(L" \t",end)!=std::wstring::npos)
                throw std::invalid_argument("pitch");
        }catch(const std::exception&){
            notify(d(L"Enter a pitch between −24 and +24 semitones",L"Укажи высоту от −24 до +24 полутонов"));
            return;
        }
        semitones=clamp(semitones,-24,24);
        startSampleWork([semitones](const Sample&s){return pitchSample(s,semitones);});
    }
    void processAudioStretch(){if(selected==MasterChannel||!editingSample())return;HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Длительность в % без изменения высоты…");AppendMenuW(menu,MF_STRING,2,L"Подогнать к темпу проекта (после Analyze)");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);double ratio=1;if(id==1){auto text=TextPrompt::show(window,L"Длительность, % (25…400)",L"100");if(!text)return;try{ratio=clamp(std::stod(*text)/100,.25,4);}catch(...){return;}}else if(id==2){if(channel(selected).sampleBpm<=0){notify(L"Сначала выполни Analyze или укажи темп");return;}ratio=clamp(channel(selected).sampleBpm/project.bpm,.25,4);}else return;startSampleWork([ratio](const Sample&s){return stretchSample(s,ratio);});}
    void exportSample(){if(selected==MasterChannel||!editingSample())return;auto path=fileDialog(true,L"WAV 24 bit (*.wav)\0*.wav\0\0",L"wav",root/L"renders"/L"Sample.wav");if(path.empty())return;try{auto range=audioRange();auto&s=*editingSample();size_t first=labSampleFrame(s,range.first),last=labSampleFrame(s,range.second);WaveWriter writer(path,s.rate);for(size_t i=first;i<last;i+=MaxBlock)writer.write(s.left.data()+i,s.right.data()+i,(int)std::min<size_t>(MaxBlock,last-i));writer.finish();notify(L"Выделение сохранено в WAV 24 bit");}catch(const std::exception&e){error(e.what());}}
