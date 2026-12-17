    // Step hits carry an absolute 16th-note address, independent of scrolling.
    // Nearest-cell display preserves human timing instead of quantizing the source.
    static int sequenceAddress(double beat){
        if(!std::isfinite(beat)||beat<0||beat>=256)return -1;
        const int base=int(beat/4)*16;
        return std::min(base+15,int(std::floor(beat*4+.5)));
    }
    static bool sequenceMidi(const Track&t){
        return !t.audioInput&&!t.bus&&!(t.sample&&!t.sampler)&&t.pluginSourceTrack<0;
    }
    bool sequenceEditable(int track,int step){
        if(track<0||track>=int(project.tracks.size())||step<0||step>=1024||frozenSource(track))return false;
        if(!sequenceMidi(channel(track))){
            notify(d(L"Choose a MIDI instrument or a sampler track.",L"Выбери дорожку с MIDI-инструментом или сэмплером."));
            return false;
        }
        return true;
    }
    static int sequencePitch(const Track&t,int index){
        return t.sampler?t.rootNote:index==2?36:index==3?38:index==4?42:60;
    }
    // With stacked notes target the most audible one. Keep the others intact.
    static int sequenceVoice(const std::vector<Note>&notes,int step){
        int best=-1;
        for(int i=0;i<int(notes.size());i++)if(sequenceAddress(notes[i].beat)==step){
            if(best<0||(notes[best].muted!=notes[i].muted?!notes[i].muted:notes[i].velocity>=notes[best].velocity))best=i;
        }
        return best;
    }
    bool sequenceLimit(size_t count){
        if(count<=100000)return true;
        notify(d(L"A pattern can contain up to 100,000 notes.",L"В паттерне может быть до 100 000 нот."));
        return false;
    }
    void sequenceChanged(int index,int lastBar=-1){
        auto&t=channel(index);
        if(lastBar>=0){
            extendPattern(project,index,t.activePattern,(lastBar+1)*4.);
            if(t.clips.empty()){
                t.clips.push_back({0,editLength(t),t.activePattern});
                project.bars=std::max(project.bars,barsForEnd(editLength(t)));
            }
        }
        if(index==selected){noteSelection.clear();selectedNote=-1;}
        changed();
    }
    void toggleSequenceStep(Hit h){
        const int step=h.extra-100;
        if(!sequenceEditable(h.index,step))return;
        auto&t=channel(h.index);auto&notes=editNotes(t);
        const int i=sequenceVoice(notes,step);
        if(i<0&&!sequenceLimit(notes.size()+1))return;
        history();
        if(i<0)notes.push_back({step*.25,.2,sequencePitch(t,h.index),.75f});
        else if(notes[i].muted)notes[i].muted=false;
        else notes.erase(notes.begin()+i);
        sequenceChanged(h.index,i<0?step/16:-1);
    }
    enum SequenceAction {SeqClear=16,SeqVoice=100,SeqLeft,SeqRight,SeqDuplicate,SeqRepeat,SeqCrescendo,SeqFade};
    void sequenceBarAction(int index,int step,int command,int pitch=-1,float velocity=.75f){
        if(!sequenceEditable(index,step))return;
        auto&t=channel(index);auto&notes=editNotes(t);
        const int bar=step/16,first=bar*16;
        const double start=bar*4.;
        auto inBar=[&](const Note&n){return n.beat>=start&&n.beat<start+4;};
        if(pitch<0)pitch=sequencePitch(t,index);
        if(command==SeqVoice){
            const int i=sequenceVoice(notes,step);
            if(i<0&&!sequenceLimit(notes.size()+1))return;
            if(i>=0&&notes[i].pitch==pitch&&std::abs(notes[i].velocity-velocity)<1e-6f)return;
            history();
            if(i>=0){notes[i].pitch=pitch;notes[i].velocity=velocity;}
            else notes.push_back({step*.25,.2,pitch,velocity});
            sequenceChanged(index,i<0?bar:-1);return;
        }
        const size_t count=std::count_if(notes.begin(),notes.end(),inBar);
        if(command==SeqDuplicate||command==SeqRepeat){
            const int last=command==SeqDuplicate?bar+1:sequencerPage+sequencerBars-1;
            if(!count||last<=bar||last>=64)return;
            auto replace=[&](const Note&n){return n.beat>=start+4&&n.beat<(last+1)*4.;};
            const size_t removed=std::count_if(notes.begin(),notes.end(),replace);
            const size_t size=notes.size()-removed+count*(last-bar);
            if(!sequenceLimit(size))return;
            std::vector<Note> next;next.reserve(size);
            for(const auto&n:notes)if(!replace(n))next.push_back(n);
            for(int k=1;k<=last-bar;k++)for(const auto&n:notes)if(inBar(n)){
                next.push_back(n);next.back().beat+=4.*k;
            }
            history();notes.swap(next);sequenceChanged(index,last);return;
        }
        if(command==SeqLeft||command==SeqRight){
            if(!count)return;
            history();
            for(auto&n:notes)if(inBar(n)){
                n.beat+=command==SeqLeft?-.25:.25;
                if(n.beat<start)n.beat+=4;
                if(n.beat>=start+4)n.beat-=4;
            }
            sequenceChanged(index,bar);return;
        }
        if(command==SeqCrescendo||command==SeqFade){
            double lo=start+4,hi=start;
            for(const auto&n:notes)if(inBar(n)&&!n.muted){lo=std::min(lo,n.beat);hi=std::max(hi,n.beat);}
            if(hi<=lo)return;
            history();
            for(auto&n:notes)if(inBar(n)&&!n.muted){
                float at=float((n.beat-lo)/(hi-lo));n.velocity=.25f+.75f*(command==SeqFade?1-at:at);
            }
            sequenceChanged(index);return;
        }
        if(command!=SeqClear&&command!=1&&command!=2&&command!=4&&command!=8)return;
        if(command==SeqClear?!count:!sequenceLimit(notes.size()-count+16/command))return;
        history();
        notes.erase(std::remove_if(notes.begin(),notes.end(),inBar),notes.end());
        if(command!=SeqClear)for(int s=0;s<16;s+=command)notes.push_back({(first+s)*.25,.2,pitch,velocity});
        sequenceChanged(index,command==SeqClear?-1:bar);
    }
    void stepContext(Hit h){
        int step=h.extra-100,bar=step/16;
        if(!sequenceEditable(h.index,step))return;
        select(h.index);
        auto&t=channel(h.index);auto&notes=editNotes(t);
        const int i=sequenceVoice(notes,step);
        int pitch=i>=0?notes[i].pitch:sequencePitch(t,h.index);
        float velocity=i>=0?notes[i].velocity:.75f;
        HMENU menu=CreatePopupMenu();
        auto add=[&](int cmd,std::wstring title){AppendMenuW(menu,MF_STRING,cmd,title.c_str());};
        auto separator=[&]{AppendMenuW(menu,MF_SEPARATOR,0,nullptr);};
        add(SeqVoice,d(L"Pitch and velocity",L"Нота и сила удара"));
        separator();
        const auto label=d(L"Bar ",L"Такт ")+number(bar+1)+L"   ·   ";
        add(SeqLeft,label+d(L"Rotate left one step",L"На шаг влево"));
        add(SeqRight,label+d(L"Rotate right one step",L"На шаг вправо"));
        if(bar<63)add(SeqDuplicate,d(L"Copy over bar ",L"Заменить содержимое такта ")+number(bar+2));
        if(bar+2<sequencerPage+sequencerBars)add(SeqRepeat,d(L"Repeat over bars ",L"Заменить повтором такты ")+number(bar+2)+L"–"+number(sequencerPage+sequencerBars));
        separator();
        add(SeqCrescendo,label+d(L"Velocity  25% → 100%",L"Сила удара  25% → 100%"));
        add(SeqFade,label+d(L"Velocity  100% → 25%",L"Сила удара  100% → 25%"));
        separator();
        for(int every:{1,2,4,8})add(every,label+d(L"Fill  1/",L"Заполнить  1/")+number(16/every));
        separator();add(SeqClear,d(L"Clear bar ",L"Очистить такт ")+number(bar+1));
        POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);
        DestroyMenu(menu);if(!id)return;
        if(id==SeqVoice){
            auto input=TextPrompt::show(window,d(L"MIDI note 0–127, velocity 1–100",L"MIDI-нота 0–127, сила удара 1–100"),number(pitch)+L", "+number(velocity*100));
            if(!input)return;
            auto text=utf8(*input);std::replace(text.begin(),text.end(),',',' ');
            std::istringstream read(text);double v=0;std::string extra;
            if(!(read>>pitch>>v)||read>>extra||pitch<0||pitch>127||!std::isfinite(v)||v<1||v>100){
                notify(d(L"Enter note and velocity, e.g. 36, 90",L"Укажи ноту и силу удара, например 36, 90"));return;
            }
            velocity=float(v*.01);
        }
        sequenceBarAction(h.index,step,id,pitch,velocity);
    }
    // Velocity strokes affect existing hits only. Interpolate skipped columns
    // and capture history lazily so an empty stroke doesn't discard redo.
    bool sequenceStrokeSaved=false;
    int strokePrevStep=0,strokePage=0,strokePattern=0;
    float strokePrevVelocity=0;
    uint64_t strokeGeneration=0;
    void strokeSteps(int index,int from,int to,float a,float b){
        bool edited=false;
        for(auto&n:editNotes(channel(index))){
            const int step=sequenceAddress(n.beat);
            if(n.muted||step<std::min(from,to)||step>std::max(from,to))continue;
            const float v=from==to?b:a+(b-a)*float(step-from)/float(to-from);
            if(std::abs(n.velocity-v)<1e-6f)continue;
            if(!sequenceStrokeSaved){history();sequenceStrokeSaved=true;}
            n.velocity=v;edited=true;
        }
        if(edited)changed();
    }
    void dragStepVelocity(float x,float y){
        if(drag.index<0||drag.index>=int(project.tracks.size())||strokeGeneration!=importGeneration||
           sequencerPage!=strokePage||channel(drag.index).activePattern!=strokePattern||channel(drag.index).frozen)return;
        const auto g=sequencerGrid();
        const int step=strokePage*16+int(clamp(std::floor(sequencerStepStart+(clamp(x,g.x,g.x+g.w-.01)-g.x)/sequencerStepWidth()),0,sequencerSteps()-1));
        const float velocity=float(clamp(1-(y-drag.rect.y-1)/std::max(1.f,drag.rect.h-2),.01,1));
        strokeSteps(drag.index,strokePrevStep,step,strokePrevVelocity,velocity);
        strokePrevStep=step;strokePrevVelocity=velocity;
    }
    void beginStepVelocity(Hit h,float x,float y){
        if(!sequenceEditable(h.index,h.extra-100))return;
        drag={None,h.rect,h.index,96};editGesture=true;strokePrevStep=h.extra-100;
        strokeGeneration=importGeneration;strokePattern=channel(h.index).activePattern;
        strokePage=sequencerPage;sequenceStrokeSaved=false;
        SetCapture(window);dragStepVelocity(x,y);
    }
    void dragSequenceMap(float x){
        if(drag.rect.w<=0)return;
        const int bar=int(clamp(std::floor(64*(x-drag.rect.x)/drag.rect.w),0,63));
        sequencerPage=std::clamp(bar-dragIndex,0,64-sequencerBars);
        sequencerStepStart=0;InvalidateRect(window,nullptr,FALSE);
    }
    void beginSequenceMap(Hit h,float x){
        drag=h;drag.extra=97;
        int offset=int(clamp(std::floor(64*(x-h.rect.x)/h.rect.w),0,63))-sequencerPage;
        dragIndex=offset>=0&&offset<sequencerBars?offset:(sequencerBars-1)/2;
        editGesture=true;SetCapture(window);dragSequenceMap(x);
    }
