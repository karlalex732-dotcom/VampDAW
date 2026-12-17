    // Fine rolled grain. Premultiplied neutral light and shadow let the selected
    // theme through. A single immutable pattern stays still while meters animate.
    void orbitEnamel(Painter&p,Rect r){
        if(r.w<1||r.h<1)return;
        constexpr int side=192;
        static auto pixels=[]{
            std::array<uint32_t,side*side> tile{};
            unsigned seed=0x9a83b27u;
            auto noise=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return int(seed>>28)-8;};
            for(int y=0;y<side;y++){
                const int band=noise();int prior=noise();
                for(int x=0;x<side;x++){
                    const int sample=noise();
                    const int grain=(sample*6+prior*2+band+noise()*3)/7;
                    prior=sample;
                    const unsigned a=unsigned(grain>0?grain:-grain*5);
                    tile[y*side+x]=(a<<24)|(grain>0?a*0x010101u:0u);
                }
            }
            return tile;
        }();
        Bitmap tile(side,side,side*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
        if(tile.GetLastStatus()!=Ok)return;
#ifdef __APPLE__
        p.g.TileEnamel(&tile,r.f());
#else
        // A TextureBrush resamples every pixel at fractional UI scales. Keep the
        // enamel at physical display resolution and blit premultiplied tiles 1:1.
        PointF bounds[2]={{r.x,r.y},{r.x+r.w,r.y+r.h}};
        if(p.g.TransformPoints(CoordinateSpaceDevice,CoordinateSpaceWorld,bounds,2)!=Ok)return;
        int left=std::max(0,(int)std::ceil(bounds[0].X)),top=std::max(0,(int)std::ceil(bounds[0].Y));
        int right=std::min(paintW,(int)bounds[1].X),bottom=std::min(paintH,(int)bounds[1].Y);
        if(right<=left||bottom<=top)return;
        auto saved=p.g.Save();
        p.g.ResetTransform();
        p.g.SetInterpolationMode(InterpolationModeNearestNeighbor);
        p.g.SetPixelOffsetMode(PixelOffsetModeHalf);
        for(int y=top;y<bottom;){
            int sy=y%side,h=std::min(side-sy,bottom-y);
            for(int x=left;x<right;){
                int sx=x%side,w=std::min(side-sx,right-x);
                p.g.DrawImage(&tile,Gdiplus::Rect(x,y,w,h),sx,sy,w,h,UnitPixel);
                x+=w;
            }
            y+=h;
        }
        p.g.Restore(saved);
#endif
    }
    void orbitGradient(Painter&p,Rect r,float radius,Color top,Color bottom,float diagonal=0){
        if(r.w<1||r.h<1)return;
        GraphicsPath path;
        ui::buttonPath(path,r.f(),std::min(radius,std::min(r.w,r.h)*.5f));
        // Cover the far corner as well. GDI+ tiles a short gradient, whereas
        // Quartz clamps it, especially noticeable in a maximized panel.
        const float h=r.h+2,w=r.w+2;
        const float dx=std::min(diagonal,.62f*h*h/w);
        const float length=(dx*w+h*h)/(dx*dx+h*h);
        LinearGradientBrush brush(PointF(r.x-1,r.y-1),PointF(r.x-1+dx*length,r.y-1+h*length),top,bottom);
        p.g.FillPath(&brush,&path);
    }
    void orbitFinish(Painter&p,Rect r,float radius,Color top,Color bottom,float diagonal=0){
        if(r.w<1||r.h<1)return;
        const bool tray=radius==8.f&&r.h==transportHeight()&&r.w>48;
        if(tray){
            // The compact macOS transport has only two points above the controls.
            const float margin=std::min(7.f,std::max(0.f,r.y-1.5f));
            const float a=r.x-3.5f,b=r.y-margin,w=r.w+7,h=r.h+2*margin;
            const Color steel=blend(lineColor,muted,.52f);
            p.fill({a-1,b,w+2,h+1},rgbColor(0x020407),11);
            orbitGradient(p,{a,b,w,h},10,steel,blend(panel,rgbColor(0x080c10),.5f),h*.17f);
            orbitGradient(p,{a+1,b+1,w-2,h-2},9,blend(raised,muted,.16f),blend(panel,bg,.62f),h*.18f);
            p.line(a+10,b+1,a+w-10,b+1,alpha(textColor,105));
            p.line(a+10,b+h-1,a+w-10,b+h-1,alpha(rgbColor(0xe2a273),147));
            if(margin>5){
                orbitEnamel(p,{a+6,b+1,w-12,h-2});
                for(float x:{a+5.5f,a+w-5.5f}){
                    p.circle(x,b+5,2.4f,alpha(bg,232));
                    p.circle(x,b+4.8f,1.43f,blend(muted,rgbColor(0xd8a273),.50f));
                    p.line(x-.8f,b+5.3f,x+.8f,b+4.3f,bg,.8f);
                }
            }
        }
        orbitGradient(p,r,radius,top,bottom,diagonal);
        if(radius==0&&r.h>=32&&r.w>=320){
            orbitEnamel(p,r);
            p.line(r.x,r.y+1,r.x+r.w,r.y+1,alpha(textColor,73));
            p.line(r.x,r.y+r.h-1,r.x+r.w,r.y+r.h-1,alpha(rgbColor(0xd29461),175));
        }
    }
    void orbitFastener(Painter&p,float x,float y,float tilt){
        const Color black=rgbColor(0x040608),shine=rgbColor(0xffe6c6);
        p.circle(x,y+1,4.4f,alpha(textColor,67));
        p.circle(x,y+.3f,4.4f,black);
        LinearGradientBrush cap(PointF(x-2.5f,y-2.5f),PointF(x+2.7f,y+2.7f),shine,rgbColor(0x4c3025));
        p.g.FillEllipse(&cap,x-3.f,y-3.f,6.f,6.f);
        p.line(x-1.6f,y+tilt+.65f,x+1.6f,y-tilt+.65f,alpha(shine,160),.8f);
        p.line(x-1.6f,y+tilt,x+1.6f,y-tilt,black,1.15f);
        p.circle(x-1.4f,y-1.6f,.63f,shine);
    }
    void glassCard(Painter&p,Rect r,Color accent){
        if(r.w<8||r.h<8)return;
        const Color brass=blend(rgbColor(0xd79c70),muted,.2f);
        const Color dark=blend(bg,rgbColor(0x030509),.78f);
        const Color steel=blend(lineColor,textColor,.33f);
        const float right=r.x+r.w,base=r.y+r.h;
        // Stroke the lip instead of painting several full opaque panels.
        GraphicsPath rim;
        ui::buttonPath(rim,{r.x+1,r.y+1,r.w-2,r.h-2},13);
        Pen shadow(alpha(dark,232),5.f),edge(blend(steel,brass,.12f),1.2f);
        p.g.DrawPath(&shadow,&rim);
        p.g.DrawPath(&edge,&rim);
        const Color enamel=blend(panel,rgbColor(0x202c38),uiTheme==3?.54f:.12f);
        orbitGradient(p,{r.x+2,r.y+2,r.w-4,r.h-4},12,
                    blend(enamel,dark,.24f),blend(enamel,raised,.12f),r.h*.20f);
        const float h=std::min(147.f,r.h*.38f);
        orbitFinish(p,{r.x+2,r.y+2,r.w-4,h},12,
                    alpha(blend(textColor,accent,.16f),30),alpha(textColor,0),h*.12f);
        if(r.w>48&&r.h>64){
            // Narrow inward shadows and polished return edge. Both strips are
            // gradient-filled at their physical width, independent of panel size.
            for(bool trailing:{false,true}){
                const float start=trailing?right-2:r.x+2,travel=trailing?-1.f:1.f;
                LinearGradientBrush falloff(PointF(start-travel,0),PointF(start+travel*13,0),
                    alpha(dark,trailing?149:105),alpha(dark,0));
                p.g.FillRectangle(&falloff,trailing?right-14:r.x+2,r.y+12,12.f,r.h-24);
            }
            orbitGradient(p,{r.x+4,base-32,r.w-8,29},9,alpha(dark,0),alpha(dark,117));
            orbitEnamel(p,{r.x+5,r.y+5,r.w-10,r.h-10});
        }
        if(r.w>48){
            p.line(r.x+15,r.y+2.5f,right-15,r.y+2.5f,alpha(textColor,125));
            p.line(r.x+18,r.y+3.5f,r.x+r.w*.46f,r.y+3.5f,alpha(textColor,42));
            p.line(r.x+16,base-1.5f,right-16,base-1.5f,alpha(brass,211));
            p.line(r.x+20,base-2.5f,r.x+r.w*.42f,base-2.5f,alpha(brass,79));
            p.line(r.x+3.5f,r.y+14,r.x+3.5f,base-14,alpha(steel,131));
            p.line(r.x+5.f,r.y+15,r.x+5.f,base-15,alpha(dark,170));
            p.line(right-4.f,r.y+14,right-4.f,base-14,alpha(steel,66));
            p.line(right-2.5f,r.y+14,right-2.5f,base-14,alpha(dark,170));
        }
        if(r.w>=150&&r.h>=120){
            orbitFastener(p,r.x+7,r.y+8,1.1f);orbitFastener(p,right-7,r.y+8,-.7f);
            orbitFastener(p,r.x+8,base-8,-1.2f);orbitFastener(p,right-8,base-8,.85f);
        }
    }
    void orbitBrand(Painter&p,float y){
        const float cx=42,radius=transportCompact?15.5f:25.f;
        const float h=std::min(y*2-2,transportHeight()+(transportCompact?4:14)),top=y-h*.5f;
        p.fill({8,top,176,h},blend(bg,rgbColor(0x010509),.79f),10);
        orbitFinish(p,{9.5f,top+1.5f,173,h-3},9,blend(panel,muted,.14f),blend(panel,bg,.38f),h*.36f);
        orbitEnamel(p,{12,top+3,168,h-6});
        p.line(18,top+1.5f,174,top+1.5f,alpha(muted,96));
        p.line(18,top+h-1,174,top+h-1,alpha(lineColor,210));
        p.circle(cx+1,y+2,radius,alpha(bg,173));
        auto state=p.g.Save();
        p.g.TranslateTransform(cx,y);p.g.RotateTransform(-21.f);
        Pen orbit(alpha(crimson,184),.92f);
        p.g.DrawEllipse(&orbit,-radius*1.50f,-radius*.57f,3*radius,1.14f*radius);
        p.circle(radius*1.43f,-radius*.17f,1.9f,crimson);
        p.g.Restore(state);
        p.bat(cx,y,radius/21.f,crimson);
        float x=76;
        for(wchar_t ch:std::wstring(L"PLUTO")){
            std::wstring letter(1,ch);const float size=transportCompact?17.f:19.f;
            const float wide=p.labelWidth(letter,size,true)+2;
            p.text(letter,{x,y-15,wide,30},size,blend(textColor,rgbColor(0xffecd4),.42f),true,1,false);x+=wide+2.f;
        }
    }
    void inspectorDetails(Painter&p,float x,float w,Color c,bool master){
        auto&t=channel(selected);
        auto title=master?d(L"OUTPUT",L"ВЫХОД"):t.bus?d(L"BUS ",L"ШИНА "):d(L"TRACK ",L"ДОРОЖКА ");
        if(!master)title+=(selected<9?L"0":L"")+number(selected+1);
        // Leave the right-hand header clear for the expand and close buttons.
        p.circle(x+16,160,5.6f,alpha(c,36));
        p.circle(x+16,160,3.8f,bg);
        p.circle(x+16,160,3.f,c);
        p.circle(x+15.2f,159,.94f,alpha(textColor,194));
        p.text(title,{x+25,149,w-90,22},10,blend(c,textColor,.54f),true,0,false);
        const float rail=std::min(40.f,w-105.f-p.labelWidth(title,10,true));
        if(!master&&rail>=24){
            const float levels[]={engine.peaksL[selected].load(),engine.peaksR[selected].load()};
            for(int ch=0;ch<2;ch++){
                const float y=157.f+ch*4.f,db=mixerDb(levels[ch]),start=x+w-70.f-rail;
                p.fill({start,y,rail,2},alpha(bg,138));
                p.fill({start,y,rail*mixerMeterPosition(db),2},mixerSignalColor(db));
            }
        }
        const Color brass=blend(rgbColor(0xd9a276),muted,.26f);
        for(float y:{211.f,315.f,430.f,height-141}){
            p.line(x+14,y+1,x+w-14,y+1,alpha(bg,221));
            p.line(x+14,y,x+w-14,y,y==211.f?alpha(brass,204):alpha(muted,125));
        }
        orbitFinish(p,{x+11,435,w-22,34},7,blend(muted,panel,.37f),blend(brass,panel,.46f));
        p.fill({x+12,436,w-24,32},blend(bg,panel,.27f),6);
        if(!master)return;
        p.text(d(L"Output level",L"Уровень выхода"),{x+13,218,w-26,17},12,muted,false,0,false);
        for(int ch=0;ch<2;ch++){
            float y=240+ch*17.f,db=meterDisplay[MasterChannel][ch];
            p.text(ch?L"R":L"L",{x+13,y,16,16},11,muted,false,0,false);
            orbitLevel(p,x+30,y+6,w-96,db);
            p.text(db<=-90.f?L"−∞":number(db,1),{x+w-63,y,49,16},11,textColor,true,2,false);
        }
    }
    void orbitLevel(Painter&p,float x,float y,float width,float db){
        if(width<4)return;
        const float end=width*mixerMeterPosition(db);
        const float warn=width*mixerMeterPosition(-6),clip=width*mixerMeterPosition(0);
        const Color mint=blend(mixerSignalColor(-18),crimson,.31f);
        p.fill({x,y,width,4},blend(bg,mint,.17f));
        if(end>0){
            p.fill({x,y-1,std::min(end,warn),6},alpha(mint,38));
            p.fill({x,y,std::min(end,warn),4},mint);
            if(end>warn)p.fill({x+warn,y,std::min(end,clip)-warn,4},mixerSignalColor(-6));
            if(end>=clip)p.fill({x+clip-1,y,end-clip+1,4},mixerSignalColor(0));
            p.line(x,y+1,x+end,y+1,alpha(textColor,91),.8f);
        }
        for(float f:{.33f,.5f,.72f,.85f})
            p.line(x+width*f,y,x+width*f,y+4,alpha(bg,202));
    }
    void transportMeters(Painter&p,Rect r){
        smoothMixerMeter(MasterChannel);
        if(r.w<67)return;
        const auto& level=meterDisplay[MasterChannel];
        const float high=std::max(level[0],level[1]);
        const float inner=r.w-60;
        const Color glass=blend(bg,rgbColor(0x01110f),.59f);
        orbitFinish(p,{r.x+4,r.y+4,r.w-8,r.h-8},5,blend(glass,muted,.14f),glass,r.h*.33f);
        p.line(r.x+10,r.y+r.h-4,r.x+r.w-10,r.y+r.h-4,alpha(muted,69));
        for(int ch=0;ch<2;ch++)orbitLevel(p,r.x+10,r.y+r.h*.5f+(ch?2:-6),inner,level[ch]);
        p.text(high<=-90.f?L"−∞":number(high,1),{r.x+inner+12,r.y,44,r.h},12,blend(mixerSignalColor(high),textColor,.24f),true,1,false);
        addHit(Select,r,MasterChannel);
    }
    void quickButton(Painter&p,Rect r){
        auto state=buttonState(r);auto tone=blend(muted,textColor,.63f+.37f*state.hover);
        p.fill({r.x,r.y+2,r.w,r.h},alpha(bg,226),9);
        orbitFinish(p,r,9,blend(muted,crimson,state.hover),blend(rgbColor(0xc58b61),crimson,state.hover));
        p.fill({r.x+1,r.y+1,r.w-2,r.h-2},bg,8);
        orbitFinish(p,{r.x+2,r.y+2,r.w-4,r.h-4},7,blend(raised,muted,.16f),blend(panel,crimson,.09f*state.hover),r.h*.35f);
        ui::drawPreviewIcon(p.g,{r.x+5,r.y,26,r.h},ui::ButtonIcon::Search,RGB(tone.GetR(),tone.GetG(),tone.GetB()),16);
        p.text(d(L"Find",L"Найти"),{r.x+34,r.y,r.w-95,r.h},12,tone,false,0,false);
        p.fill({r.x+r.w-58,r.y+6,51,r.h-10},bg,5);
        orbitFinish(p,{r.x+r.w-58,r.y+5,51,r.h-10},5,blend(raised,muted,.36f),raised);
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
