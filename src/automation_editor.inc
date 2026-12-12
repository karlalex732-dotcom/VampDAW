    void normalizeAutomationView(){automationSpan=clamp(automationSpan,1,std::max(1.,project.bars*4.));automationStart=clamp(automationStart,0,std::max(0.,project.bars*4.-automationSpan));}
    void automationToolbar(Painter&p,float x,float y,float w,bool compact=false){
        const wchar_t*tools[]={L"Point",L"Draw",L"Line",L"Erase"};float bw=compact?42.f:59.f;
        for(int i=0;i<4;i++)button(p,tools[i],{x+i*(bw+3),y,bw,23},AutoTool,automationTool==i,i);
        float at=x+4*(bw+3);button(p,(automationGrid>=4?std::wstring(L"1 bar"):L"1/"+number(4/automationGrid))+L" ▾",{at,y,60,23},AutoGrid);at+=64;
        button(p,L"Quantize",{at,y,compact?63.f:76.f,23},AutoQuantize);at+=compact?68:82;
        scalar(p,{at,y-4,std::max(64.f,std::min(115.f,x+w-at)),30},4,automationStrength,L"Strength "+number(automationStrength*100)+L"%");
    }
    void automationReference(Painter&p,Rect r,double start,double span){
        if(selected==MasterChannel)return;auto&t=channel(selected);auto clock=songClock(project);auto state=p.g.Save();p.g.SetClip(r.f(),CombineModeIntersect);
        int low=127,high=0;for(auto&c:t.clips)if(c.beat+c.length>=start&&c.beat<=start+span&&!clipAudio(t,c))for(auto&n:patternNotes(t,c.pattern)){low=std::min(low,n.pitch);high=std::max(high,n.pitch);}if(high<low){low=48;high=72;}
        for(auto&c:t.clips){if(c.beat+c.length<start||c.beat>start+span)continue;float x=r.x+(float)((c.beat-start)/span)*r.w,ww=(float)(c.length/span)*r.w;
            if(auto audio=clipAudio(t,c)){auto peaks=playlistWaveforms.get(audio,window);float center=r.y+r.h*.5f,amp=r.h*.43f;float scale=peaks&&peaks->peak>1e-9f?1/peaks->peak:1;for(float xx=std::max(x,r.x);xx<std::min(x+ww,r.x+r.w);xx+=2){double b=start+(xx-r.x)/r.w*span,b2=start+(xx+2-r.x)/r.w*span;double first=(c.offset+clock.duration(c.beat,b))*audio->rate,last=(c.offset+clock.duration(c.beat,b2))*audio->rate;if(c.warp){first=warpSourceAt(c,b-c.beat)*audio->rate;last=warpSourceAt(c,b2-c.beat)*audio->rate;}auto range=playlistWaveformRange(*audio,peaks.get(),first,last);if(range.valid)p.line(xx,center-range.high*scale*amp,xx,center-range.low*scale*amp,alpha(trackColor(selected),48),1.5f);}}
            else{double length=patternLength(t,c.pattern),first=c.beat-std::fmod(c.patternOffset,length);first+=std::max(0.,std::floor((start-first)/length))*length;for(double base=first;base<std::min(c.beat+c.length,start+span);base+=length)for(auto&n:patternNotes(t,c.pattern)){double a=std::max(c.beat,base+n.beat),b=std::min(c.beat+c.length,base+n.beat+n.length);if(b<start||a>start+span||b<=a)continue;float xx=r.x+(float)((a-start)/span)*r.w,yy=r.y+7+(high-n.pitch)/double(std::max(12,high-low+1))*(r.h-17);p.fill({xx,yy,std::max(1.f,(float)((b-a)/span)*r.w),std::max(2.f,r.h/48)},alpha(trackColor(selected),45),1);}}
        }p.g.Restore(state);
    }
    void automationCurve(Painter&p,Rect r,double start,double span,bool inlineView){
        auto points=automationPoints();auto&t=channel(selected);bool enabled=tempoAutomation||t.automationEnabled||points.empty();Color c=enabled?(tempoAutomation?Color(255,241,172,78):trackColor(selected)):muted;float baseline=points.empty()?automationBaseline():0;
        auto state=p.g.Save();p.g.SetClip(r.f(),CombineModeIntersect);if(inlineView)p.fill(r,alpha(panel,100));
        for(int i=0;i<=4;i++){float yy=automationValueY(r,1-i/4.f);p.line(r.x,yy,r.x+r.w,yy,alpha(lineColor,inlineView?100:180));}
        std::vector<PointF>curve;curve.reserve((size_t)(r.w/3+3));for(float x=0;x<r.w;x+=3)curve.emplace_back(r.x+x,automationValueY(r,points.empty()?baseline:automationAt(points,start+x/r.w*span)));curve.emplace_back(r.x+r.w,automationValueY(r,points.empty()?baseline:automationAt(points,start+span)));
        if(curve.size()>1){Pen pen(c,inlineView?2.f:2.2f);p.g.DrawLines(&pen,curve.data(),(INT)curve.size());}
        for(int i=0;i<(int)points.size();i++){auto&point=points[i];float xx=r.x+(float)((point.beat-start)/span)*r.w;if(xx<r.x||xx>r.x+r.w)continue;float yy=automationValueY(r,point.value);p.circle(xx,yy,i==automationPoint?5:3,c);if(i==automationPoint)p.circle(xx,yy,2,textColor);}
        if(inlineView&&r.h>=38){Rect label{r.x+6,r.y+r.h-18,std::min(r.w-12,480.f),16};p.fill(label,alpha(panel,220),3);p.text(tempoAutomation?L"TEMPO / BPM":vamp::wide(t.automationName),label,8,c,false,0,false);}
        p.g.Restore(state);
    }
    void automationEditor(Painter&p){
        normalizeAutomationView();auto&t=channel(selected);float x=work.x,y=work.y+31,w=work.w;
        button(p,L"Channel ▾",{x,y,110,24},AutomationChannel);button(p,tempoAutomation?L"TEMPO / BPM":vamp::wide(t.automationName)+L" ▾",{x+116,y,std::max(46.f,w-460),24},AutoTarget,true,selected);button(p,L"Last touched",{x+w-337,y,27,24},AutoLastTouched);
        button(p,L"Tempo",{x+w-302,y,70,24},AutoTempo,tempoAutomation);button(p,t.automationEnabled?L"Read":L"Off",{x+w-226,y,60,24},AutoEnable,t.automationEnabled);button(p,L"Clear",{x+w-160,y,64,24},ClearAuto);button(p,L"−",{x+w-90,y,38,24},AutomationZoom,false,-1);button(p,L"+",{x+w-46,y,38,24},AutomationZoom,false,1);
        automationToolbar(p,x,y+32,w);float laneRow=!tempoAutomation&&!t.automationLanes.empty()?29.f:0;if(laneRow){int count=std::min(3,(int)t.automationLanes.size());float cell=w/(count+1);button(p,vamp::wide(t.automationName),{x,y+65,cell-5,23},AutoTarget,true,selected);for(int i=0;i<count;i++)button(p,vamp::wide(t.automationLanes[i].name),{x+(i+1)*cell,y+65,cell-5,23},AutoLaneSelect,false,i);}
        automationPlot={x+46,work.y+111+laneRow,w-64,std::max(90.f,height-work.y-193-laneRow)};auto&r=automationPlot;p.fill(r,panel,5);paintSpaceBackdrop(p,r);automationReference(p,r,automationStart,automationSpan);
        double grid=automationGrid;while(grid/automationSpan*r.w<14)grid*=2;for(double b=std::ceil(automationStart/grid)*grid;b<=automationStart+automationSpan+1e-8;b+=grid){float xx=r.x+(float)((b-automationStart)/automationSpan)*r.w;bool bar=std::abs(b/4-std::round(b/4))<1e-7;p.line(xx,r.y,xx,r.y+r.h,alpha(lineColor,bar?255:110));if(bar)p.text(number(b/4+1),{xx+4,r.y-23,44,19},9,muted);}
        for(int i=0;i<=4;i++)p.text(tempoAutomation?number(tempoViewMax-(tempoViewMax-tempoViewMin)*i/4):number(100-i*25)+L"%",{x,automationValueY(r,1-i/4.f)-10,40,20},9,muted,false,2);
        automationCurve(p,r,automationStart,automationSpan,false);double b=engine.beat.load();if(b>=automationStart&&b<=automationStart+automationSpan){float xx=r.x+(float)((b-automationStart)/automationSpan)*r.w;p.line(xx,r.y-10,xx,r.y+r.h,textColor);}
        p.text(L"Drag points · Draw freely, then Quantize · Line: drag endpoints · Right mouse: erase · Delete: selected point",{x,height-54,w,20},9,muted);
    }
    bool automationInput(float x,float y,bool right){Rect r=mode==0?autoLane:automationPlot;if(!r.contains(x,y)||r.w<=0)return false;automationInlineGesture=mode==0;automationGesturePlot=r;automationGestureStart=mode==0?viewStart:automationStart;automationGestureSpan=mode==0?visibleBars*4:automationSpan;
        if(tempoAutomation){for(auto&t:project.tracks)if(t.frozen){notify(L"Unfreeze tracks before editing tempo");return true;}}
        history();automationGestureBefore=automationPoints();automationLastBeat=-1;automationPoint=-1;double nearest=81;
        if(!right&&automationTool==0)for(int i=0;i<(int)automationGestureBefore.size();i++){auto&point=automationGestureBefore[i];double xx=r.x+(point.beat-automationGestureStart)/automationGestureSpan*r.w,yy=automationValueY(r,point.value),d=(xx-x)*(xx-x)+(yy-y)*(yy-y);if(d<nearest){nearest=d;automationPoint=i;}}
        automationDragPoint=automationPoint;automationAnchorBeat=clamp(automationGestureStart+(x-r.x)/r.w*automationGestureSpan,0,project.bars*4.);automationAnchorValue=automationValueAtY(r,y);drag={None,r,selected,right||automationTool==3?10:9};editGesture=true;SetCapture(window);automationDrawPoint(x,y);return true;
    }
    void automationDrawPoint(float x,float y){if(!editGesture||drag.index!=selected)return;auto r=automationGesturePlot;double beat=clamp(automationGestureStart+(x-r.x)/r.w*automationGestureSpan,0,project.bars*4.);float value=automationValueAtY(r,y);auto points=automationPoints();double tolerance=automationGestureSpan/r.w*4;
        if(drag.extra==10){double lo=std::min(automationLastBeat<0?beat:automationLastBeat,beat)-tolerance,hi=std::max(automationLastBeat<0?beat:automationLastBeat,beat)+tolerance;points.erase(std::remove_if(points.begin(),points.end(),[&](auto&p){return p.beat>=lo&&p.beat<=hi;}),points.end());automationPoint=-1;}
        else if(automationTool==0){if(!(GetKeyState(VK_MENU)&0x8000))beat=std::round(beat/automationGrid)*automationGrid;beat=clamp(beat,0,project.bars*4.);points=automationGestureBefore;if(automationDragPoint>=0&&automationDragPoint<(int)points.size())points.erase(points.begin()+automationDragPoint);insertAutomationPoint(points,beat,value,tolerance*.2);automationPoint=-1;for(int i=0;i<(int)points.size();i++)if(std::abs(points[i].beat-beat)<tolerance){automationPoint=i;break;}}

        else if(automationTool==2){points=automationGestureBefore;double a=automationAnchorBeat,b=beat;if(!(GetKeyState(VK_MENU)&0x8000)){a=std::round(a/automationGrid)*automationGrid;b=std::round(b/automationGrid)*automationGrid;}points.erase(std::remove_if(points.begin(),points.end(),[&](auto&p){return p.beat>=std::min(a,b)&&p.beat<=std::max(a,b);}),points.end());insertAutomationPoint(points,a,automationAnchorValue);insertAutomationPoint(points,b,value);}
        else{double first=automationLastBeat<0?beat:automationLastBeat;float v=automationLastBeat<0?value:automationLastValue;points.erase(std::remove_if(points.begin(),points.end(),[&](auto&p){return p.beat>=std::min(first,beat)&&p.beat<=std::max(first,beat);}),points.end());insertAutomationPoint(points,first,v);insertAutomationPoint(points,beat,value,tolerance*.1);}
        if(tempoAutomation&&points.size()>2048){std::vector<vamp::Point>reduced;for(size_t i=0;i<points.size();i+=2)reduced.push_back(points[i]);points=std::move(reduced);}storeAutomation(std::move(points));automationLastBeat=beat;automationLastValue=value;
    }
    bool automationKey(UINT key,bool control,bool alt){if(!editorVisible||alt||!((mode==7&&navigationFocus==0)||(mode==0&&automationVisible&&navigationFocus==3)))return false;
        if(control&&key=='Q'){quantizeDrawnAutomation();return true;}if(mode==7&&!control&&(key==VK_LEFT||key==VK_RIGHT)){automationStart+=(key==VK_LEFT?-1:1)*automationSpan*.1;normalizeAutomationView();InvalidateRect(window,nullptr,FALSE);return true;}if(key==VK_PRIOR||key==VK_NEXT){automationSpan*=key==VK_PRIOR?.5:2;normalizeAutomationView();InvalidateRect(window,nullptr,FALSE);return true;}
        if(key!=VK_UP&&key!=VK_DOWN&&key!=VK_DELETE)return false;auto points=automationPoints();if(automationPoint>=0&&automationPoint<(int)points.size()){history();if(key==VK_DELETE){points.erase(points.begin()+automationPoint);automationPoint=-1;}else points[automationPoint].value=(float)clamp(points[automationPoint].value+(key==VK_UP?1:-1)*(control?.001:.01),0,1);storeAutomation(std::move(points));}return true;
    }

