    double pianoSnapStep=.25;bool pianoSnapping=true;
    static double validPianoSnap(double v){const double steps[]={4,2,1,.5,.25,.125,.0625,1./3,1./6,1./12,.75,.375};for(double step:steps)if(std::abs(v-step)<1e-8)return step;return .25;}
    std::wstring pianoSnapLabel()const{if(!pianoSnapping)return L"Snap: Off";if(pianoSnapStep==4)return L"Snap: Bar";if(pianoSnapStep==2)return L"Snap: 1/2";if(pianoSnapStep==1)return L"Snap: Beat";if(pianoSnapStep==.75)return L"Snap: 1/8 D";if(pianoSnapStep==.375)return L"Snap: 1/16 D";if(std::abs(pianoSnapStep-1./3)<1e-8)return L"Snap: 1/8 T";if(std::abs(pianoSnapStep-1./6)<1e-8)return L"Snap: 1/16 T";if(std::abs(pianoSnapStep-1./12)<1e-8)return L"Snap: 1/32 T";return L"Snap: 1/"+number(4/pianoSnapStep);}
    double pianoBeat(float x)const{return pianoStart+(x-piano.x)/piano.w*pianoSpan;}
    int pianoPitch(float y)const{return (int)clamp(octave+pianoKeys-1-(int)std::floor((y-piano.y)/pianoRow),0,127);}
    std::wstring noteName(int pitch)const{const wchar_t*names[]={L"C",L"C#",L"D",L"D#",L"E",L"F",L"F#",L"G",L"G#",L"A",L"A#",L"B"};return std::wstring(names[(pitch+1200)%12])+number(pitch/12);}
    std::wstring pianoScaleName()const{
        const wchar_t*roots[]={L"C",L"C#",L"D",L"D#",L"E",L"F",L"F#",L"G",L"G#",L"A",L"A#",L"B"};
        auto name=ui::translate(scaleLabel(scaleMode));
        return std::wstring(roots[scaleRoot])+L" "+name.substr(0,name.find(L" /"));
    }
    void choosePianoRows(int pitch,bool extend){
        if(selected==MasterChannel)return;
        const auto&notes=editNotes(channel(selected));
        auto matches=[&](int i){return pitch<0?!scaleContains(notes[i].pitch,scaleRoot,scaleMode):notes[i].pitch==pitch;};
        bool remove=extend;
        if(!extend)noteSelection.clear();
        else for(int i=0;i<int(notes.size());i++)if(matches(i)&&!noteSelection.count(i)){remove=false;break;}
        for(int i=0;i<int(notes.size());i++)if(matches(i)){
            if(remove)noteSelection.erase(i);else noteSelection.insert(i);
        }
        selectedNote=noteSelection.empty()?-1:*noteSelection.begin();
        InvalidateRect(window,nullptr,FALSE);
    }
    // Zero means "keep pitch". A step from a chromatic note lands on
    // the next scale tone in the requested direction.
    int pianoScalePitch(int pitch,int steps)const{
        const int direction=steps<0?-1:1;
        while(steps){
            pitch+=direction;
            if(pitch<0||pitch>127)return -1;
            if(scaleContains(pitch,scaleRoot,scaleMode))steps-=direction;
        }
        return pitch;
    }
    // Do not reorder selected note indices when transposing. Bound the group
    // as one unit so a nudge at the edge cannot collapse a chord or its timing.
    void nudgePianoNotes(double time,int semitones){
        if(selected==MasterChannel||frozenSource())return;
        auto&t=channel(selected);auto&notes=editNotes(t);
        std::vector<int>indices;
        double first=256,end=0;int low=127,high=0;
        for(int i=0;i<int(notes.size());i++)if(noteSelection.empty()||noteSelection.count(i)){
            auto&n=notes[i];
            first=std::min(first,n.beat);end=std::max(end,n.beat+n.length);
            low=std::min(low,n.pitch);high=std::max(high,n.pitch);
            indices.push_back(i);
        }
        if(indices.empty()||low+semitones<0||high+semitones>127)return;
        time=clamp(time,-first,std::max(0.,editLength(t)-end));
        if(!semitones&&std::abs(time)<1e-8)return;
        history();
        for(int i:indices){notes[i].beat+=time;notes[i].pitch+=semitones;}
        changed();
    }
    void pianoHarmony(int steps,bool copyVoice){
        if(selected==MasterChannel||frozenSource()||!steps)return;
        auto&notes=editNotes(channel(selected));
        if(notes.empty())return;
        std::array<int,128>target{};
        for(int i=0;i<128;i++)target[i]=pianoScalePitch(i,steps);
        std::set<std::tuple<int,int,long long>>occupied;
        auto keyAt=[](const Note&n,int pitch){return std::make_tuple(n.channel,pitch,std::llround(n.beat*960));};
        if(copyVoice)for(auto&n:notes)occupied.insert(keyAt(n,n.pitch));
        std::vector<int>sources;
        for(int i=0;i<int(notes.size());i++){
            if(!noteSelection.empty()&&!noteSelection.count(i))continue;
            auto&n=notes[i];
            if(n.pitch<0||n.pitch>127||target[n.pitch]<0){
                notify(d(L"Outside MIDI range. Select fewer notes.",L"Выход за диапазон MIDI. Выбери меньше нот."));return;
            }
            if(copyVoice&&!occupied.insert(keyAt(n,target[n.pitch])).second)continue;
            sources.push_back(i);
        }
        if(sources.empty()){notify(d(L"Voice already present",L"Этот голос уже есть"));return;}
        if(copyVoice&&notes.size()+sources.size()>100000){notify(L"Максимум 100000 нот в паттерне");return;}
        if(copyVoice)notes.reserve(notes.size()+sources.size());
        history();
        noteSelection.clear();
        for(int i:sources){
            if(copyVoice){notes.push_back(notes[i]);i=int(notes.size())-1;}
            notes[i].pitch=target[notes[i].pitch];
            noteSelection.insert(noteSelection.end(),i);
        }
        selectedNote=*noteSelection.begin();
        changed();
    }
    void pianoRoll(Painter&p){
        if(work.w<=83||pianoSpan<=0){piano={};velocity={};return;}
        if(selected==MasterChannel){
            piano={};velocity={};
            p.text(L"Выбери инструментальную дорожку",{work.x,work.y,work.w-110,26},15,textColor,true);
            return;
        }
        auto&t=channel(selected);
        pianoKeys=pianoKeyHeight>0?(int)clamp(std::floor(pianoGridHeight()/std::max(4.f,pianoKeyHeight)+.001f),12,96):24;
        paintPianoToolbar(p);
        octave=(int)clamp(octave,0,128-pianoKeys);pianoStart=clamp(pianoStart,0,std::max(0.,pianoTimelineLength()-pianoSpan));piano={work.x+65,work.y+pianoGridInset(),work.w-83,pianoGridHeight()};pianoRow=piano.h/pianoKeys;float unit=piano.w/(float)pianoSpan;
        p.fill({work.x,piano.y-21,work.w,piano.h+21},panel,3);
        auto&active=editNotes(t);
        std::array<bool,128>chosenRows{};
        for(int i:noteSelection)if(i>=0&&i<int(active.size())&&active[i].pitch>=0&&active[i].pitch<128)chosenRows[active[i].pitch]=true;
        paintSpaceBackdrop(p,piano);
        for(int row=0;row<pianoKeys;row++){
            int pitch=octave+pianoKeys-1-row;bool black=pianoBlackKey(pitch),root=(pitch-scaleRoot+1200)%12==0;float y=piano.y+row*pianoRow;
            Color shade=black?bg:blend(bg,panel,.70f);
            if(scaleHelpers&&scaleContains(pitch,scaleRoot,scaleMode))shade=blend(shade,crimson,root?.11f:.035f);
            p.fill({piano.x,y,piano.w,pianoRow},alpha(shade,192));p.line(piano.x,y,piano.x+piano.w,y,root&&scaleHelpers?blend(lineColor,crimson,.20f):blend(panel,lineColor,.34f),root&&scaleHelpers?1.1f:.7f);
        }
        drawPianoKeyboard(p);
        // Bar lines are independent of dotted & triplet snap. Keep ruler labels
        // legible even when the entire 64-bar pattern is visible at once.
        double grid=pianoSnapStep;
        while(grid*unit<9)grid*=2;
        for(double beat=std::ceil((pianoStart-1e-8)/grid)*grid;beat<pianoStart+pianoSpan-1e-8;beat+=grid){
            if(std::abs(beat-std::round(beat))<1e-7)continue;
            float px=piano.x+(float)(beat-pianoStart)*unit;
            p.line(px,piano.y,px,piano.y+piano.h,blend(panel,lineColor,.48f));
        }
        int labelStep=1;
        while(labelStep*unit<42)labelStep*=2;
        const float rulerRight=pianoToolbarCollapsed?work.x+work.w-111:piano.x+piano.w;
        for(int beat=int(std::ceil(pianoStart-1e-8));beat<pianoStart+pianoSpan-1e-8;beat++){
            float px=piano.x+(float)(beat-pianoStart)*unit;
            bool bar=beat%4==0;
            if(bar||unit>=9)p.line(px,piano.y,px,piano.y+piano.h,bar?barGridColor:lineColor,bar?1.3f:1);
            if(px+1>=rulerRight)continue;
            if(bar||unit>=18)p.line(px,piano.y-(bar?6:3),px,piano.y-1,bar?muted:barGridColor);
            if(beat%labelStep==0&&px+37<=rulerRight){
                auto label=number(beat/4+1);
                if(!bar)label+=L"."+number(beat%4+1);
                p.text(label,{px+5,piano.y-21,32,19},10,bar?textColor:muted,bar,0,false);
            }
        }
        auto endX=(float)clamp(piano.x+(editLength(t)-pianoStart)*unit,piano.x,piano.x+piano.w);
        if(endX<piano.x+piano.w){
            p.fill({endX,piano.y,piano.x+piano.w-endX,piano.h},alpha(bg,92));
            p.line(endX,piano.y,endX,piano.y+piano.h,alpha(crimson,118),1.2f);
        }
        for(int pitch=octave;pitch<octave+pianoKeys;pitch++)if(chosenRows[pitch]){
            float top=piano.y+(octave+pianoKeys-1-pitch)*pianoRow;
            p.fill({piano.x,top,piano.w,pianoRow},alpha(crimson,19));
            auto key=pianoKeyRect(pitch);
            p.circle(key.x+key.w-7,key.y+key.h*.5f,std::min(2.6f,key.h*.35f),pianoBlackKey(pitch)?crimson:blend(bg,crimson,.52f));
        }
        auto saved=p.g.Save();p.g.SetClip(piano.f(),CombineModeIntersect);
        std::set<std::tuple<int,int,int>>ghostDrawn;
        auto drawNotes=[&](const std::vector<Note>&notes,bool ghost){
            for(int i=0;i<int(notes.size());i++){
                if(ghost&&ghostDrawn.size()>=2048)break;
                const auto&n=notes[i];
                if(n.pitch<octave||n.pitch>=octave+pianoKeys||n.beat+n.length<=pianoStart||n.beat>=pianoStart+pianoSpan)continue;
                Rect r{piano.x+float(n.beat-pianoStart)*unit+1,piano.y+(octave+pianoKeys-1-n.pitch)*pianoRow+1,
                       std::max(3.f,float(n.length)*unit-1),pianoRow-2};
                Color color=colors[n.channel%5];
                if(ghost){
                    if(n.muted||!ghostDrawn.insert({int(std::round(n.beat*960)),int(std::round(n.length*960)),n.pitch}).second)continue;
                    p.fill(r,alpha(muted,34),1);p.line(r.x+1,r.y+1,r.x+r.w-1,r.y+1,alpha(muted,96),.8f);
                    if(r.h>=5)p.line(r.x+1,r.y+r.h-1,r.x+r.w-1,r.y+r.h-1,alpha(muted,68),.7f);
                }else{
                    bool chosen=noteSelection.count((int)i);
                    Color face=n.muted?blend(panel,muted,.49f):blend(bg,color,.58f+.42f*n.velocity);
                    if(chosen)face=blend(face,textColor,.56f);
                    auto ink=face.GetR()*.299f+face.GetG()*.587f+face.GetB()*.114f>126?Color(255,6,15,29):Color(255,247,251,255);
                    p.fill(r,face,r.w<6||r.h<5?0:2);
                    if(r.w>=28&&r.h>=10){
                        // Fine rim and a velocity stripe remain visible with Params hidden.
                        p.line(r.x+2,r.y+1,r.x+r.w-2,r.y+1,alpha(textColor,76),.8f);
                        p.fill({r.x+2,r.y+2,2,r.h-4},alpha(ink,48));
                        float level=(r.h-4)*n.velocity;
                        if(level>.2f)p.fill({r.x+2,r.y+r.h-2-level,2,level},alpha(ink,188));
                        if(chosen&&r.w>44)p.line(r.x+r.w-4,r.y+3,r.x+r.w-4,r.y+r.h-3,alpha(ink,118),1.4f);
                    }
                    if(n.articulation>=0&&r.w>32&&r.y>=piano.y+13){
                        for(auto&entry:t.articulations)if(entry.second==n.articulation){
                            p.text(pluto::wide(entry.first),{r.x+2,r.y-13,r.w-4,12},10,textColor,true,0,false);break;
                        }
                    }
                    if(r.w>39&&r.h>10)p.text(noteName(n.pitch),{r.x+7,r.y,r.w-13,r.h},r.h>=14?11:8,ink,true,0,false);
                    if(chosen)p.line(r.x+1,r.y+r.h-1,r.x+r.w-1,r.y+r.h-1,textColor);
                }
            }
        };
        if(ghosts)for(int track=0;track<int(project.tracks.size())&&ghostDrawn.size()<2048;track++){
            const auto&other=project.tracks[track];
            if(track!=selected&&(!other.sample||other.sampler))drawNotes(patternNotes(other,other.activePattern),true);
        }
        drawNotes(active,false);
        if(editGesture&&drag.extra==21){float a=piano.x+(float)(std::min(dragStartBeat,pianoBeat(gestureX))-pianoStart)*unit,b=piano.x+(float)(std::max(dragStartBeat,pianoBeat(gestureX))-pianoStart)*unit;int lo=std::min(oldPitch,pianoPitch(gestureY)),hi=std::max(oldPitch,pianoPitch(gestureY));Rect r{a,piano.y+(octave+pianoKeys-1-hi)*pianoRow,b-a,(hi-lo+1)*pianoRow};p.fill(r,alpha(crimson,45));p.line(r.x,r.y,r.x+r.w,r.y,crimson);p.line(r.x,r.y+r.h,r.x+r.w,r.y+r.h,crimson);p.line(r.x,r.y,r.x,r.y+r.h,crimson);p.line(r.x+r.w,r.y,r.x+r.w,r.y+r.h,crimson);}
        p.g.Restore(saved);
        if(pianoExpressionVisible)drawPianoExpression(p,active,unit);
        else velocity={};
        drawPlayhead(p,piano,pianoSpan,pianoStart);
        const float infoY=pianoExpressionVisible?velocity.y+velocity.h+5:piano.y+piano.h+28;
        auto info=pianoScaleName();
        if(!noteSelection.empty()){
            int low=128,high=-1;
            for(int i=0;i<128;i++)if(chosenRows[i]){low=std::min(low,i);high=i;}
            if(low<=high){
                info+=L"   ·   "+ui::counted(int(noteSelection.size()),L"note",L"notes",L"нота",L"ноты",L"нот")+L"   "+noteName(low);
                if(low!=high)info+=L"–"+noteName(high);
            }
        }
        const float infoWidth=std::min(work.w,p.labelWidth(info,11)+6);
        p.text(info,{work.x+1,infoY,infoWidth,19},11,noteSelection.empty()?muted:crimson,false,0,false);
        auto hint=pianoExpressionVisible?d(L"Right-drag to draw a ramp",L"Зажми ПКМ и проведи линию"):
                 !noteSelection.empty()?d(L"Shift + Up / Down    Step through the scale",L"Shift + вверх / вниз    Сдвиг по ступеням"):
                 d(L"Right-click a key to select its notes",L"ПКМ по клавише выделяет все её ноты");
        float room=work.w-infoWidth-14;
        if(p.labelWidth(hint,10)+3<=room)p.text(hint,{work.x+work.w-room,infoY,room,19},10,muted,false,2,false);
    }
    struct RampNote{int index;float x,original;};
    std::vector<RampNote> pianoRamp;
    bool pianoRampHistory=false,pianoDragRecorded=false;
    float expressionRaw(const Note&n)const{
        return noteProperty==0?n.velocity:noteProperty==1?n.pan:noteProperty==2?n.fine:float(n.channel);
    }
    void setExpressionRaw(Note&n,float value){
        if(noteProperty==0)n.velocity=value;
        else if(noteProperty==1)n.pan=value;
        else if(noteProperty==2)n.fine=value;
        else n.channel=int(value);
    }
    float expressionY(float raw)const{
        float fraction=noteProperty==0?raw:noteProperty==1?(raw+1)*.5f:noteProperty==2?(raw+200)/400:raw/15;
        return velocity.y+velocity.h-5-fraction*(velocity.h-10);
    }
    float expressionAt(float y)const{
        const float fraction=(float)clamp((velocity.y+velocity.h-5-y)/(velocity.h-10),0,1);
        return noteProperty==0?std::max(.01f,fraction):noteProperty==1?fraction*2-1:
               noteProperty==2?fraction*400-200:std::round(fraction*15);
    }
    std::wstring expressionLabel(float value)const{
        if(noteProperty==0)return number(value*127);
        if(noteProperty==1)return std::abs(value)<.005f?L"C":number(std::abs(value)*100)+(value<0?L" L":L" R");
        if(noteProperty==2)return number(value)+L" ct";
        return number(value+1);
    }
    void drawPianoExpression(Painter&p,const std::vector<Note>&notes,float unit){
        velocity={piano.x,piano.y+piano.h+47,piano.w,pianoLaneHeight()};
        const wchar_t*properties[]={L"Velocity",L"Pan (native / sampler)",L"Fine pitch cents (native / sampler)",L"MIDI channel / color"};
        button(p,std::wstring(properties[noteProperty])+L" ▾",{work.x,velocity.y-17,240,17},PianoProperty);
        bool changing=editGesture&&(drag.extra==23||drag.extra==25);
        if(changing)p.text(expressionLabel(expressionAt(gestureY)),{work.x+250,velocity.y-17,work.w-252,17},11,crimson,true,2,false);
        p.fill(velocity,blend(bg,panel,.45f),3);
        float top=velocity.y+5,bottom=velocity.y+velocity.h-5,mid=(top+bottom)*.5f;
        bool bipolar=noteProperty==1||noteProperty==2;
        for(float y:{top,mid,bottom}){
            p.line(velocity.x,y,velocity.x+velocity.w,y,y==mid?barGridColor:lineColor);
            p.text(expressionLabel(expressionAt(y)),{work.x,y-7,57,14},10,muted,false,2,false);
        }
        for(int beat=int(std::ceil(pianoStart));beat<pianoStart+pianoSpan;beat++){
            float x=velocity.x+(beat-pianoStart)*unit;
            if(beat%4==0||unit>=18)p.line(x,velocity.y,x,velocity.y+velocity.h,beat%4?lineColor:barGridColor);
        }
        auto clip=p.g.Save();p.g.SetClip(velocity.f(),CombineModeIntersect);
        for(int i=0;i<int(notes.size());i++){
            auto&n=notes[i];
            if(n.beat<pianoStart||n.beat>=pianoStart+pianoSpan)continue;
            float x=velocity.x+float(n.beat-pianoStart)*unit+2,y=expressionY(expressionRaw(n));
            auto c=noteSelection.count(i)?textColor:n.muted?muted:colors[n.channel%5];
            p.line(x,bipolar?mid:bottom,x,y,alpha(c,175),2);
            p.circle(x,y,2.4f,c);
        }
        if(changing&&drag.extra==25){
            float x=(float)clamp(gestureX,velocity.x,velocity.x+velocity.w);
            float y=(float)clamp(gestureY,top,bottom);
            p.line(dragStartX,dragStartY,x,y,crimson,1.5f);
            p.circle(dragStartX,dragStartY,3,textColor);p.circle(x,y,3,textColor);
        }
        p.g.Restore(clip);
    }
    void startExpressionRamp(const std::vector<Note>&notes,float x,float y){
        pianoRamp.clear();
        float unit=piano.w/(float)pianoSpan;
        for(int i=0;i<int(notes.size());i++){
            const auto&n=notes[i];
            if(n.beat<pianoStart||n.beat>=pianoStart+pianoSpan||(!noteSelection.empty()&&!noteSelection.count(i)))continue;
            pianoRamp.push_back({i,velocity.x+float(n.beat-pianoStart)*unit+2,expressionRaw(n)});
        }
        if(pianoRamp.empty())return;
        dragStartX=gestureX=x;dragStartY=gestureY=(float)clamp(y,velocity.y+5,velocity.y+velocity.h-5);
        pianoRampHistory=false;
        drag={None,velocity,selected,25};editGesture=true;
        SetCapture(window);InvalidateRect(window,nullptr,FALSE);
    }
    void drawExpressionRamp(std::vector<Note>&notes,float x,float y){
        x=(float)clamp(x,velocity.x,velocity.x+velocity.w);
        y=(float)clamp(y,velocity.y+5,velocity.y+velocity.h-5);
        float dx=x-dragStartX;
        bool modifiedValues=false;
        for(const auto&item:pianoRamp){
            if(item.index>=int(notes.size()))continue;
            auto&n=notes[item.index];
            float value=item.original;
            if(std::abs(dx)>=2&&item.x>=std::min(dragStartX,x)-2&&item.x<=std::max(dragStartX,x)+2){
                float at=(float)clamp((item.x-dragStartX)/dx,0,1);
                value=expressionAt(dragStartY+at*(y-dragStartY));
            }
            if(value==expressionRaw(n))continue;
            if(!pianoRampHistory){history();pianoRampHistory=true;}
            setExpressionRaw(n,value);modifiedValues=true;
        }
        if(modifiedValues)changed();else InvalidateRect(window,nullptr,FALSE);
    }
    void snapMenu(){bool pianoMode=mode==1;double&step=pianoMode?pianoSnapStep:snapStep;bool&enabled=pianoMode?pianoSnapping:snapping;HMENU menu=CreatePopupMenu();const double steps[]={4,2,1,.5,.25,.125,.0625,1./3,1./6,1./12,.75,.375};const wchar_t*labels[]={L"Bar",L"Half bar",L"Beat / quarter note",L"1/8 note",L"1/16 note",L"1/32 note",L"1/64 note",L"1/8 triplet",L"1/16 triplet",L"1/32 triplet",L"1/8 dotted",L"1/16 dotted"};AppendMenuW(menu,MF_STRING|(!enabled?MF_CHECKED:0),100,L"None / free");for(int i=0;i<12;i++)AppendMenuW(menu,MF_STRING|(enabled&&std::abs(step-steps[i])<1e-8?MF_CHECKED:0),1+i,labels[i]);POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==100)enabled=false;else if(id>0&&id<=12){enabled=true;step=steps[id-1];}if(id){saveSettings();InvalidateRect(window,nullptr,FALSE);}}
    void stampMenu(){HMENU menu=CreatePopupMenu();const wchar_t*names[]={L"Major",L"Minor",L"Major 7",L"Minor 7",L"Dominant 7",L"Sus2",L"Sus4",L"Diminished",L"Augmented",L"Power / fifth",L"Major add9"};AppendMenuW(menu,MF_STRING,100,L"Одна нота / выключить Stamp");for(int i=0;i<11;i++)AppendMenuW(menu,MF_STRING,i+1,names[i]);POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id)chordStamp=id==100?-1:id-1;}
    void scaleMenu(){HMENU menu=CreatePopupMenu();const wchar_t*names[]={L"C",L"C#",L"D",L"D#",L"E",L"F",L"F#",L"G",L"G#",L"A",L"A#",L"B"};for(int i=0;i<12;i++){HMENU modes=CreatePopupMenu();for(int m=0;m<ScaleCount;m++)AppendMenuW(modes,MF_STRING|((scaleRoot==i&&scaleMode==m)?MF_CHECKED:0),1+i*ScaleCount+m,scaleLabel(m));AppendMenuW(menu,MF_POPUP|(i==scaleRoot?MF_CHECKED:0),(UINT_PTR)modes,names[i]);}AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,999,scaleHelpers?L"Выключить подсветку":L"Включить подсветку");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==999)scaleHelpers=!scaleHelpers;else if(id>0&&id<=12*ScaleCount){scaleRoot=(id-1)/ScaleCount;scaleMode=(id-1)%ScaleCount;scaleHelpers=true;}if(id){saveSettings();InvalidateRect(window,nullptr,FALSE);}}

    void applyNoteTool(NoteTool which,bool dialog=false){if(frozenSource())return;if(selected==MasterChannel)return;auto&t=channel(selected);NoteToolOptions options;options.grid=pianoSnapStep;options.root=scaleRoot;options.scale=scaleMode;options.seed=(uint32_t)GetTickCount64();if(which==NoteTool::Quantize&&dialog){auto text=TextPrompt::show(window,L"Quantize: сила 0–100%, swing 0–80%",L"100,0");if(!text)return;try{std::string value=utf8(*text);std::replace(value.begin(),value.end(),';',',');auto comma=value.find(',');options.strength=std::stod(value)/100;options.swing=comma==std::string::npos?0:std::stod(value.substr(comma+1))/100;}catch(...){notify(L"Пример: 100,25");return;}}
        else if(which==NoteTool::Strum||which==NoteTool::Humanize||which==NoteTool::RandomVelocity){auto text=TextPrompt::show(window,which==NoteTool::Strum?L"Strum: разнос нот в % шага":L"Humanize / Randomize: величина 0–100%",which==NoteTool::Strum?L"20":L"15");if(!text)return;try{options.amount=clamp(std::stod(*text)/100,0,1);}catch(...){return;}}
        try{auto processed=processNotes(editNotes(t),noteSelection,which,options,editLength(t));int untouched=0;if(!noteSelection.empty())for(int i=0;i<(int)editNotes(t).size();i++)if(!noteSelection.count(i))untouched++;history();editNotes(t)=std::move(processed);noteSelection.clear();for(int i=untouched;i<(int)editNotes(t).size();i++)noteSelection.insert(i);selectedNote=noteSelection.empty()?-1:*noteSelection.begin();changed();}catch(const std::exception&e){error(e.what());}}
    void pianoToolsMenu(){HMENU menu=CreatePopupMenu();const wchar_t*names[]={L"Quantize / Alt+Q",L"Humanize",L"Random velocity / Alt+R",L"Legato / Ctrl+L",L"Chop / Ctrl+U",L"Glue / Ctrl+G",L"Flip time / Alt+Y",L"Flip pitch",L"Strum / Alt+S",L"Arpeggiate / Alt+A",L"Fit to selected scale"};for(int i=0;i<11;i++)AppendMenuW(menu,MF_STRING,i+1,names[i]);
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        HMENU harmony=CreatePopupMenu();
        AppendMenuW(harmony,MF_STRING,200,d(L"Step up\tShift+Up",L"На ступень выше\tShift+Вверх").c_str());
        AppendMenuW(harmony,MF_STRING,201,d(L"Step down\tShift+Down",L"На ступень ниже\tShift+Вниз").c_str());
        AppendMenuW(harmony,MF_SEPARATOR,0,nullptr);
        AppendMenuW(harmony,MF_STRING,202,d(L"Add voice two steps above",L"Добавить голос на две ступени выше").c_str());
        AppendMenuW(harmony,MF_STRING,203,d(L"Add voice two steps below",L"Добавить голос на две ступени ниже").c_str());
        AppendMenuW(harmony,MF_STRING,204,d(L"Add voice four steps above",L"Добавить голос на четыре ступени выше").c_str());
        AppendMenuW(harmony,MF_STRING,205,d(L"Add voice four steps below",L"Добавить голос на четыре ступени ниже").c_str());
        AppendMenuW(harmony,MF_SEPARATOR,0,nullptr);
        AppendMenuW(harmony,MF_STRING,206,d(L"Select out-of-scale notes",L"Выделить ноты вне лада").c_str());
        AppendMenuW(menu,MF_POPUP,(UINT_PTR)harmony,(d(L"Harmony",L"Гармония")+L" · "+pianoScaleName()).c_str());
        AppendMenuW(menu,MF_STRING,100,L"Chord generator");
        AppendMenuW(menu,MF_STRING,101,L"Melody generator");
        POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);
        if(id==100||id==101)openGenerator(id==100?1:2);
        else if(id>0&&id<=11)applyNoteTool((NoteTool)(id-1),true);
        else if(id>=200&&id<=206&&selected!=MasterChannel){
            if(mode!=1||!editorVisible)showEditor(1);
            if(id==206)choosePianoRows(-1,false);
            else {const int steps[]={1,-1,2,-2,4,-4};pianoHarmony(steps[id-200],id>=202);}
        }
    }
    void editorMenu(){pianoToolsMenu();}
    void noteProperties(int index){if(frozenSource())return;auto&t=channel(selected);auto&notes=editNotes(t);if(index<0||index>=(int)notes.size())return;auto n=notes[index];auto value=TextPrompt::show(window,L"Нота: начало, длина, MIDI-нота, velocity 0–100, канал 1–16",number(n.beat,3)+L", "+number(n.length,3)+L", "+number(n.pitch)+L", "+number(n.velocity*100)+L", "+number(n.channel+1));if(!value)return;try{std::string text=utf8(*value);std::replace(text.begin(),text.end(),',',' ');std::istringstream input(text);int channel=1;double beat,length,pitch,velocity;if(!(input>>beat>>length>>pitch>>velocity))throw std::runtime_error("Enter five values separated by commas");input>>channel;history();auto&note=notes[index];note.beat=clamp(beat,0,editLength(t)-.001);note.length=clamp(length,.001,editLength(t)-note.beat);note.pitch=(int)clamp(pitch,0,127);note.velocity=(float)clamp(velocity/100,0,1);note.channel=(int)clamp(channel-1,0,15);changed();}catch(const std::exception&e){error(e.what());}}
    bool pianoInput(float x,float y,bool right,bool twice){if(frozenSource())return true;if(selected==MasterChannel)return false;auto&t=channel(selected);auto&notes=editNotes(t);if(Rect{work.x,piano.y,65,piano.h}.contains(x,y)){if(right){int pitch=pianoKeyboardPitch(x,y);if(pitch>=0)choosePianoRows(pitch,(GetKeyState(VK_SHIFT)&0x8000)!=0);}else{previewPitch=pianoKeyboardPitch(x,y);if(previewPitch<0)return true;previewTrack=selected;midi(0x90|(previewPitch<<8)|(100<<16));}return true;}
        if(pianoExpressionVisible&&velocity.contains(x,y)){
            if(right){startExpressionRamp(notes,x,y);return true;}
            // Chords share an onset. Prefer the selected voice first, then
            // whichever handle is closest vertically at the chosen onset.
            int nearest=-1;
            float bestX=10,bestY=0;
            for(int i=0;i<int(notes.size());i++){
                if(notes[i].beat<pianoStart||notes[i].beat>=pianoStart+pianoSpan)continue;
                float dx=std::abs(velocity.x+float(notes[i].beat-pianoStart)*piano.w/float(pianoSpan)+2-x);
                float dy=std::abs(expressionY(expressionRaw(notes[i]))-y);
                if(dx>bestX)continue;
                if(nearest>=0&&dx==bestX){
                    bool preferred=noteSelection.count(i),previous=noteSelection.count(nearest);
                    if(preferred!=previous?!preferred:dy>=bestY)continue;
                }
                bestX=dx;bestY=dy;nearest=i;
            }
            if(nearest<0)return true;
            if(!noteSelection.count(nearest))noteSelection={nearest};
            selectedNote=nearest;
            gestureNotes.clear();
            for(int i:noteSelection)if(i>=0&&i<int(notes.size()))gestureNotes.push_back({i,notes[i]});
            history();dragIndex=nearest;drag={None,velocity,selected,23};
            editGesture=true;gestureX=x;gestureY=y;SetCapture(window);pianoGesture(x,y);
            return true;
        }
        if(!piano.contains(x,y))return false;double beat=clamp(pianoBeat(x),0,255.99);int pitch=pianoPitch(y);editCursorBeat=quantize(beat);int found=-1;for(int i=(int)notes.size()-1;i>=0;i--)if(notes[i].pitch==pitch&&beat>=notes[i].beat&&beat<notes[i].beat+notes[i].length){found=i;break;}
        if(tool==2||boxSelectTool||(GetKeyState(VK_CONTROL)&0x8000)||((GetKeyState(VK_SHIFT)&0x8000)&&found<0)){boxSelectTool=false;if(found>=0&&(GetKeyState(VK_CONTROL)&0x8000)&&!(GetKeyState(VK_SHIFT)&0x8000)){if(noteSelection.count(found))noteSelection.erase(found);else noteSelection.insert(found);selectedNote=noteSelection.empty()?-1:*noteSelection.begin();InvalidateRect(window,nullptr,FALSE);return true;}selectionBase=(GetKeyState(VK_SHIFT)&0x8000)?noteSelection:std::set<int>{};noteSelection=selectionBase;selectedNote=noteSelection.empty()?-1:*noteSelection.begin();dragStartBeat=beat;oldPitch=pitch;drag={None,piano,selected,21};gestureX=x;gestureY=y;editGesture=true;SetCapture(window);InvalidateRect(window,nullptr,FALSE);return true;}
        if(right){if(found>=0){history();notes.erase(notes.begin()+found);noteSelection.clear();selectedNote=-1;changed();}return true;}
        if(tool==6){pianoStart=beat;pianoSpan=std::max(1.,pianoSpan*.5);InvalidateRect(window,nullptr,FALSE);return true;}if(tool==5){previewPitch=pitch;previewTrack=selected;midi(0x90|(pitch<<8)|(100<<16));return true;}
        if(found>=0){
            if(tool==7){history();notes.erase(notes.begin()+found);noteSelection.clear();selectedNote=-1;changed();return true;}
            if(twice){noteProperties(found);return true;}
            if(tool==4){history();notes[found].muted=!notes[found].muted;changed();return true;}
            if(tool==3){
                double cut=quantize(beat);auto n=notes[found];
                if(cut>n.beat+.001&&cut<n.beat+n.length-.001){
                    if(notes.size()>=100000){notify(L"Максимум 100000 нот в паттерне");return true;}
                    history();notes[found].length=cut-n.beat;n.length=n.beat+n.length-cut;n.beat=cut;
                    notes.push_back(n);changed();
                }
                return true;
            }
            if(!noteSelection.count(found))noteSelection={found};
            gestureNotes.clear();
            for(int i:noteSelection)if(i>=0&&i<int(notes.size()))gestureNotes.push_back({i,notes[i]});
            pianoDragRecorded=false;
            if(GetKeyState(VK_SHIFT)&0x8000){
                if(notes.size()+gestureNotes.size()>100000){notify(L"Максимум 100000 нот");return true;}
                history();pianoDragRecorded=true;
                noteSelection.clear();
                for(auto&item:gestureNotes){
                    int index=int(notes.size());
                    if(item.first==found)found=index;
                    noteSelection.insert(noteSelection.end(),index);notes.push_back(item.second);item.first=index;
                }
                changed();
            }
            selectedNote=dragIndex=found;oldBeat=notes[found].beat;oldPitch=notes[found].pitch;
            dragStartBeat=beat;dragStartY=y;
            // Keep a move target even on very short notes at low magnification.
            float lengthPx=float(notes[found].length/pianoSpan)*piano.w;
            float rightEdge=piano.x+float((oldBeat-pianoStart)/pianoSpan)*piano.w+lengthPx;
            resizeNote=x>rightEdge-std::min(9.f,lengthPx*.35f);
            drag={None,piano,selected,20};editGesture=true;SetCapture(window);
            InvalidateRect(window,nullptr,FALSE);return true;
        }
        if(tool==7||notes.size()>=99980)return true;history();pianoDragRecorded=true;double at=quantize(beat);extendPattern(project,selected,t.activePattern,at+lastNoteLength);auto chord=chordStamp<0?std::vector<int>{0}:chordIntervals(chordStamp);noteSelection.clear();for(int interval:chord)if(pitch+interval<=127){Note n{at,std::min(lastNoteLength,editLength(t)-at),pitch+interval,.75f};n.channel=noteChannel;noteSelection.insert((int)notes.size());notes.push_back(n);}selectedNote=dragIndex=*noteSelection.begin();gestureNotes.clear();for(int i:noteSelection)gestureNotes.push_back({i,notes[i]});if(t.clips.empty())t.clips.push_back({0,editLength(t),t.activePattern});dragStartBeat=beat;oldBeat=at;oldPitch=pitch;dragStartY=y;resizeNote=false;drag={None,piano,selected,tool==1?24:20};paintedCells={{(int)std::round(at/pianoSnapStep),pitch}};editGesture=true;SetCapture(window);previewPitch=pitch;previewTrack=selected;midi(0x90|(pitch<<8)|(90<<16));changed();return true;
    }
    void pianoGesture(float x,float y){auto&t=channel(drag.index);auto&notes=editNotes(t);double beat=clamp(pianoBeat(x),0,255.99);int pitch=pianoPitch(y);
        if(drag.extra==21){auto now=GetTickCount64();if(now-selectionScrollTime>70){if(y<piano.y+15)octave=(int)clamp(octave+1,0,128-pianoKeys);else if(y>piano.y+piano.h-15)octave=(int)clamp(octave-1,0,128-pianoKeys);if(x>piano.x+piano.w-14)pianoStart=clamp(pianoStart+pianoSpan*.025,0,std::max(0.,pianoTimelineLength()-pianoSpan));else if(x<piano.x+14)pianoStart=std::max(0.,pianoStart-pianoSpan*.025);selectionScrollTime=now;pitch=pianoPitch(y);beat=clamp(pianoBeat(x),0,editLength(t));}double first=std::min(beat,dragStartBeat),last=std::max(beat,dragStartBeat);int low=std::min(pitch,oldPitch),high=std::max(pitch,oldPitch);noteSelection=selectionBase;for(size_t i=0;i<notes.size();i++)if(notes[i].beat+notes[i].length>=first&&notes[i].beat<=last&&notes[i].pitch>=low&&notes[i].pitch<=high)noteSelection.insert((int)i);selectedNote=noteSelection.empty()?-1:*noteSelection.begin();InvalidateRect(window,nullptr,FALSE);return;}
        if(drag.extra==25){drawExpressionRamp(notes,x,y);return;}
        if(drag.extra==23){
            const auto value=expressionAt(y);
            for(auto&item:gestureNotes)if(item.first>=0&&item.first<int(notes.size()))setExpressionRaw(notes[item.first],value);
        }
        else if(drag.extra==24){double at=quantize(beat);auto cell=std::make_pair((int)std::round(at/pianoSnapStep),pitch);if(paintedCells.insert(cell).second&&notes.size()<100000){extendPattern(project,drag.index,t.activePattern,at+lastNoteLength);Note n{at,std::min(lastNoteLength,editLength(t)-at),pitch,.75f};n.channel=noteChannel;notes.push_back(n);}}
        else if(drag.extra==20){
            // Snap the distance, not absolute note onsets, so notes retain
            // their groove and tiny pointer jitter cannot shift notes left.
            double delta=beat-dragStartBeat;
            if(pianoSnapping&&!(GetKeyState(VK_MENU)&0x8000))delta=std::round(delta/pianoSnapStep)*pianoSnapStep;
            int pitchDelta=pitch-oldPitch;
            if(!resizeNote){
                double minimum=256,maximum=0;int low=127,high=0;
                for(auto&item:gestureNotes){
                    minimum=std::min(minimum,item.second.beat);maximum=std::max(maximum,item.second.beat+item.second.length);
                    low=std::min(low,item.second.pitch);high=std::max(high,item.second.pitch);
                }
                delta=clamp(delta,-minimum,256-maximum);pitchDelta=(int)clamp(pitchDelta,-low,127-high);
            }
            bool modifiedNotes=false;
            double end=0;
            for(auto&item:gestureNotes)if(item.first>=0&&item.first<int(notes.size())){
                auto&n=notes[item.first];const auto&initial=item.second;
                double nextBeat=resizeNote?initial.beat:initial.beat+delta;
                double nextLength=resizeNote&&delta!=0?clamp(initial.length+delta,1./128,256-initial.beat):initial.length;
                int nextPitch=resizeNote?initial.pitch:initial.pitch+pitchDelta;
                if(n.beat==nextBeat&&n.length==nextLength&&n.pitch==nextPitch)continue;
                if(!pianoDragRecorded){history();pianoDragRecorded=true;}
                n.beat=nextBeat;n.length=nextLength;n.pitch=nextPitch;
                if(resizeNote&&item.first==dragIndex)lastNoteLength=n.length;
                end=std::max(end,n.beat+n.length);modifiedNotes=true;
            }
            if(!modifiedNotes)return;
            if(end>editLength(t))extendPattern(project,drag.index,t.activePattern,end);
        }
        changed();
    }
    __attribute__((noinline)) void key(UINT key,bool down){
        if(down&&quickKey(key))return;
        if(key>=256)return;if(colorPaletteOpen){if(!down)return;if(key==VK_ESCAPE)colorPaletteOpen=false;else if(key==VK_LEFT)colorPaletteCursor=std::max(0,colorPaletteCursor-1);else if(key==VK_RIGHT)colorPaletteCursor=std::min(47,colorPaletteCursor+1);else if(key==VK_UP)colorPaletteCursor=std::max(0,colorPaletteCursor-12);else if(key==VK_DOWN)colorPaletteCursor=std::min(47,colorPaletteCursor+12);else if(key==VK_RETURN)choosePlaylistColor(paletteValue(colorPaletteCursor/12,colorPaletteCursor%12));InvalidateRect(window,nullptr,FALSE);return;}if(editGesture&&down&&key!=VK_ESCAPE)return;if(!down){if(keyPitch[key]>=0){midi(0x80|(keyPitch[key]<<8),keyTrack[key]);keyPitch[key]=-1;}return;}if(deskOpen){if(deskTab==6&&productionKey(key))return;if(key==VK_ESCAPE||key==VK_F12)closeDesk();else if(key==VK_TAB){deskTab=(deskTab+1)%6;deskPage=0;if(deskTab==1)initWarpDraft();}else if(key==VK_SPACE)action({Play,{}});else if(key==VK_UP||key==VK_DOWN){int delta=key==VK_UP?-1:1;auto select=[&](int&v,int count){v=(int)clamp(v+delta,0,std::max(0,count-1));deskPage=v/8;};if(deskTab==0)select(deskTempo,(int)project.tempoMap.size());if(deskTab==1)select(deskWarp,(int)warpDraft.warpPoints.size());if(deskTab==2)select(deskGroove,(int)project.grooves.size());if(deskTab==3)select(deskVersion,(int)project.versions.size());}else if(key==VK_LEFT||key==VK_RIGHT)deskPage=std::max(0,deskPage+(key==VK_LEFT?-1:1));else if(key==VK_DELETE){if(deskTab==0&&deskTempo>=0)deskAction(12);if(deskTab==1)deskAction(22);if(deskTab==2)deskAction(33);if(deskTab==3)deskAction(43);}InvalidateRect(window,nullptr,FALSE);return;}if(generatorOpen){if(key==VK_ESCAPE||key==VK_F12)closeGenerator();else if(key==VK_SPACE)auditionGenerator();else if(key=='R')generatorAction(5);else if(key==VK_RETURN)applyGenerator();InvalidateRect(window,nullptr,FALSE);return;}if(key==VK_F12){closeAllPanes();return;}if(exportBusy||exportSettingsOpen){if(key==VK_ESCAPE){if(exportBusy)exportControl.cancel=true;else exportSettingsOpen=false;}InvalidateRect(window,nullptr,FALSE);return;}bool control=GetKeyState(VK_CONTROL)&0x8000,shift=GetKeyState(VK_SHIFT)&0x8000,alt=GetKeyState(VK_MENU)&0x8000;
        if(key==VK_ESCAPE&&projectImporter.busy){projectImporter.cancel=true;return;}if(openMenu>=0){if(key==VK_ESCAPE)openMenu=-1;else if(key==VK_DOWN)menuSelection=(menuSelection+1)%(int)openCommands.size();else if(key==VK_UP)menuSelection=(menuSelection+(int)openCommands.size()-1)%(int)openCommands.size();else if(key==VK_RETURN)runCommand(openCommands[menuSelection].id);InvalidateRect(window,nullptr,FALSE);return;}if(settingsOpen){if(settingsTab==3){int kind=folderFocus;auto&roots=kind?pluginRoots:soundRoots;auto&index=folderSelected[kind];if(key==VK_TAB){folderFocus=1-folderFocus;InvalidateRect(window,nullptr,FALSE);return;}if(key==VK_UP||key==VK_DOWN||key==VK_PRIOR||key==VK_NEXT||key==VK_HOME||key==VK_END){int step=key==VK_PRIOR?-folderVisible:key==VK_NEXT?folderVisible:key==VK_UP?-1:1;index=key==VK_HOME?0:key==VK_END?(int)roots.size()-1:(int)clamp(index+step,0,std::max(0,(int)roots.size()-1));folderScroll[kind]=(int)clamp(folderScroll[kind],std::max(0,index-folderVisible+1),std::max(0,index));InvalidateRect(window,nullptr,FALSE);return;}if(key==VK_F2||key==VK_RETURN){folderAction(FolderEdit,kind);return;}if(key==VK_DELETE){folderAction(FolderRemove,kind);return;}}if(key==VK_ESCAPE||key==VK_F10){settingsOpen=false;saveSettings();InvalidateRect(window,nullptr,FALSE);}return;}
        if(browserKey(key,control,shift,alt))return;
        if(playlistMarkerKey(key,control,alt))return;
        if(key==VK_ESCAPE&&stemLabTab&&mode==4){closeStems();return;}if(key==VK_ESCAPE){if(editGesture&&drag.extra==41){gestureClips.clear();playlistClipEdit=PlaylistClipEdit::None;editGesture=false;ReleaseCapture();InvalidateRect(window,nullptr,FALSE);return;}if(editGesture){mouseUp();return;}closeCurrentPane();return;}
        if(!control&&!alt&&(key==VK_F5||key==VK_F6||key==VK_F7||key==VK_F9)){showEditor(key==VK_F5?0:key==VK_F6?2:key==VK_F7?1:3,true);return;}
        if(!control&&!alt&&key==VK_F8){if(leftPanelVisible&&browserVisible&&browserTab==2)closePane(5);else runCommand(45);return;}
        if(!control&&!alt&&key==VK_F10){runCommand(50);return;}
        if(!control&&!alt&&key==VK_F11){runCommand(83);return;}
        if(projectTreeKey(key))return;if(control&&shift&&key=='G'&&(mode==0||mode==3||browserTab==3)){newProjectFolder(-1,true);return;}if(key==VK_RETURN&&!control){toggleMaximize(maximizedPane>=0?maximizedPane:navigationFocus==1?5:navigationFocus==2?6:navigationFocus==3?7:mode);return;}
        if(key==VK_TAB&&!control&&!alt){const int order[]={0,2,1,3,4,7};int index=0;for(int i=0;i<6;i++)if(mode==order[i])index=i;showEditor(order[(index+(shift?5:1))%6]);return;}
        if(alt&&key==VK_F8){runCommand(46);return;}if(alt&&key=='I'){runCommand(84);return;}if(alt&&key=='O'){runCommand(85);return;}if(alt&&key=='D'){runCommand(86);return;}
        if(editorVisible&&mode==1&&navigationFocus==0&&shift&&!control&&!alt&&!noteSelection.empty()&&(key==VK_UP||key==VK_DOWN)){
            pianoHarmony(key==VK_UP?1:-1,false);return;
        }
        if(automationKey(key,control,alt))return;if(navigationKey(key,control,alt))return;
        if(alt&&mode!=1&&(key==VK_UP||key==VK_DOWN)){moveSelectedTrack(key==VK_UP?-1:1);return;}if(alt&&key==VK_DELETE){deleteTrack(selected);return;}if(alt&&key=='F'){showTopMenu(0);return;}
        if(mode==1&&selected!=MasterChannel&&channel(selected).frozen&&((control&&(key=='L'||key=='U'||key=='G'||key==VK_UP||key==VK_DOWN))||(!control&&(key==VK_UP||key==VK_DOWN)))){frozenSource();return;}if(control&&!shift&&(mode==3||navigationFocus==4)&&(key=='C'||key=='V')){if(key=='C')copyMixerSettings(selected);else pasteMixerSettings(selected);return;}if(control&&!shift&&mode==0&&playlistTracksFocused&&(key=='C'||key=='X'||key=='V')){if(key=='V')pastePlaylistTrack();else copyPlaylistTrack(selected,key=='X');return;}if(control){if(key=='S'){runCommand(shift?4:3);return;}if(key=='C'&&shift){duplicateTrack();return;}if(key=='O'){open();return;}if(key=='N'){runCommand(shift?1:7);return;}if(key=='Z'){undo(shift&&!alt);return;}if(key=='Y'){undo(true);undoToggleRedo=false;return;}if(key=='R'){exportOptions.format=shift?AudioFormat::Mp3:AudioFormat::Wav;exportAudio();if(shift)exportOptions.rate=std::min(48000,exportOptions.rate);return;}if(key=='M'&&shift){exportMidi();return;}if(key=='M'&&(!editorVisible||mode!=1)){engine.metronome=!engine.metronome;return;}if(key=='M'&&editorVisible&&mode==1){importPatternMidi();return;}if(key==VK_DELETE&&mode==4){audioEditCommand(1);return;}if(key=='P'){countInMidi=!countInMidi;return;}if(key=='T'){typingPiano=!typingPiano;saveSettings();return;}if(key=='H'){if(shift)restorePanels();else engine.panic();return;}if(key=='E'){showEditor(4);InvalidateRect(window,nullptr,FALSE);return;}if(key=='D'){selectedMarker=-1;noteSelection.clear();clipSelection.clear();selectedNote=selectedClip=-1;InvalidateRect(window,nullptr,FALSE);return;}if(key==VK_SPACE){action({Play,{}});return;}if(!editorVisible)return;if(mode==1&&selected!=MasterChannel){if(key=='L'){applyNoteTool(NoteTool::Legato);return;}if(key=='U'){applyNoteTool(NoteTool::Chop);return;}if(key=='G'){applyNoteTool(NoteTool::Glue);return;}if(key==VK_UP||key==VK_DOWN){nudgePianoNotes(0,key==VK_UP?12:-12);return;}}editorCommand(key);return;}
        if(key==VK_F1){runCommand(70);return;}if(key==VK_F2){renameActive();return;}if(key==VK_F4){createPattern(false);return;}
        if(key==VK_ADD||key==VK_SUBTRACT||(key>=VK_NUMPAD1&&key<=VK_NUMPAD9)){choosePattern(key==VK_ADD?1:key==VK_SUBTRACT?-1:0,key>=VK_NUMPAD1&&key<=VK_NUMPAD9?(int)(key-VK_NUMPAD1):-1);return;}
        if(key==VK_MULTIPLY||key==VK_DIVIDE||key==VK_NUMPAD0){double beat=engine.beat.load();engine.seek=clamp(key==VK_MULTIPLY?(std::floor(beat/4)+1)*4:key==VK_DIVIDE?std::max(0.,(std::ceil(beat/4)-1)*4):beat+4,0,project.bars*4.);return;}
        if(shift&&key>='1'&&key<='5'&&(mode==0||mode==1)){double span=key=='1'?4:key=='2'?16:key=='3'?32:project.bars*4.;double start=0;if(key=='5'){if(mode==0&&!clipSelection.empty()){start=16384;double end=0;for(auto index:clipSelection){auto&c=project.tracks[index.first].clips[index.second];start=std::min(start,c.beat);end=std::max(end,c.beat+c.length);}span=std::max(1.,end-start);}else if(mode==1&&selected!=MasterChannel&&!noteSelection.empty()){start=256;double end=0;for(int i:noteSelection)if(i<(int)editNotes(channel(selected)).size()){auto&n=editNotes(channel(selected))[i];start=std::min(start,n.beat);end=std::max(end,n.beat+n.length);}span=std::max(1.,end-start);}}
            if(mode==0){viewStart=start;visibleBars=clamp(span/4,.25,256);}else{pianoStart=start;pianoSpan=clamp(span,1,256);}InvalidateRect(window,nullptr,FALSE);return;}
        if(key==VK_SPACE){action({Play,{}});return;}else if(key==VK_HOME){engine.seek=0;return;}else if(key==VK_END){engine.seek=project.bars*4.;return;}
        else if(key==VK_BACK){if(mode==1)pianoSnapping=!pianoSnapping;else snapping=!snapping;saveSettings();InvalidateRect(window,nullptr,FALSE);return;}
        else if(key==VK_PRIOR||key==VK_NEXT){if(mode==1)pianoSpan=clamp(pianoSpan*(key==VK_PRIOR?.5:2),1,256);else visibleBars=clamp(visibleBars*(key==VK_PRIOR?.5:2),.25,256);}
        else if(key==VK_DELETE&&editorVisible){if(focusedSourceTrack>=0&&hasTrackSource(focusedSourceTrack)){removeTrackSource(focusedSourceTrack);return;}if(routingFocused&&sidechainSend(sidechainFocusSource,sidechainFocusSlot)){auto candidate=project;auto&sends=candidate.tracks[sidechainFocusSource].sends;sends.erase(sends.begin()+sidechainFocusSlot);applyRouting(candidate);routingFocused=false;return;}if(focusedFxTrack>=0&&focusedFxSlot>=0&&pluginExists(focusedFxTrack,focusedFxSlot)){editPlugin({RemovePlugin,{},focusedFxTrack,focusedFxSlot});focusedFxTrack=focusedFxSlot=-1;return;}if((mode==0&&playlistTracksFocused)||mode==3){deleteSelectedTracks();return;}if(mode==4){audioEditCommand(2);return;}if(mode==0){eraseSelectedClips();return;}if(mode==1)eraseSelectedNotes();return;}
        else if(mode==4&&alt&&key=='V'){audioEditCommand(13);return;}
        else if(mode==1&&alt&&key!=VK_LEFT&&key!=VK_RIGHT&&key!=VK_UP&&key!=VK_DOWN){if(key=='A')applyNoteTool(NoteTool::Arpeggiate);else if(key=='Q')applyNoteTool(NoteTool::Quantize,true);else if(key=='R')applyNoteTool(NoteTool::RandomVelocity,true);else if(key=='S')applyNoteTool(NoteTool::Strum,true);else if(key=='Y')applyNoteTool(NoteTool::FlipTime);else if(key=='V'){ghosts=!ghosts;saveSettings();}else if(key=='B'){scaleHelpers=!scaleHelpers;saveSettings();}else if(key=='U')applyNoteTool(NoteTool::Chop);else if(key=='M')muteSelection(!shift);InvalidateRect(window,nullptr,FALSE);return;}
        else if(alt&&key=='M'&&mode==0){muteSelection(!shift);return;}else if(alt&&key=='T'){addMarker();return;}
        else if(mode==1&&selected!=MasterChannel&&(key==VK_UP||key==VK_DOWN||key==VK_LEFT||key==VK_RIGHT)){
            if(!noteSelection.empty()){
                if(key==VK_LEFT||key==VK_RIGHT)nudgePianoNotes((key==VK_LEFT?-1:1)*(alt?pianoSnapStep/8:pianoSnapStep),0);
                else nudgePianoNotes(0,key==VK_UP?1:-1);
            }
            return;
        }
        else if(shift&&key=='I'&&editorVisible&&mode==1&&selected!=MasterChannel){auto&notes=editNotes(channel(selected));for(int i=0;i<(int)notes.size();i++)if(!noteSelection.erase(i))noteSelection.insert(i);selectedNote=noteSelection.empty()?-1:*noteSelection.begin();InvalidateRect(window,nullptr,FALSE);return;}
        else if(!typingPiano){if(key=='F'&&mode==1){noteProperty=(noteProperty+1)%4;InvalidateRect(window,nullptr,FALSE);return;}if(key=='L'){action({PatternPlayback,{}});return;}if(key=='R'){action({Record,{}});return;}if(mode==0||mode==1){const std::string keys="P BECTYZ";int selectedTool=key=='P'?0:key=='B'?1:key=='E'?2:key=='C'?3:key=='T'?4:key=='Y'?5:key=='Z'?6:key=='D'?7:-1;if(selectedTool>=0)tool=selectedTool;else if(key==VK_INSERT&&mode==0)sliceAtCursor();}if(key==VK_ADD)createPattern(false);}
        else{if(keyPitch[key]>=0)return;const std::string keys="ZSXDCVGBHNJMQ2W3ER5T6Y7U";auto i=keys.find((char)key);if(i!=std::string::npos){int pitch=60+(int)i;keyPitch[key]=pitch;keyTrack[key]=liveTrack.load();midi(0x90|(pitch<<8)|(96<<16));}}
        InvalidateRect(window,nullptr,FALSE);
    }
