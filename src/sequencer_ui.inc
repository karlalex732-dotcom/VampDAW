    double sequencerZoom=1,sequencerStepStart=0;int sequencerBars=1;
    static int validSequencerBars(int value){for(int n:{1,2,4,8,16})if(value==n)return n;return 1;}
    int sequencerSteps()const{return sequencerBars*16;}
    float sequencerRowHeight()const{
        const float target=(float)clamp(44*sequencerZoom,24,88);
        const float available=sequencerGrid().h;
        // Avoid losing a whole channel because the grid is a few pixels short.
        // Keep the nominal height on very small docks and at the zoom floor.
        const int rows=std::max(1,int(std::ceil(available/target)));
        const float fit=available/rows;
        return fit>=std::max(24.f,target*.94f)?fit:target;
    }
    float sequencerLabelWidth()const{return (float)clamp(131*sequencerZoom,95,std::min(220.f,work.w*.4f));}
    Rect sequencerGrid()const{return {work.x+sequencerLabelWidth(),work.y+84,std::max(32.f,work.w-sequencerLabelWidth()-20),std::max(24.f,musicContentBottom()-work.y-126)};}
    float sequencerStepWidth()const{return std::max(.75f,sequencerGrid().w/sequencerSteps()*(float)std::max(1.,sequencerZoom));}
    double sequencerVisibleSteps()const{return std::min(double(sequencerSteps()),double(sequencerGrid().w/sequencerStepWidth()));}
    int sequencerRows()const{return std::max(1,int((sequencerGrid().h+.001f)/sequencerRowHeight()));}
    void setSequencerZoom(double value){sequencerZoom=clamp(value,.5,2.);sequencerStepStart=clamp(sequencerStepStart,0,std::max(0.,sequencerSteps()-sequencerVisibleSteps()));trackOffset=(int)clamp(trackOffset,0,std::max(0,(int)project.tracks.size()-sequencerRows()));saveSettings();InvalidateRect(window,nullptr,FALSE);}
    void setSequencerBars(int value){sequencerBars=validSequencerBars(value);sequencerPage=(int)clamp(sequencerPage,0,64-sequencerBars);sequencerStepStart=0;saveSettings();InvalidateRect(window,nullptr,FALSE);}
    #include "sequencer_edit.inc"
    void sequencerBarsMenu(){
        HMENU menu=CreatePopupMenu();
        for(int n:{1,2,4,8,16})AppendMenuW(menu,MF_STRING|(sequencerBars==n?MF_CHECKED:0),n,ui::barCount(n).c_str());
        POINT point;GetCursorPos(&point);
        int value=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);
        DestroyMenu(menu);if(value)setSequencerBars(value);
    }
    // Position in the displayed pattern, including repeated and trimmed clips.
    // The global transport beat isn't a step index when playback starts mid-song.
    double sequencerPlayBeat(const Track&t,int index,double beat)const{
        if(!engine.playing||beat<0||t.frozen||!sequenceMidi(t))return -1;
        double span=editLength(t);
        if(span<=0)return -1;
        if(patternPreview)return selected==index?std::fmod(beat,span):-1;
        for(auto it=t.clips.rbegin();it!=t.clips.rend();++it){
            if(it->muted||it->pattern!=t.activePattern||it->audio||beat<it->beat||beat>=it->beat+it->length)continue;
            return std::fmod(beat-it->beat+it->patternOffset,span);
        }
        return -1;
    }
    void sequenceToolbar(Painter&p,Rect grid,double beat){
        float x=work.x,y=work.y,right=editorHeaderRight();
        // Keep short icon groups on the same baseline as the pane controls.
        const bool roomy=right-x>=530;
        const float generatorWidth=roomy?125.f:34.f;
        Rect gen{x,y,generatorWidth,25};
        auto ink=buttonSurface(p,gen,false,false,crimson);
        p.fill(gen,alpha(crimson,21),7);
        ui::drawPreviewIcon(p.g,{x+4,y,26,25},ui::ButtonIcon::Sparkles,RGB(crimson.GetR(),crimson.GetG(),crimson.GetB()),17);
        if(roomy)p.text(d(L"Drum generator",L"Создать ритм"),{x+30,y,89,25},11.5f,ink,true,1,false);
        addHit(OpenGenerator,gen,0,0,d(L"Drum generator",L"Создать ритм"));
        x+=generatorWidth+7;
        p.fill({x,y,87,25},alpha(raised,205),7);
        button(p,ui::barCount(sequencerBars)+L" ▾",{x,y,87,25},SequencerBars);
        x+=94;
        p.fill({x,y,roomy?155.f:123.f,25},alpha(panel,212),7);
        button(p,L"‹",{x,y,27,25},SequencerPagePrev);
        auto label=number(sequencerPage+1);
        if(sequencerBars>1)label+=L" – "+number(sequencerPage+sequencerBars);
        if(roomy)label=d(sequencerBars>1?L"Bars  ":L"Bar  ",sequencerBars>1?L"Такты  ":L"Такт  ")+label;
        p.text(label,{x+27,y,roomy?101.f:69.f,25},12,textColor,true,1,false);
        button(p,L"›",{x+(roomy?128.f:96.f),y,27,25},SequencerPageNext);
        if(selected!=MasterChannel&&sequenceMidi(channel(selected))){
            p.fill({right-136,y,134,25},alpha(raised,190),7);
            button(p,ui::patternLabel(channel(selected).activePattern+1)+L" ▾",{right-135,y,103,25},PatternMenu);
            button(p,L"+",{right-31,y,29,25},NewPattern);
        }
        const float zoomW=grid.x-work.x-7,zoomButton=std::min(28.f,(zoomW-42)/2);
        y+=32;
        p.fill({work.x,y,zoomW,23},alpha(panel,220),6);
        button(p,L"−",{work.x,y,zoomButton,23},SequencerZoom,false,-1);
        button(p,number(sequencerZoom*100)+L"%",{work.x+zoomButton,y,zoomW-2*zoomButton,23},SequencerZoom,false,0);
        button(p,L"+",{grid.x-7-zoomButton,y,zoomButton,23},SequencerZoom,false,1);
        // Overview of all 64 bars in the selected pattern. Density encodes hits,
        // and the persistent coloured window follows the current page.
        Rect map{grid.x,y,grid.w,23};
        p.fill(map,blend(bg,raised,.36f),6);
        const auto tone=selected==MasterChannel?crimson:trackColor(selected);
        std::array<int,64>density{};
        double position=-1;
        if(selected!=MasterChannel){
            auto&t=channel(selected);
            position=sequencerPlayBeat(t,selected,beat);
            for(const auto&n:editNotes(t))if(!n.muted&&n.beat>=0&&n.beat<256)++density[int(n.beat/4)];
        }
        const float cell=map.w/64;
        for(int i=0;i<64;i++){
            const float size=density[i]?5.f+std::min(10.f,density[i]*.85f):i%4?2.f:5.f;
            p.fill({map.x+i*cell+1,map.y+18-size,cell-2,size},density[i]?alpha(tone,190):alpha(muted,i%4?85:150),cell>10?1.f:0.f);
        }
        const float left=map.x+sequencerPage*cell,span=sequencerBars*cell;
        p.fill({left,y+1,span,21},alpha(tone,45),3);
        p.fill({left,y+1,span,2},tone,1);
        p.fill({left,y+2,1.3f,18},tone);p.fill({left+span-1.3f,y+2,1.3f,18},tone);
        if(position>=0){float at=map.x+float(position*.25)*cell;p.line(at,y+3,at,y+19,textColor,1.4f);}
        addHit(SequenceMap,map,0,0,d(L"Drag to navigate all 64 bars",L"Перетаскивай для перехода по 64 тактам"));
    }
    void sequenceRuler(Painter&p,Rect grid,float stepWidth,int current){
        float y=grid.y-24;
        p.text(d(L"Track",L"Дорожка"),{work.x+9,y,grid.x-work.x-15,21},11,muted,false,0,false);
        for(int s=0;s<sequencerSteps();s++){
            const bool bar=s%16==0,beat=s%4==0;
            const float at=grid.x+(s-float(sequencerStepStart))*stepWidth;
            const float left=std::max(at,grid.x),right=std::min(grid.x+grid.w,at+stepWidth);
            if(right<=left)continue;
            if(beat&&at>=grid.x)p.line(at,y+(bar?3:12),at,grid.y-3,bar?alpha(crimson,165):lineColor,1);
            if(current==s)p.fill({left,y+1,right-left,20},alpha(crimson,42),4);
            if(sequencerBars==1&&stepWidth>=16){
                if(right-left>=15)p.text(number(s+1),{left,y,right-left,21},11,current==s?crimson:beat?textColor:muted,beat||current==s,1,false);
            }else if(bar||beat&&stepWidth>=14){
                float w=std::min(grid.x+grid.w-at,stepWidth*(stepWidth>=14?4:16));
                if(at<grid.x||w<18)continue;
                auto label=number(sequencerPage+s/16+1);
                if(!bar)label+=L"."+number((s%16)/4+1);
                p.text(label,{at+4,y,w-6,21},11,bar?textColor:muted,bar,0,false);
            }
        }
        p.line(grid.x,grid.y-1,grid.x+grid.w,grid.y-1,lineColor);
    }
    struct StepView {float strength=-1;bool muted=false,offset=false;int count=0;};
    void drawSequencePad(Painter&p,Rect r,const StepView&v,Color tone,Color off,bool current,bool pressed){
        bool on=v.strength>=0;
        if(v.muted)tone=muted;
        const float radius=r.w<11?0.f:std::min(5.f,.16f*r.w);
        Color base=on?blend(off,tone,v.muted?.25f:.31f+v.strength*.17f):off;
        if(current)base=blend(base,textColor,on?.35f:.16f);
        if(pressed)base=blend(base,tone,.25f);
        p.fill(r,base,radius);
        if(!on){
            if(r.w>=19&&r.h>=19)p.circle(r.x+r.w*.5f,r.y+r.h*.5f,1.15f,alpha(muted,80));
            return;
        }
        if(r.w<11){
            const float h=std::max(2.f,r.h*v.strength);
            p.fill({r.x,r.y+r.h-h,r.w,h},v.muted?alpha(muted,135):tone);
            return;
        }
        const float h=std::max(3.f,(r.h-2)*v.strength);
        const Color cap=blend(tone,textColor,current?.55f:.17f);
        if(!v.muted){
            // A tinted lower segment encodes the actual velocity. The brighter
            // cap follows its height while the top stays less saturated.
            p.fill({r.x+1,r.y+r.h-h-1,r.w-2,h},blend(tone,bg,.22f),std::min(radius,3.f));
            p.fill({r.x+2,r.y+r.h-h-1,r.w-4,2.1f},cap,1);
        }else p.line(r.x+3,r.y+r.h-3,r.x+r.w-3,r.y+3,muted,1);
        if(r.w>=23&&r.h>=17){
            if(v.offset)p.fill({r.x+4,r.y+4,4,2},textColor,1);
            if(v.count>1)p.fill({r.x+r.w-6,r.y+4,2,5},textColor,1);
        }
    }
    void sequencer(Painter&p){
        sequencerPage=std::clamp(sequencerPage,0,64-sequencerBars);
        auto grid=sequencerGrid();
        const float labelWidth=sequencerLabelWidth(),rowHeight=sequencerRowHeight(),stepWidth=sequencerStepWidth();
        const float font=float(clamp(12*sequencerZoom,10,16));
        sequencerStepStart=clamp(sequencerStepStart,0,std::max(0.,sequencerSteps()-sequencerVisibleSteps()));
        trackOffset=std::clamp(trackOffset,0,std::max(0,int(project.tracks.size())-sequencerRows()));
        const int rows=std::min(sequencerRows(),int(project.tracks.size())-trackOffset);
        const double beat=engine.beat.load();
        sequenceToolbar(p,grid,beat);
        auto currentStep=[&](int index){
            if(index<0||index>=int(project.tracks.size()))return -1;
            const double b=sequencerPlayBeat(channel(index),index,beat);
            return b<0?-1:int(std::floor(b*4))-sequencerPage*16;
        };
        sequenceRuler(p,grid,stepWidth,currentStep(selected));
        const int first=std::max(0,int(std::floor(sequencerStepStart)));
        const int last=std::min(sequencerSteps(),int(std::ceil(sequencerStepStart+sequencerVisibleSteps())));
        hits.reserve(hits.size()+rows*(last-first+3)+32);
        std::wstring hoveredStep;
        for(int row=0;row<rows;row++){
            int t=trackOffset+row;auto&tr=project.tracks[t];
            const bool chosen=t==selected,midiTrack=sequenceMidi(tr),expanded=rowHeight>=40;
            float y=grid.y+row*rowHeight;
            auto tone=trackColor(t),rowTone=chosen?blend(panel,tone,.095f):panel;
            p.fill({work.x,y+1,work.w-20,rowHeight-3},rowTone,5);
            p.fill({work.x+2,y+5,3,rowHeight-11},alpha(tone,chosen?255:168),1);
            const float header=expanded?rowHeight*.49f:rowHeight-5;
            const bool switches=expanded||labelWidth>=120;
            const float titleWidth=labelWidth-16-(!expanded&&switches?46:0);
            p.text(pluto::wide(tr.name),{work.x+11,y+2,titleWidth,header},font,
                   chosen?textColor:muted,chosen,0,false);
            addHit(Select,{work.x,y+1,labelWidth-2,rowHeight-3},t);
            if(switches){
                const float sy=expanded?y+header+1:y+(rowHeight-18)*.5f,sx=expanded?work.x+8:grid.x-47;
                mixerButton(p,L"M",{sx,sy,19,17},Mute,tr.mute,t,tone);
                mixerButton(p,L"S",{sx+21,sy,19,17},Solo,tr.solo,t,tone);
                if(expanded&&labelWidth>92)p.text(tr.frozen?d(L"Frozen",L"Фриз"):midiTrack?ui::patternLabel(tr.activePattern+1):tr.bus?d(L"Bus",L"Шина"):d(L"Audio",L"Аудио"),
                    {sx+46,sy,labelWidth-62,17},10,chosen?tone:muted,false,2,false);
            }
            if(!midiTrack){
                p.line(grid.x,y+rowHeight*.5f,grid.x+grid.w,y+rowHeight*.5f,lineColor);
                continue;
            }
            // Index once per row. The dense view reuses brushes and avoids
            // drawing text or paths per pad at 256 steps per channel.
            std::array<StepView,256> values{};
            for(const auto&n:editNotes(tr)){
                int s=sequenceAddress(n.beat)-sequencerPage*16;
                if(s<first||s>=last)continue;
                auto&v=values[s];
                if(v.count==0||(v.muted!=n.muted?!n.muted:n.velocity>=v.strength)){
                    v.strength=n.velocity;v.muted=n.muted;
                }
                v.offset|=std::abs(n.beat*4-(s+sequencerPage*16))>.08;
                v.count++;
            }
            const auto ink=tr.mute||tr.frozen?blend(tone,muted,.68f):tone;
            const int play=currentStep(t);
            const auto light=blend(rowTone,muted,.18f),dark=blend(rowTone,muted,.095f);
            for(int s=first;s<last;s++){
                const float at=grid.x+float(s-sequencerStepStart)*stepWidth;
                const float left=std::max(grid.x,at),right=std::min(grid.x+grid.w,at+stepWidth),w=right-left;
                if(w<.5f)continue;
                const float pad=std::min(4.5f,rowHeight*.11f),gap=std::min(1.7f,w*.09f);
                const float lead=gap+(s%4==0?std::min(2.6f,w*.075f):0);
                Rect hit{left,y+2,w,rowHeight-5};
                Rect r{left+lead,y+pad,w-lead-gap,rowHeight-pad*2-1.5f};
                const bool current=s==play;
                if(s%16==0&&at>=grid.x)p.line(left,y+4,left,y+rowHeight-5,lineColor);
                drawSequencePad(p,r,values[s],ink,s/4%2?light:dark,current,buttonPointerDown&&hit.contains(gestureX,gestureY));
                if(current){
                    p.fill({left,y+rowHeight-4,w,2},crimson,1);
                    p.fill({left,y+1,w,1.5f},alpha(textColor,185));
                }
                if(hoverMouseInside&&hit.contains(gestureX,gestureY)&&!editGesture&&!deskOpen&&
                    !generatorOpen&&!settingsOpen&&openMenu<0&&!quickOpen){
                    const auto&v=values[s];
                    hoveredStep=number(sequencerPage+s/16+1)+L" · "+number(s%16+1);
                    if(v.count>0){
                        hoveredStep+=L"     "+number(100*v.strength)+L"%";
                        if(v.count>1)hoveredStep+=L"  ×"+number(v.count);
                    }
                    if(w>=9)p.fill({r.x,r.y+r.h-1,r.w,1.5f},alpha(ink,210));
                }
                addHit(None,hit,t,100+sequencerPage*16+s);
            }
        }
        const auto footerY=grid.y+grid.h+18;
        std::wstring hint=work.w>=710?
            d(L"Shift + drag   Velocity      ·      Right-click   Bar tools      ·      Ctrl + wheel   Zoom",L"Shift + мышь   Сила удара      ·      ПКМ   Действия с тактом      ·      Ctrl + колесо   Масштаб"):
            d(L"Shift + drag   Velocity      ·      Right-click   Bar tools",L"Shift + мышь   Сила удара      ·      ПКМ   Такт");
        p.text(ui::displayKeys(hint),{work.x,footerY,work.w-175,18},11,muted,false,0,false);
        const bool painting=editGesture&&drag.extra==96;
        if(painting)p.text(d(L"Velocity  ",L"Сила удара  ")+number(strokePrevVelocity*100)+L"%",
            {grid.x+grid.w-150,footerY,150,18},12,crimson,true,2,false);
        else if(!hoveredStep.empty())p.text(hoveredStep,{grid.x+grid.w-150,footerY,150,18},11,crimson,true,2,false);
        else p.text(number(sequencerSteps())+d(L" steps",sequencerSteps()==32||sequencerSteps()==64?L" шага":L" шагов"),
                    {grid.x+grid.w-150,footerY,150,18},11,muted,false,2,false);
        miniMixer(p);
    }
