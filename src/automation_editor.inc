    #include "automation_shapes.inc"
    void normalizeAutomationView(){
        automationSpan=clamp(automationSpan,1,std::max(1.,project.bars*4.));
        automationStart=clamp(automationStart,0,std::max(0.,project.bars*4.-automationSpan));
    }
    void automationToolbar(Painter&p,float x,float y,float w,bool compact=false){
        const wchar_t*tools[]={L"Point",L"Draw",L"Line",L"Erase"};
        const float gap=4,buttonWidth=compact?std::clamp((w-270)/4,24.f,36.f):40.f;
        float at=x;
        p.fill({x,y-1,4*buttonWidth+3*gap,25},alpha(raised,155),7);
        for(int i=0;i<4;i++){button(p,tools[i],{at,y,buttonWidth,23},AutoTool,automationTool==i,i);at+=buttonWidth+gap;}
        at+=5;
        auto division=automationGrid>=4?d(L"1 bar",L"1 такт"):std::abs(automationGrid-1./3)<1e-6?L"1/8 T":
            std::abs(automationGrid-1./6)<1e-6?L"1/16 T":L"1/"+number(4/automationGrid);
        button(p,division+L" ▾",{at,y,70,23},AutoGrid);at+=74;
        button(p,L"Quantize",{at,y,31,23},AutoQuantize);at+=38;
        const float sw=compact?76:98;
        p.fill({x+w-sw,y,sw,23},alpha(raised,200),6);
        button(p,d(L"Shapes ▾",L"Формы ▾"),{x+w-sw,y,sw,23},AutoShapes);
        float rail=std::min(124.f,x+w-sw-at-8);
        if(rail>=49){
            auto label=(rail<90?L"":d(L"Strength ",L"Сила "))+number(automationStrength*100)+L"%";
            scalar(p,{at,y-4,rail,30},4,automationStrength,label);
        }
    }
    // A pattern can repeat 65,536 times. Keep normal note rectangles at editing
    // scale, but query pitch ranges per screen column for very dense material.
    struct AutomationMidiPreview {
        struct Band {
            int low=128,high=-1;
            void add(Band b){low=std::min(low,b.low);high=std::max(high,b.high);}
        };
        Band pitches;
        const Note* source=nullptr;
        size_t count=0;
        double length=0,tail=0;
        static constexpr int bins=1024;
        std::vector<Band> cycle,carry;
        void prepare(const std::vector<Note>&notes,double beats){
            if(source==notes.data()&&count==notes.size()&&length==beats)return;
            source=notes.data();count=notes.size();tail=length=beats;
            pitches=Band{};cycle.clear();carry.clear();
            for(const auto&n:notes)if(!n.muted){
                pitches.add({n.pitch,n.pitch});
                tail=std::max(tail,n.beat+n.length);
            }
        }
        int bin(double beat,bool upper)const{
            double index=clamp(beat/length,0,1)*bins;
            return bins+int(upper?std::ceil(index):std::floor(index));
        }
        void indexNotes(const std::vector<Note>&notes){
            if(!cycle.empty())return;
            cycle.resize(2*bins);carry.resize(2*bins);
            auto insert=[&](std::vector<Band>&tree,double begin,double end,int pitch){
                for(int l=bin(begin,false),h=bin(end,true);l<h;l/=2,h/=2){
                    if(l&1)tree[l++].add({pitch,pitch});
                    if(h&1)tree[--h].add({pitch,pitch});
                }
            };
            for(const auto&n:notes)if(!n.muted){
                double end=n.beat+n.length;
                insert(cycle,n.beat,end,n.pitch);
                if(end>length)insert(carry,0,end-length,n.pitch);
            }
            // Propagate sustained notes to leaves, then reduce pitch extrema
            // up to the coarser levels used when zoomed out.
            for(auto*tree:{&cycle,&carry}){
                for(int i=2;i<2*bins;i++)(*tree)[i].add((*tree)[i/2]);
                for(int i=2*bins-1;i>1;i--)(*tree)[i/2].add((*tree)[i]);
            }
        }
        // Times are relative to the first cycle, including the clip's offset.
        Band column(double from,double to)const{
            Band result;
            auto gather=[&](double begin,double end,bool repeated){
                for(int l=bin(begin,false),h=bin(end,true);l<h;l/=2,h/=2){
                    if(l&1){result.add(cycle[l]);if(repeated)result.add(carry[l]);++l;}
                    if(h&1){--h;result.add(cycle[h]);if(repeated)result.add(carry[h]);}
                }
            };
            double phase=std::fmod(from,length),end=phase+(to-from);
            gather(phase,end,from>=length);
            if(end>length)gather(0,end-length,true);
            return result;
        }
    };
    std::map<int,AutomationMidiPreview> automationPreviews;
    uint64_t automationPreviewRevision=0,automationPreviewGeneration=0;
    int automationPreviewTrack=-1;
    void automationReference(Painter&p,Rect r,double start,double span){
        if(selected==MasterChannel||r.w<1||span<=0)return;
        if(automationPreviewTrack!=selected||automationPreviewRevision!=poolRevision||automationPreviewGeneration!=importGeneration){
            automationPreviews.clear();automationPreviewTrack=selected;
            automationPreviewRevision=poolRevision;automationPreviewGeneration=importGeneration;
        }
        auto&t=channel(selected);
        const auto&clock=displayClock();
        auto state=p.g.Save();p.g.SetClip(r.f(),CombineModeIntersect);
        int low=127,high=0;
        for(auto&c:t.clips)if(c.beat+c.length>start&&c.beat<start+span&&!clipAudio(t,c)&&!(c.warp&&c.warpAudio)){
            auto&preview=automationPreviews[c.pattern];
            preview.prepare(patternNotes(t,c.pattern),patternLength(t,c.pattern));
            low=std::min(low,preview.pitches.low);high=std::max(high,preview.pitches.high);
        }
        int detailBudget=std::max(2048,int(r.w*3)),columnBudget=int(r.w*8);
        const float pitchCenter=(high+low)*.5f;
        const float spacing=(r.h-35)/std::max(12,high-low+1);
        auto ink=blend(trackColor(selected),textColor,.26f);
        for(auto&c:t.clips){
            if(c.beat+c.length<=start||c.beat>=start+span)continue;
            float x=r.x+(float)((c.beat-start)/span)*r.w,ww=(float)(c.length/span)*r.w;
            p.line(x,r.y,x,r.y+10,alpha(ink,90),1.2f);
            if(auto audio=c.warp&&c.warpAudio?c.warpAudio:clipAudio(t,c)){
                auto peaks=playlistWaveforms.get(audio,window);
                float center=r.y+r.h*.5f,amp=r.h*.43f;
                float scale=peaks&&peaks->peak>1e-9f?1/peaks->peak:1;
                const float end=std::min(x+ww,r.x+r.w);
                for(float xx=std::max(x,r.x);xx<end;xx+=1.5f){
                    double b=start+(xx-r.x)/r.w*span,b2=start+(std::min(xx+1.5f,end)-r.x)/r.w*span;
                    double offset=c.warp&&c.warpAudio?0:c.offset;
                    double first=(offset+clock.duration(c.beat,b))*audio->rate,last=(offset+clock.duration(c.beat,b2))*audio->rate;
                    if(c.warp&&!c.warpAudio){first=warpSourceAt(c,b-c.beat)*audio->rate;last=warpSourceAt(c,b2-c.beat)*audio->rate;}
                    auto range=playlistWaveformRange(*audio,peaks.get(),first,last);
                    if(range.valid)p.line(xx,center-range.high*scale*amp,xx,center-range.low*scale*amp,alpha(ink,c.muted?21:63),1.45f);
                }
            }else{
                auto&preview=automationPreviews.at(c.pattern);
                if(preview.pitches.high<0||preview.length<=0||columnBudget<=0)continue;
                double length=preview.length,origin=c.beat-std::fmod(c.patternOffset,length);
                const auto&notes=patternNotes(t,c.pattern);
                const double begin=std::max(c.beat,start),end=std::min(c.beat+c.length,start+span);
                const double first=origin+std::max(0.,std::floor((begin-origin-preview.tail)/length)+1)*length;
                const double repeats=std::max(0.,std::ceil((end-first)/length));
                if(repeats*notes.size()>detailBudget||length/span*r.w<2){
                    preview.indexNotes(notes);
                    double step=span/r.w*1.5;
                    for(double beat=begin;beat<end&&columnBudget>0;beat+=step,--columnBudget){
                        auto band=preview.column(std::max(0.,beat-origin),std::min(end,beat+step)-origin);
                        if(band.high<0)continue;
                        float xx=r.x+float((beat-start)/span)*r.w;
                        float center=r.y+r.h*.5f+pitchCenter*spacing;
                        p.line(xx,center-band.high*spacing-1,xx,center-band.low*spacing+1,alpha(ink,c.muted?18:53),1.45f);
                    }
                    continue;
                }
                detailBudget-=int(repeats*notes.size());
                for(int k=0;k<int(repeats);k++)for(auto&n:notes){
                    if(n.muted)continue;
                    double base=first+k*length;
                    double a=std::max({start,c.beat,base+n.beat}),b=std::min({start+span,c.beat+c.length,base+n.beat+n.length});
                    if(b<=a)continue;
                    float xx=r.x+(float)((a-start)/span)*r.w,yy=r.y+r.h*.5f+(pitchCenter-n.pitch)*spacing;
                    float thick=std::clamp(spacing*.55f,1.5f,6.f);
                    const float lengthPx=std::max(1.f,(float)((b-a)/span)*r.w-1);
                    p.fill({xx,yy-thick*.5f,lengthPx,thick},alpha(ink,c.muted?18:53),lengthPx>5?1.5f:0.f);
                    if(lengthPx>7&&!c.muted)p.fill({xx,yy-thick*.5f,1.5f,thick},alpha(ink,98));
                }
            }
        }
        p.g.Restore(state);
    }
    void automationCurve(Painter&p,Rect r,double start,double span,bool inlineView){
        if(r.w<2||r.h<2||span<=0)return;
        auto&t=channel(selected);
        std::vector<pluto::Point> tempo;
        if(tempoAutomation)tempo=editorEnvelope();
        const auto&points=tempoAutomation?tempo:t.automation;
        bool enabled=tempoAutomation||(t.automationRead&&(t.automationEnabled||points.empty()));
        Color c=enabled?(tempoAutomation?rgbColor(0xffbb60):trackColor(selected)):muted;
        auto state=p.g.Save();p.g.SetClip(r.f(),CombineModeIntersect);
        if(inlineView)p.fill(r,alpha(panel,145));
        auto toX=[&](double beat){return r.x+float((beat-start)/span)*r.w;};
        auto toY=[&](float value){return automationValueY(r,value);};
        auto [a,b]=automationBounds();
        if(automationHasRange()&&b>start&&a<start+span){
            float left=std::max(r.x,toX(a)),right=std::min(r.x+r.w,toX(b));
            p.fill({left,r.y,right-left,r.h},alpha(c,10));
            p.fill({left,r.y,right-left,2},alpha(c,110));
            for(float pos:{toX(a),toX(b)})p.line(pos,r.y,pos,r.y+r.h,alpha(c,68));
        }
        int divisions=inlineView&&r.h<60?2:4;
        for(int i=0;i<=divisions;i++){
            float yy=toY(1-i/float(divisions));
            p.line(r.x,yy,r.x+r.w,yy,alpha(i*2==divisions?muted:lineColor,inlineView?75:i*2==divisions?112:158));
        }
        auto first=std::lower_bound(points.begin(),points.end(),start,[](auto&pt,double at){return pt.beat<at;});
        auto last=std::upper_bound(first,points.end(),start+span,[](double at,auto&pt){return at<pt.beat;});
        std::vector<PointF> curve;curve.reserve(std::min<size_t>(last-first,2*size_t(r.w))+4);
        curve.emplace_back(r.x,toY(automationLevel(points,start)));
        // A step change is vertical. Sparse automation passes through every
        // actual breakpoint; dense data retains both extremes per pixel.
        bool dense=last-first>r.w*3&&!tempoAutomation;
        for(auto it=first;it!=last;){
            float xx=toX(it->beat);
            if(dense){
                auto lo=it,hi=it;
                int bucket=int(xx);
                do{
                    if(it->value<lo->value)lo=it;
                    if(it->value>hi->value)hi=it;
                    ++it;
                }while(it!=last&&int(toX(it->beat))==bucket);
                if(hi<lo)std::swap(hi,lo);
                curve.emplace_back(xx,toY(lo->value));if(hi!=lo)curve.emplace_back(xx,toY(hi->value));
                continue;
            }
            if(tempoAutomation&&it!=points.begin()&&it->beat>start){
                const auto&previous=*(it-1);
                if(!displayClock().rampAt(previous.beat))curve.emplace_back(xx,toY(previous.value));
            }
            curve.emplace_back(xx,toY(it->value));++it;
        }
        curve.emplace_back(r.x+r.w,toY(automationLevel(points,start+span)));
        if(!points.empty()&&r.h>=32){
            curve.emplace_back(r.x+r.w,r.y+r.h);curve.emplace_back(r.x,r.y+r.h);
            LinearGradientBrush shade(PointF(r.x,r.y),PointF(r.x,r.y+r.h),
                alpha(c,inlineView?44:68),alpha(c,3));
            p.g.FillPolygon(&shade,curve.data(),(INT)curve.size());
            curve.resize(curve.size()-2);
        }
        if(!inlineView){
            Pen aura(alpha(c,39),6.f);p.g.DrawLines(&aura,curve.data(),(INT)curve.size());
        }
        Pen pen(c,inlineView?2.f:2.35f);p.g.DrawLines(&pen,curve.data(),(INT)curve.size());
        int nearest=-1;float distance=11*11;
        bool pointer=hoverMouseInside&&r.contains(gestureX,gestureY)&&!quickOpen&&!deskOpen&&!generatorOpen&&
            !settingsOpen&&!exportSettingsOpen&&openMenu<0&&!colorPaletteOpen;
        const bool dragging=editGesture&&(drag.extra==9||drag.extra==10);
        if(pointer&&!dragging)for(auto it=first;it!=last;++it){
            float dx=toX(it->beat)-gestureX,dy=toY(it->value)-gestureY;
            if(dx>11)break;
            if(float d2=dx*dx+dy*dy;d2<distance){distance=d2;nearest=int(it-points.begin());}
        }
        auto dot=[&](int i,bool active){
            if(i<0||i>=int(points.size()))return;
            float x=toX(points[i].beat),y=toY(points[i].value);
            if(x<r.x||x>r.x+r.w)return;
            float radius=active?5.5f:inlineView?3.2f:4.2f;
            if(active)p.circle(x,y,9,alpha(c,66));
            p.circle(x,y,radius,bg);p.circle(x,y,radius-1,active?textColor:c);
            if(!active&&r.h>45)p.circle(x,y,radius-2.5f,bg);
        };
        float lastX=r.x-10;
        if(!dense)for(auto it=first;it!=last;++it){
            float x=toX(it->beat);int i=int(it-points.begin());
            if(i==automationPoint||i==nearest||x-lastX<7)continue;
            dot(i,false);lastX=x;
        }
        dot(automationPoint,true);if(nearest!=automationPoint)dot(nearest,true);
        const int focus=nearest>=0?nearest:automationPoint;
        bool focused=focus>=0&&focus<int(points.size());
        const bool drawing=dragging&&drag.extra!=10&&automationLastBeat>=0;
        if((focused||drawing)&&r.h>=33){
            double beat=focused?points[focus].beat:automationLastBeat;
            float value=focused?points[focus].value:automationLevel(points,beat),x=toX(beat),y=toY(value);
            if(x>=r.x&&x<=r.x+r.w){
                auto label=automationPosition(beat)+L"   "+automationUnits(value);
                float width=std::min(r.w-4,p.labelWidth(label,11)+24);
                Rect badge{(float)clamp(x-width*.5f,r.x+2,r.x+r.w-width-2),y-r.y>=35?y-32:y+10,width,22};
                badge.y=(float)clamp(badge.y,r.y+1,r.y+r.h-23);
                if(std::abs(badge.y+11-y)<16)badge.x=x+width+12<r.x+r.w?x+10:x-width-10;
                if(badge.x>=r.x&&badge.x+width<=r.x+r.w){
                    p.fill(badge,alpha(bg,243),6);
                    p.text(label,badge,11,c,false,1,false);
                }
            }
        }
        p.g.Restore(state);
    }
    void automationEditor(Painter&p){
        normalizeAutomationView();auto&t=channel(selected);
        const float x=work.x,y=work.y,w=work.w;
        const Color tone=tempoAutomation?rgbColor(0xffbb60):trackColor(selected);
        const auto&clock=displayClock();
        const double current=engine.beat.load();
        const float level=automationLevel(t.automation,current);
        const bool reading=tempoAutomation||(t.automationRead&&t.automationEnabled&&!t.automation.empty());
        const float contentRight=editorHeaderRight();
        const float meterWidth=std::min(w*.23f,150.f);
        const float focusRight=contentRight-133-meterWidth;
        p.fill({x,y+3,3,18},tone,1);
        p.text(selected==MasterChannel?d(L"Master",L"Мастер"):number(selected+1)+L"   "+pluto::wide(t.name),
               {x+12,y,focusRight-x-20,24},15,textColor,true,0,false);
        p.fill({focusRight,y+10,meterWidth,4},lineColor,2);
        if(level>0)p.fill({focusRight,y+10,meterWidth*level,4},tone,2);
        p.circle(focusRight+meterWidth*level,y+12,3.3f,textColor);
        p.text(automationUnits(level),{contentRight-121,y,107,24},13,reading?tone:muted,true,2,false);
        float at=y+33;
        button(p,L"Channel ▾",{x,at,100,24},AutomationChannel);
        button(p,tempoAutomation?L"TEMPO / BPM":pluto::wide(t.automationName)+L" ▾",{x+105,at,w-405,24},AutoTarget,true,selected,tone);
        button(p,L"Last touched",{x+w-294,at,30,24},AutoLastTouched);
        button(p,L"Tempo",{x+w-256,at,35,24},AutoTempo,tempoAutomation);
        if(!tempoAutomation){
            if(!t.automationRead)button(p,d(L"Read off",L"Авто выкл."),{x+w-214,at,75,24},ChannelAutomation,false,selected);
            else button(p,t.automationEnabled?L"Read":L"Off",{x+w-214,at,75,24},AutoEnable,t.automationEnabled);
        }
        button(p,L"Clear",{x+w-132,at,32,24},ClearAuto);
        p.line(x+w-92,at+4,x+w-92,at+20,alpha(muted,75));
        button(p,L"−",{x+w-84,at,38,24},AutomationZoom,false,-1);
        button(p,L"+",{x+w-41,at,38,24},AutomationZoom,false,1);
        automationToolbar(p,x,y+67,w);
        float laneRow=!tempoAutomation&&!t.automationLanes.empty()?30.f:0;
        if(laneRow){
            int count=std::min(3,(int)t.automationLanes.size());float cell=w/(count+1);
            button(p,pluto::wide(t.automationName),{x,y+99,cell-5,23},AutoTarget,true,selected);
            for(int i=0;i<count;i++)button(p,pluto::wide(t.automationLanes[i].name),
                {x+(i+1)*cell,y+99,cell-5,23},AutoLaneSelect,false,i);
        }
        const float top=work.y+123+laneRow;
        automationPlot={x+52,top,w-64,std::max(90.f,height-top-82)};
        auto&r=automationPlot;
        p.fill({r.x-1,r.y-1,r.w+2,r.h+2},lineColor,6);
        p.fill(r,blend(panel,bg,.46f),5);paintSpaceBackdrop(p,r);
        auto ruler=playlistRuler(automationStart,automationSpan,r.w,automationGrid,clock);
        double grid=automationGrid;
        if(grid<=0||!std::isfinite(grid))grid=.25;
        while(grid/automationSpan*r.w<14)grid*=2;
        for(double b=std::ceil(automationStart/grid)*grid;b<=automationStart+automationSpan+1e-8;b+=grid){
            float xx=r.x+float((b-automationStart)/automationSpan)*r.w;
            p.line(xx,r.y,xx,r.y+r.h,alpha(lineColor,112));
        }
        float nextLabel=r.x;
        for(auto&label:ruler.labels){
            float xx=r.x+float((label.beat-automationStart)/automationSpan)*r.w;
            bool bar=std::abs(label.beat-clock.barStart(label.beat))<1e-7;
            p.line(xx,r.y-5,xx,r.y+r.h,alpha(bar?muted:lineColor,bar?73:175));
            if(xx<nextLabel-.5f)continue;
            const float length=p.labelWidth(label.text,11)+6;
            if(xx+length>r.x+r.w+1)continue;
            p.text(label.text,{xx+2,r.y-25,length,19},11,bar?textColor:muted,false,0,false);
            nextLabel=xx+length+9;
        }
        for(int i=0;i<=4;i++)p.text(automationUnits(1-i/4.f,true),{x,automationValueY(r,1-i/4.f)-10,44,20},11,muted,false,2,false);
        automationReference(p,r,automationStart,automationSpan);
        if(current>=automationStart&&current<=automationStart+automationSpan){
            float xx=r.x+float((current-automationStart)/automationSpan)*r.w;
            p.line(xx,r.y-6,xx,r.y+r.h,alpha(textColor,180),1.2f);
            p.circle(xx,r.y-4,2.4f,textColor);
        }
        automationCurve(p,r,automationStart,automationSpan,false);
        auto help=automationTool==0?
            d(L"Drag a point    ·    Ctrl  fine value    ·    Alt  free timing    ·    Right-click  erase",
              L"Тяни точку    ·    Ctrl  точно    ·    Alt  без сетки    ·    ПКМ  стереть"):
            automationTool==1?d(L"Draw freely    ·    Ctrl + Q  quantize    ·    Right-click  erase",
                                L"Рисуй от руки    ·    Ctrl + Q  квантизация    ·    ПКМ  стереть"):
            automationTool==2?d(L"Drag to set the ends of the line    ·    Alt  free timing",
                                L"Потяни, чтобы задать прямую    ·    Alt  без сетки"):
                              d(L"Drag over the points you want to erase",L"Проведи по точкам, которые хочешь стереть");
        p.text(ui::displayKeys(help),{x,height-54,w-170,20},11,muted,false,0,false);
        p.text(automationHasRange()?d(L"Shapes · Playlist range",L"Формы · Диапазон"):d(L"Shapes · Visible range",L"Формы · Видимая область"),
               {x+w-165,height-54,165,20},11,automationHasRange()?tone:muted,false,2,false);
    }
    bool automationInput(float x,float y,bool right){
        Rect r=mode==0?autoLane:automationPlot;
        if(!r.contains(x,y)||r.w<=0||r.h<=0)return false;
        if(!automationCanEdit())return true;
        automationInlineGesture=mode==0;automationGesturePlot=r;
        automationGestureStart=mode==0?viewStart:automationStart;
        automationGestureSpan=mode==0?visibleBars*4:automationSpan;
        automationGestureBefore=editorEnvelope();
        automationTempoBefore.clear();
        if(tempoAutomation)automationTempoBefore=project.tempoMap;
        automationHistorySaved=false;automationLastBeat=-1;automationPoint=-1;
        automationDownX=x;automationDownY=y;
        double nearest=11*11;
        if(!right&&automationTool==0)for(int i=0;i<(int)automationGestureBefore.size();i++){
            auto&point=automationGestureBefore[i];
            double xx=r.x+(point.beat-automationGestureStart)/automationGestureSpan*r.w;
            if(xx<r.x||xx>r.x+r.w)continue;
            double yy=automationValueY(r,point.value),dist=(xx-x)*(xx-x)+(yy-y)*(yy-y);
            if(dist<nearest){nearest=dist;automationPoint=i;}
        }
        automationDragPoint=automationPoint;
        automationAnchorBeat=clamp(automationGestureStart+(x-r.x)/r.w*automationGestureSpan,0,project.bars*4.);
        automationAnchorValue=automationValueAtY(r,y);
        drag={None,r,selected,right||automationTool==3?10:9};editGesture=true;SetCapture(window);
        if(automationDragPoint<0)automationDrawPoint(x,y);
        else InvalidateRect(window,nullptr,FALSE);
        return true;
    }
    void automationDrawPoint(float x,float y){
        if(!editGesture||drag.index!=selected)return;
        auto r=automationGesturePlot;
        const double end=project.bars*4.;
        double beat=clamp(automationGestureStart+(x-r.x)/r.w*automationGestureSpan,0,end);
        float value=automationValueAtY(r,y);
        const double tolerance=automationGestureSpan/r.w*4;
        const bool freeTime=GetKeyState(VK_MENU)&0x8000;
        auto snap=[&](double b){return freeTime?clamp(b,0,end):clamp(std::round(b/automationGrid)*automationGrid,0,end);};
        auto points=drag.extra!=10&&(automationTool==0||automationTool==2)?automationGestureBefore:editorEnvelope();
        if(drag.extra==10){
            double lo=std::min(automationLastBeat<0?beat:automationLastBeat,beat)-tolerance;
            double hi=std::max(automationLastBeat<0?beat:automationLastBeat,beat)+tolerance;
            points.erase(std::remove_if(points.begin(),points.end(),[&](auto&p){return p.beat>=lo&&p.beat<=hi;}),points.end());
            automationPoint=-1;
        }else if(automationTool==0){
            beat=snap(beat);
            if(automationDragPoint>=0&&automationDragPoint<(int)points.size()){
                const auto before=points[automationDragPoint];
                const float dx=x-automationDownX,dy=y-automationDownY;
                if(!automationHistorySaved&&dx*dx+dy*dy<4)return;
                const bool fine=GetKeyState(VK_CONTROL)&0x8000;
                if(fine||std::abs(dx)<2)beat=before.beat;
                else beat=snap(before.beat+dx/r.w*automationGestureSpan);
                const float h=std::max(1.f,r.h-2*std::min(6.f,r.h*.2f));
                value=(float)clamp(before.value-dy/h*(fine?.1:1.),0,1);
                points.erase(points.begin()+automationDragPoint);
            }
            insertAutomationPoint(points,beat,value);
            auto it=std::lower_bound(points.begin(),points.end(),beat-1e-8,[](auto&pt,double b){return pt.beat<b;});
            automationPoint=it==points.end()?-1:int(it-points.begin());
        }else if(automationTool==2){
            double a=snap(automationAnchorBeat),b=snap(beat);
            points.erase(std::remove_if(points.begin(),points.end(),[&](auto&p){return p.beat>=std::min(a,b)&&p.beat<=std::max(a,b);}),points.end());
            insertAutomationPoint(points,a,automationAnchorValue);insertAutomationPoint(points,b,value);beat=b;
        }else{
            double first=automationLastBeat<0?beat:automationLastBeat;
            float v=automationLastBeat<0?value:automationLastValue;
            points.erase(std::remove_if(points.begin(),points.end(),[&](auto&p){return p.beat>=std::min(first,beat)&&p.beat<=std::max(first,beat);}),points.end());
            insertAutomationPoint(points,first,v);insertAutomationPoint(points,beat,value,tolerance*.1);
        }
        automationLastBeat=beat;automationLastValue=value;
        commitEnvelope(std::move(points),true);
    }
    bool automationKey(UINT key,bool control,bool alt){
        if(!editorVisible||alt||!((mode==7&&navigationFocus==0)||(mode==0&&automationVisible&&navigationFocus==3)))return false;
        if(control&&key=='Q'){automationAction({AutoQuantize,{}});return true;}
        if(mode==7&&!control&&(key==VK_LEFT||key==VK_RIGHT)){
            automationStart+=(key==VK_LEFT?-1:1)*automationSpan*.1;
            normalizeAutomationView();InvalidateRect(window,nullptr,FALSE);return true;
        }
        if(mode==7&&(key==VK_PRIOR||key==VK_NEXT)){
            automationSpan*=key==VK_PRIOR?.5:2;
            normalizeAutomationView();InvalidateRect(window,nullptr,FALSE);return true;
        }
        if(key!=VK_UP&&key!=VK_DOWN&&key!=VK_DELETE)return false;
        auto points=editorEnvelope();
        if(automationPoint>=0&&automationPoint<(int)points.size()&&automationCanEdit()){
            if(key==VK_DELETE){points.erase(points.begin()+automationPoint);automationPoint=-1;}
            else points[automationPoint].value=(float)clamp(points[automationPoint].value+(key==VK_UP?1:-1)*(control?.001:.01),0,1);
            commitEnvelope(std::move(points));
        }
        return true;
    }

