    // Layout shared by the transport, inspector and floating panels.
    void glassCard(Painter&p,Rect r,Color accent){
        if(r.w<8||r.h<8)return;
        // A single face and a fine warm bezel keep the cockpit treatment light.
        const Color brass=blend(Color(255,190,133,91),muted,.22f);
        GraphicsPath outline;
        ui::buttonPath(outline,{r.x+.5f,r.y+.5f,r.w-1,r.h-1},13.5f);
        SolidBrush face(panel);
        p.g.FillPath(&face,&outline);
        Pen edge(alpha(blend(lineColor,brass,.55f),205),1.f);
        p.g.DrawPath(&edge,&outline);
        const float h=std::min(86.f,r.h*.30f);
        LinearGradientBrush light(PointF(0,r.y+1),PointF(0,r.y+h+1),alpha(accent,21),alpha(accent,0));
        GraphicsPath path;
        ui::buttonPath(path,{r.x+1,r.y+1,r.w-2,h},12);
        p.g.FillPath(&light,&path);
        if(r.w>48){
            p.line(r.x+16,r.y+1.5f,r.x+r.w-16,r.y+1.5f,alpha(brass,110));
            p.line(r.x+16,r.y+r.h-1.5f,r.x+r.w-16,r.y+r.h-1.5f,alpha(brass,84));
        }
        if(r.w>=200&&r.h>=120){
            SolidBrush metal(blend(panel,brass,.52f));
            auto screw=[&](float x,float y){
                p.g.FillEllipse(&metal,x-2.f,y-2.f,4.f,4.f);
                p.line(x-1.f,y+.7f,x+1.f,y-.7f,alpha(bg,205),.7f);
            };
            screw(r.x+7.f,r.y+8);screw(r.x+r.w-7.f,r.y+8);
            screw(r.x+7.f,r.y+r.h-8);screw(r.x+r.w-7.f,r.y+r.h-8);
        }
    }
    void orbitBrand(Painter&p,float y){
        float cx=39,radius=transportCompact?15.f:19.f;
        auto state=p.g.Save();
        p.g.TranslateTransform(cx,y);p.g.RotateTransform(-21.f);
        Pen orbit(alpha(crimson,116),.92f);
        p.g.DrawEllipse(&orbit,-radius*1.50f,-radius*.57f,3*radius,1.14f*radius);
        p.circle(radius*1.43f,-radius*.17f,1.9f,crimson);
        p.g.Restore(state);
        p.bat(cx,y,radius/21.f,crimson);
        float x=76;
        for(wchar_t ch:std::wstring(L"PLUTO")){
            std::wstring letter(1,ch);const float size=transportCompact?17.f:19.f;
            const float wide=p.labelWidth(letter,size,true)+2;
            p.text(letter,{x,y-15,wide,30},size,textColor,true,1,false);x+=wide+2.f;
        }
    }
    void inspectorDetails(Painter&p,float x,float w,Color c,bool master){
        auto&t=channel(selected);
        auto title=master?d(L"OUTPUT",L"ВЫХОД"):t.bus?d(L"BUS ",L"ШИНА "):d(L"TRACK ",L"ДОРОЖКА ");
        if(!master)title+=(selected<9?L"0":L"")+number(selected+1);
        // A tiny orbit mark and two live level rails fit the existing header.
        p.circle(x+16,160,3,c);
        p.line(x+12,161.5f,x+20,158.5f,alpha(blend(c,textColor,.35f),160),.8f);
        p.text(title,{x+25,149,w-90,22},10,blend(c,textColor,.32f),true,0,false);
        if(w>140){
            const float levels[]={master?engine.masterPeakL.load():engine.peaksL[selected].load(),
                                  master?engine.masterPeakR.load():engine.peaksR[selected].load()};
            for(int ch=0;ch<2;ch++){
                const float y=155.f+ch*5.f,db=mixerDb(levels[ch]);
                const float width=38.f*mixerMeterPosition(db);
                p.fill({x+w-57,y,38,2},alpha(lineColor,200));
                if(width>0)p.fill({x+w-57,y,width,2},mixerSignalColor(db));
            }
        }
        const Color brass=blend(Color(255,190,133,91),muted,.22f);
        for(float y:{211.f,315.f,430.f,height-141}){
            p.line(x+14,y,x+w-14,y,alpha(blend(lineColor,brass,.20f),152));
            if(w>100)p.line(x+14,y,x+40,y,alpha(brass,112));
        }
        p.fill({x+11,438,w-22,31},blend(bg,panel,.45f),6);
        if(!master)return;
        // The master has no instrument. Use the same slot for its post-pan stereo signal.
        p.text(d(L"Output level",L"Уровень выхода"),{x+13,218,w-26,17},12,muted,false,0,false);
        for(int ch=0;ch<2;ch++){
            float y=240+ch*17.f,db=meterDisplay[MasterChannel][ch];
            p.text(ch?L"R":L"L",{x+13,y,16,16},11,muted,false,0,false);
            p.fill({x+30,y+6,w-96,4},lineColor,2);
            if(db> -60)p.fill({x+30,y+6,(w-96)*mixerMeterPosition(db),4},mixerSignalColor(db),2);
            p.text(db<=-90.f?L"−∞":number(db,1),{x+w-63,y,49,16},11,textColor,true,2,false);
        }
    }
    void transportMeters(Painter&p,Rect r){
        smoothMixerMeter(MasterChannel);
        const auto& level=meterDisplay[MasterChannel];
        const float high=std::max(level[0],level[1]);
        const float inner=r.w-60;

        for(int ch=0;ch<2;ch++){
            float y=r.y+r.h*.5f+(ch?2:-6),x=r.x+9;
            float w=inner*mixerMeterPosition(level[ch]);
            p.fill({x,y,inner,4},blend(lineColor,panel,.37f),2);
            float warn=inner*mixerMeterPosition(-6),clip=inner*mixerMeterPosition(0);
            if(w>0)p.fill({x,y,std::min(w,warn),4},crimson,1);
            if(w>warn)p.fill({x+warn,y,w-warn,4},mixerSignalColor(-6));
            if(w>=clip)p.fill({x+clip-3,y,3,4},mixerSignalColor(0));
            for(float frac:{.25f,.5f,.75f})p.line(x+inner*frac,y,x+inner*frac,y+4,alpha(bg,159));
        }
        p.text(high<=-90.f?L"−∞":number(high,1),{r.x+inner+12,r.y,44,r.h},12,high>=-6?mixerSignalColor(high):muted,true,1,false);
        addHit(Select,r,MasterChannel);
    }
    void quickButton(Painter&p,Rect r){
        auto state=buttonState(r);auto tone=blend(muted,textColor,.25f+.75f*state.hover);
        p.fill(r,blend(lineColor,crimson,.12f*state.hover),9);
        p.fill({r.x+1,r.y+1,r.w-2,r.h-2},blend(bg,raised,.43f+.4f*state.hover),8);
        ui::drawPreviewIcon(p.g,{r.x+5,r.y,26,r.h},ui::ButtonIcon::Search,RGB(tone.GetR(),tone.GetG(),tone.GetB()),16);
        p.text(d(L"Find",L"Найти"),{r.x+34,r.y,r.w-95,r.h},12,tone,false,0,false);
        p.fill({r.x+r.w-58,r.y+5,51,r.h-10},alpha(lineColor,130),5);
        p.text(ui::displayKeys(L"Ctrl+K"),{r.x+r.w-58,r.y+1,51,r.h-2},10,textColor,true,1,false);
        addHit(QuickFind,r);
    }
    static double wheelFactor(int delta){return std::pow(.8,clamp(delta/double(WHEEL_DELTA),-8.,8.));}
    static void zoomTimelineAt(float x,Rect plot,double&start,double&span,double total,double low,double high,int delta){
        if(plot.w<=0||total<=0||span<=0)return;
        double anchor=clamp((x-plot.x)/plot.w,0,1);
        double next=clamp(span*wheelFactor(delta),low,std::max(low,high));
        start=clamp(start+anchor*(span-next),0,std::max(0.,total-next));span=next;
    }
    // Fit restores the previous window unless the user has since changed the viewport.
    bool playFollow=false,fitActive=false;
    int pendingRevealTrack=-1;
    double fitStart=0,fitSpan=0,priorStart=0,priorSpan=0;
    uint64_t fitGeneration=0;
    void setPlaylistScale(double bars,double anchor){
        double next=clamp(bars,.25,std::max(256.,double(project.bars)));
        viewStart=clamp(viewStart+(visibleBars-next)*4*anchor,0,std::max(0.,project.bars*4.-next*4));
        visibleBars=next;playlistZoomX=clamp((8-std::log2(next))/10,0,1);fitActive=false;
    }
    void zoomPlaylistAt(float x,int delta){
        if(arrangement.w<=0)return;
        const double ratio=clamp((x-arrangement.x)/arrangement.w,0,1);

        double next=visibleBars*wheelFactor(delta);
        setPlaylistScale(next,ratio);

    }
    void preparePlaylistView(){
        visibleBars=clamp(visibleBars,.25,std::max(256.,double(project.bars)));
        playlistZoomX=clamp((8-std::log2(visibleBars))/10,0,1);
        double span=visibleBars*4,limit=std::max(0.,project.bars*4.-span);
        if(playFollow&&engine.playing&&!patternPreview&&!editGesture&&!quickOpen&&!deskOpen&&!settingsOpen&&!exportSettingsOpen){
            double t=engine.beat.load();
            if(t<viewStart||t>viewStart+span*.85)viewStart=t-span*.16;
        }
        viewStart=clamp(viewStart,0,limit);
        if(fitGeneration!=importGeneration||std::abs(fitStart-viewStart)>1e-6||std::abs(fitSpan-visibleBars)>1e-6)fitActive=false;
    }
    void revealPendingTrack(){
        if(pendingRevealTrack<0)return;
        int idx=playlistRowIndex(pendingRevealTrack);pendingRevealTrack=-1;
        if(idx<0)return;
        float center=playlistLayout.edges[idx]+playlistLayout.height(idx)*.5f;
        playlistRowOffset=clamp(playlistLayout.rowAt(center-arrangement.h*.5f),0,playlistLayout.maxOffset());
    }
    void songViewAction(Action action){
        if(action==PlayFollow){
            playFollow=!playFollow;
            if(playFollow)viewStart=clamp(engine.beat.load()-visibleBars*.8,0,std::max(0.,project.bars*4.-visibleBars*4));
        }else if(fitActive&&fitGeneration==importGeneration){
            viewStart=priorStart;visibleBars=priorSpan;fitActive=false;
        }else{
            double a=project.bars*4.,b=0;
            auto interval=[&](const Clip& c){a=std::min(a,c.beat);b=std::max(b,c.beat+c.length);};
            for(auto [t,i]:clipSelection)
                if(t>=0&&t<int(project.tracks.size())&&i>=0&&i<int(channel(t).clips.size()))interval(channel(t).clips[i]);
            if(b<=a)for(const auto&t:project.tracks)for(const auto&c:t.clips)interval(c);
            if(b<=a){a=0;b=project.bars*4.;}
            priorStart=viewStart;priorSpan=visibleBars;
            double pad=std::max(.0625,(b-a)*.035);
            visibleBars=fitSpan=clamp((b-a+2*pad)/4,.25,project.bars);
            viewStart=fitStart=clamp(a-pad,0,std::max(0.,project.bars*4.-visibleBars*4));
            fitActive=true;fitGeneration=importGeneration;playFollow=false;
        }
        InvalidateRect(window,nullptr,FALSE);
    }
    struct SongMapSegment {double start,end;int color,band;};
    std::vector<SongMapSegment> songMapCache;
    uint64_t mapVersion=UINT64_MAX,mapGeneration=UINT64_MAX;
    int mapTracks=-1,mapBands=0;
    void rebuildSongMap(){
        if(mapGeneration==importGeneration&&mapVersion==poolRevision&&mapTracks==int(project.tracks.size()))return;
        mapGeneration=importGeneration;mapVersion=poolRevision;mapTracks=int(project.tracks.size());
        songMapCache.clear();mapBands=std::clamp(mapTracks,1,6);
        for(int i=0;i<mapTracks;i++){
            const auto&t=project.tracks[i];
            for(const auto&c:t.clips){
                if(c.muted)continue;
                int band=i*mapBands/mapTracks,id=c.color>=0?c.color:t.color;
                if(!songMapCache.empty()){
                    auto&prev=songMapCache.back();
                    if(prev.band==band&&prev.color==id&&c.beat>=prev.start&&c.beat<=prev.end+.001){
                        prev.end=std::max(prev.end,c.beat+c.length);continue;
                    }
                }
                songMapCache.push_back({c.beat,c.beat+c.length,id,band});
            }
        }
        // Bound display work on dense sessions. Long projects retain all sections.
        if(songMapCache.size()>1200){
            std::vector<SongMapSegment> reduced;
            constexpr int bins=192;
            std::array<int,bins*6> cells;cells.fill(-1);
            double size=project.bars*4./bins;
            for(const auto&s:songMapCache){
                int first=std::clamp(int(s.start/size),0,bins-1);
                int last=std::clamp(int(std::ceil(s.end/size)),first+1,bins);
                for(int n=first;n<last;n++)cells[s.band*bins+n]=s.color;
            }
            for(int i=0;i<mapBands;i++)for(int n=0;n<bins;){
                int stop=n+1,id=cells[i*bins+n];
                while(stop<bins&&cells[i*bins+stop]==id)++stop;
                if(id>=0)reduced.push_back({size*n,size*stop,id,i});n=stop;
            }
            songMapCache.swap(reduced);
        }
    }
    double songMapGrab=0;
    void dragSongMap(float x){
        viewStart=clamp((x-drag.rect.x)/drag.rect.w*project.bars*4.-songMapGrab,0,std::max(0.,project.bars*4.-visibleBars*4));
        InvalidateRect(window,nullptr,FALSE);
    }
    void beginSongMap(Hit h,float x,bool right,bool twice){
        if(right||twice){songViewAction(FitMusic);return;}
        if(project.bars<=visibleBars||h.rect.w<=0)return;
        double at=(x-h.rect.x)/h.rect.w*project.bars*4.;
        songMapGrab=at>=viewStart&&at<=viewStart+visibleBars*4?at-viewStart:visibleBars*2;
        playFollow=false;drag=h;editGesture=true;SetCapture(window);dragSongMap(x);
    }
    void songMapBar(Painter&p){
        const float y=arrangement.y+arrangement.h+3;
        Rect r{arrangement.x,y,arrangement.w,16};
        if(r.w<=4)return;
        button(p,L"",{work.x+1,y-1,26,18},PlayFollow,playFollow);
        button(p,L"",{work.x+32,y-1,26,18},FitMusic,fitActive);
        p.text(ui::barCount(project.bars),{work.x+63,y,r.x-work.x-72,16},10,muted,false,2,false);
        p.fill(r,blend(bg,raised,.36f),4);
        const double scaleX=r.w/(project.bars*4.);
        rebuildSongMap();
        auto saved=p.g.Save();p.g.SetClip(r.f(),CombineModeIntersect);
        const float band=12.f/mapBands;
        for(auto&s:songMapCache){
            float a=r.x+float(s.start*scaleX),b=r.x+float(s.end*scaleX);
            p.fill({a,y+2+band*s.band,std::max(1.f,b-a-.8f),std::max(1.f,band-.65f)},alpha(playlistColor(s.color),163));
        }
        const float start=r.x+float(viewStart*scaleX),end=std::min(r.x+r.w,start+float(visibleBars*4*scaleX));
        if(start>r.x)p.fill({r.x,y,start-r.x,r.h},alpha(bg,93));
        if(end<r.x+r.w)p.fill({end,y,r.x+r.w-end,r.h},alpha(bg,93));
        p.fill({start,y,end-start,r.h},alpha(crimson,26));
        p.line(start,y+.5f,end,y+.5f,alpha(crimson,167));
        p.line(start,y+r.h-.5f,end,y+r.h-.5f,alpha(crimson,126));
        for(auto a:{start+1,end-1})p.line(a,y+1,a,y+15,crimson,2);
        float head=r.x+float(engine.beat.load()*scaleX);
        p.line(head,y,head,y+r.h,textColor,1.5f);p.g.Restore(saved);
        addHit(SongMap,r);
    }
