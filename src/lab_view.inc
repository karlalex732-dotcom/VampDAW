    enum LabAction { LabBrowse=1,LabSnap,LabFocus,LabReset,LabClear };
    ButtonHelp labControlHelp(int action)const{
        switch(action){
        case LabBrowse:return {d(L"Import audio",L"Импорт аудио"),d(L"Open a WAV, MP3 or FLAC file.",L"Открыть файл WAV, MP3 или FLAC."),L""};
        case LabSnap:return {d(L"Snap to zero crossings",L"Привязка к нулю"),d(L"Snap selection edges and slices to nearby zero crossings in stereo.",L"Привязка краёв выделения и срезов к переходам сигнала через ноль."),L""};
        case LabFocus:return {d(L"Zoom to selection",L"Приблизить выделение"),d(L"Fit both selection handles in the editor.",L"Показать обе границы выделения в редакторе."),L""};
        case LabReset:return {d(L"Show whole sample",L"Сэмпл целиком"),L"",L""};
        case LabClear:return {d(L"Clear selection",L"Снять выделение"),L"",L""};
        default:return {};
        }
    }
    void labControl(Hit h){
        if(h.action==LabControl&&h.index==LabBrowse){importWav();return;}
        auto sample=editingSample();if(!sample||sample->left.empty()||sample->rate<=0)return;
        double duration=sample->left.size()/double(sample->rate),minimum=std::min(duration,.001);
        if(h.action==AudioZoomIn||h.action==AudioZoomOut){
            double focus=audioStart+audioSpan*.5;
            if(audioSelectA==audioSelectB&&audioSelectA>audioStart&&audioSelectA<audioStart+audioSpan)focus=audioSelectA;
            audioSpan=clamp(audioSpan*(h.action==AudioZoomIn?.5:2.),minimum,duration);
            audioStart=clamp(focus-audioSpan*.5,0,duration-audioSpan);
        }else if(h.index==LabSnap)labZero=!labZero;
        else if(h.index==LabClear){audioSelectA=audioSelectB=0;activePad=-1;}
        else if(h.index==LabReset){audioStart=0;audioSpan=duration;}
        else if(h.index==LabFocus){
            auto range=audioRange();audioSpan=clamp((range.second-range.first)*1.12,minimum,duration);
            audioStart=clamp((range.first+range.second-audioSpan)*.5,0,duration-audioSpan);
        }
        InvalidateRect(window,nullptr,FALSE);
    }
    void labButton(Painter&p,Rect r,Action action,int index,ui::ButtonIcon icon,const std::wstring& label,bool on=false){
        auto ink=buttonSurface(p,r,on,false,crimson,buttonActionTone(action,index));
        float w=label.empty()?0:std::min(r.w-28,p.labelWidth(label,12));
        float x=r.x+(r.w-w-(label.empty()?18:23))*.5f;
        ui::drawPreviewIcon(p.g,{x,r.y,18,r.h},icon,RGB(ink.GetR(),ink.GetG(),ink.GetB()),16);
        if(!label.empty())p.text(label,{x+23,r.y,w+3,r.h},12,ink,false,1,false);
        addHit(action,r,index,0,label);
    }
    void labEmpty(Painter&p){
        const float cx=work.x+work.w*.5f,cy=work.y+work.h*.48f;
        const float w=std::min(552.f,work.w-30);
        Rect frame{cx-w*.5f,cy-130,w,310};
        p.fill(frame,alpha(lineColor,170),20);
        p.fill({frame.x+1,frame.y+1,w-2,frame.h-2},alpha(bg,235),19);
        // Three overlapping, tapered signals form the drop target emblem.
        for(int i=-42;i<=42;i++){
            float v=i/42.f,fade=1-v*v,signal=std::sin(v*9.f)*.55f+std::sin(v*17.f)*.23f;
            float y=cy-50+signal*fade*32,x=cx+i*4.f;
            float size=fade*(9+14*std::cos(v*6.f)*std::cos(v*6.f));
            Color tone=blend(crimson,colors[1],(1+v)*.5f);
            p.line(x,cy-50+signal*fade*38-size*1.6f,x,cy-50+signal*fade*38+size*1.6f,alpha(tone,46),2);
            p.line(x,y-size,x,y+size,alpha(tone,int(85+165*fade)),2.2f);
            p.circle(x,cy-50-signal*fade*26,.9f,alpha(textColor,170));
        }
        p.text(d(L"Drop a sample here",L"Перетащи сэмпл сюда"),{frame.x+12,cy+5,w-24,33},20,textColor,true,1,false);
        p.text(d(L"Select a region, create slices and play them on the pads.",L"Выдели фрагмент, нарежь его и сыграй на пэдах."),{frame.x+10,cy+42,w-20,25},13,muted,false,1,false);
        labButton(p,{cx-99,cy+85,198,38},LabControl,LabBrowse,ui::ButtonIcon::FolderOpen,d(L"Open audio",L"Открыть аудио"),true);
        p.text(L"WAV     ·     FLAC     ·     MP3",{cx-145,cy+128,290,31},11,muted,false,1,false);
    }
    std::wstring labDuration(double seconds)const{
        if(seconds<1)return number(seconds*1000.,2)+d(L" ms",L" мс");
        return number(seconds,3)+d(L" s",L" с");
    }
    std::wstring labKeyName(const Track&t)const{
        auto name=pluto::wide(t.sampleKey);
        if(ui::language){
            replaceBrandText(name,L" minor",L" минор");
            replaceBrandText(name,L" major",L" мажор");
        }
        return name;
    }
    void labPads(Painter&p,const Track&t,float top){
        const float cell=(work.w-7*6)/8;
        for(int i=0;i<32;i++){
            Rect pad{work.x+(i%8)*(cell+6),top+(i/8)*33.f,cell,28};
            bool loaded=i<int(t.slices.size()),live=loaded&&activePad==i;
            auto tone=colors[i%5];
            p.fill(pad,loaded?blend(panel,tone,live?.33f:.12f):alpha(panel,178),6);
            if(loaded){
                auto ink=buttonSurface(p,pad,live,false,tone);
                p.fill({pad.x+3,pad.y+7,2.4f,14},tone,1);
                p.text(number(i+1),{pad.x+8,pad.y,18,pad.h},11,tone,true,0,false);
                p.text(noteName(t.rootNote+i),{pad.x+26,pad.y,pad.w-32,pad.h},11,ink,false,2,false);
                if(t.slices[i].reverse)p.line(pad.x+8,pad.y+23,pad.x+22,pad.y+23,tone);
                addHit(AudioPad,pad,i);
            }else p.text(number(i+1),pad,10,blend(panel,muted,.65f),false,1,false);
        }
    }
    void audioEditor(Painter&p){
        using I=ui::ButtonIcon;
        float x=work.x,y=work.y,w=work.w,end=x+w;
        const bool compact=w<785;
        // The stems child starts 36px below the editor header on both platforms.
        // Leave the tab switcher outside that native child window.
        labButton(p,{x,y,116,25},AudioLabEditor,0,I::AudioLines,d(L"Editor",L"Редактор"),!stemLabTab);
        labButton(p,{x+122,y,124,25},AudioSeparate,0,I::Waypoints,L"Nova Stems",stemLabTab);
        labButton(p,{x+252,y,85,25},OpenDesk,1,I::Spline,L"Warp");
        if(stemLabTab)return;
        auto sample=editingSample();
        if(!sample||sample->left.empty()||sample->rate<=0){
            labSource.reset();labTrackId=-1;activePad=-1;audioSelectA=audioSelectB=audioStart=audioSpan=0;
            audioAnalysisText.clear();labEmpty(p);return;
        }
        labRefresh(sample);
        auto&t=channel(selected);auto&s=*sample;
        const double duration=s.left.size()/double(s.rate);
        if(audioSpan<=0||audioSpan>duration)audioSpan=duration;
        audioSpan=clamp(audioSpan,std::min(.001,duration),duration);audioStart=clamp(audioStart,0,duration-audioSpan);
        auto range=audioRange();const bool marked=audioSelectA!=audioSelectB;
        labButton(p,{editorHeaderRight()-60,y,27,25},AudioZoomOut,0,I::Minus,L"");
        labButton(p,{editorHeaderRight()-28,y,28,25},AudioZoomIn,0,I::ZoomIn,L"");
        labButton(p,{editorHeaderRight()-98,y,32,25},LabControl,LabReset,I::Maximize2,L"");
        labButton(p,{editorHeaderRight()-136,y,32,25},LabControl,LabFocus,I::BoxSelect,L"");
        labButton(p,{editorHeaderRight()-174,y,32,25},LabControl,LabBrowse,I::FolderOpen,L"");
        p.fill({x,y+36,w,39},alpha(panel,222),9);
        button(p,L"▶",{x+5,y+41,32,29},AudioPlay);
        button(p,L"■",{x+41,y+41,32,29},AudioStop);
        p.line(x+80,y+46,x+80,y+65,lineColor);
        const Action actions[]={AudioTools,AudioSlice,AudioAnalyze,AudioPitch,AudioStretch,AudioExport};
        const I symbols[]={I::Settings2,I::Scissors,I::Search,I::Music2,I::MoveHorizontal,I::Upload};
        const std::wstring labels[]={d(L"Edit",L"Правка"),d(L"Slice",L"Срезы"),d(L"Analyze",L"Анализ"),d(L"Pitch",L"Высота"),d(L"Stretch",L"Длина"),L"WAV"};
        const float zeroW=compact?43:113,toolW=(w-103-zeroW)/6;
        for(int i=0;i<6;i++)labButton(p,{x+86+toolW*i,y+41,toolW-2,29},actions[i],0,symbols[i],labels[i]);
        p.line(end-zeroW-12,y+46,end-zeroW-12,y+65,lineColor);
        labButton(p,{end-zeroW-6,y+41,zeroW,29},LabControl,LabSnap,I::Magnet,compact?L"0":d(L"Zero snap",L"К нулю"),labZero);
        auto length=labDuration(marked?range.second-range.first:duration);
        p.text(pluto::wide(t.name),{x+3,y+79,w*.29f,25},13,textColor,true,0,false);
        p.text(number(s.rate/1000.,1)+d(L" kHz",L" кГц")+L"   ·   "+labDuration(duration),{x+w*.30f,y+79,w*.32f,25},12,muted,false,0,false);
        const auto count=labSampleFrame(s,range.second)-labSampleFrame(s,range.first);
        auto info=marked?length+L"   ·   "+number(count)+d(L" frames",L" отсч."):d(L"Stereo",L"Стерео");
        p.text(info,{x+w*.62f,y+79,w*.38f-(marked?34:5),25},12,marked?crimson:muted,marked,2,false);
        if(marked)labButton(p,{end-27,y+80,26,23},LabControl,LabClear,I::X,L"");
        float foot=y+work.h-39;
        float padY=foot-139;
        audioWave={x,y+131,w,std::max(64.f,padY-y-180)};
        labWaveform(p,s,t);
        auto hint=ui::displayKeys(d(L"Drag the edges to refine  ·  Alt+click splits a slice  ·  Ctrl+wheel zooms",L"Тяни за края выделения  ·  Alt+клик делит срез  ·  Ctrl+колесо меняет масштаб"));
        if(!audioAnalysisText.empty())hint=pluto::wide(audioAnalysisText);
        if(labPending.valid())hint=d(L"Building stereo waveform",L"Подготовка стереоволны");
        if(sampleBusy)hint=d(L"Processing audio",L"Обработка аудио");
        if(editGesture&&drag.extra==30)hint=d(L"Start  ",L"Начало  ")+labDuration(range.first)+d(L"      End  ",L"      Конец  ")+labDuration(range.second);
        p.text(hint,{x+2,padY-29,w-4,23},11,sampleBusy?crimson:muted,false,0,false);
        labPads(p,t,padY);
        labButton(p,{x,foot,164,29},AudioSlice,0,I::Drum,d(L"Sampler / MIDI",L"Сэмплер / MIDI"),t.sampler);
        labButton(p,{x+174,foot,180,29},AudioToPattern,0,I::Piano,d(L"Slices to notes",L"Срезы в ноты"));
        auto summary=t.sampleBpm>0?number(t.sampleBpm,1)+L" BPM":std::wstring{};
        if(!t.sampleKey.empty())summary+=(summary.empty()?L"":L"   ·   ")+labKeyName(t);
        p.text(summary.empty()?d(L"Analyze tempo and key",L"Определи темп и тональность"):summary,{x+362,foot,w-368,29},12,muted,false,2,false);
    }
    bool sampleInput(float x,float y,bool right,bool twice){
        auto sample=editingSample();
        if(stemLabTab||!sample||sample->left.empty()||sample->rate<=0||audioWave.w<=0||!audioWave.contains(x,y))return false;
        auto&t=channel(selected);
        if(right){audioToolsMenu();return true;}
        double time=labTimeAt(*sample,x);
        if(GetKeyState(VK_MENU)&0x8000){
            if(frozenSource()||sampleBusy)return true;
            auto next=t.slices.empty()?sliceSample(*sample,1):t.slices;
            if(next.size()>=32)return true;
            for(size_t i=0;i<next.size();i++)if(time>next[i].start+.001&&time<next[i].end-.001){
                auto copy=next[i];copy.start=time;next[i].end=time;
                next.insert(next.begin()+i+1,copy);history();t.slices=std::move(next);t.chromatic=false;
                activePad=int(i)+1;audioSelectA=time;audioSelectB=copy.end;changed();break;
            }
            return true;
        }
        if(twice){
            for(int i=0;i<int(t.slices.size());i++)if(time>=t.slices[i].start&&time<t.slices[i].end){
                activePad=i;audioSelectA=t.slices[i].start;audioSelectB=t.slices[i].end;
                InvalidateRect(window,nullptr,FALSE);return true;
            }
            audioSelectA=0;audioSelectB=sample->left.size()/double(sample->rate);InvalidateRect(window,nullptr,FALSE);return true;
        }
        double a=audioSelectA,b=audioSelectB;
        auto distance=[&](double value){return std::abs(audioWave.x+(value-audioStart)/audioSpan*audioWave.w-x);};
        // Keep the opposite edge fixed even for selections drawn right to left.
        bool edge=a!=b&&std::min(distance(a),distance(b))<=6;
        audioSelectA=edge?(distance(a)<=distance(b)?b:a):time;
        audioSelectB=edge?(distance(a)<=distance(b)?a:b):time;
        activePad=-1;drag={None,audioWave,selected,30};editGesture=true;SetCapture(window);
        InvalidateRect(window,nullptr,FALSE);return true;
    }
