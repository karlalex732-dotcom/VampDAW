    static bool mixerBorderlessAction(Action a){return a==Mute||a==Solo||a==ArmAudio||a==MonitorAudio||a==MixerFreeze||a==AutoEnable;}
    void mixerButton(Painter&p,const std::wstring&label,Rect r,Action a,bool active=false,int index=0,Color accent=crimson,float textSize=0){auto state=buttonState(r,active);state.tone=buttonActionTone(a,index);Color ink=buttonSurface(p,r,active,false,accent,state.tone);Rect text{r.x+2,r.y+(state.pressed?1.f:0.f),std::max(0.f,r.w-4),r.h};auto icon=actionIcon(a,index);if(!active&&icon!=ui::ButtonIcon::None)ink=a==ArmAudio?rgbColor(0xff89aa):blend(textColor,muted,.44f*(1-state.hover));auto nativeInk=RGB(ink.GetR(),ink.GetG(),ink.GetB());if(icon!=ui::ButtonIcon::None&&iconOnly(a,label))ui::drawPreviewIcon(p.g,text.f(),icon,nativeInk,r.h<22?14:16);else if(!ui::drawButtonSymbol(p.g,text.f(),label,nativeInk))p.text(label,text,textSize>0?textSize:r.w<36?10:11,ink,false,1,!(a==MixerSource&&pluginExists(index,0)&&label==pluto::wide(plugins[index][0]->info.name))&&!(a==Route&&index!=MasterChannel&&channel(index).output!=MasterChannel));addHit(a,r,index,0,label);}
    std::array<std::array<float,2>,TrackCount+1>meterDisplay{};std::array<ULONGLONG,TrackCount+1>meterDisplayTimes{};
    // Sample both sides before smoothing. The fader is a linear gain control,
    // the audio meter has its own dBFS scale with more room above -24.
    static float mixerMeterPosition(float db){
        return db< -24.f ? std::max(0.f,(db+60.f)/120.f) : std::min(1.f,.30f+(db+24.f)/40.f);
    }
    static Color mixerSignalColor(float db){
        return db>=0.f?rgbColor(0xff7659):db>=-6.f?rgbColor(0xf2b56c):rgbColor(0x5de4c5);
    }
    static float mixerDb(float amplitude){
        return amplitude>0.f?std::max(-96.f,20.f*std::log10(amplitude)):-96.f;
    }
    static std::wstring mixerReadout(float amplitude){
        if(amplitude<=0.f)return L"−∞";
        float level=std::round(mixerDb(amplitude)*10.f)/10.f;
        return (level>0?L"+":L"")+number(level==0?0:level,1);
    }
    void smoothMixerMeter(int i){
        const auto now=GetTickCount64();
        auto&last=meterDisplayTimes[i];
        double dt=last&&now>=last?(now-last)/1000.:1.;
        const float raw[]={i==MasterChannel?engine.masterPeakL.load():engine.peaksL[i].load(),
                           i==MasterChannel?engine.masterPeakR.load():engine.peaksR[i].load()};
        const float attack=float(1-std::exp(-dt/.009));
        for(int ch=0;ch<2;ch++){
            auto&level=meterDisplay[i][ch];
            const float target=mixerDb(raw[ch]);
            // Never use 0 dBFS as the uninitialised sentinel. A release slope
            // in dB per second gives the same fall time at 60 and 240 Hz.
            if(!last||dt>.50)level=target;
            else if(target>level)level+=(target-level)*attack;
            else level=std::max(target,level-float(34.*dt));
        }
        last=now;
        mixerPeakHold[i]=std::max({mixerPeakHold[i],raw[0],raw[1]});
    }
    void mixerLevels(Painter&p,Rect rail,int index,bool mini,bool mono,bool chosen,bool wideMini){
        const float x=rail.x,sw=rail.w,top=rail.y,h=rail.h,bottom=top+h;
        const float lane=wideMini?5.f:mini?3.5f:5.f,span=lane*2+2,mx=wideMini?x+60.f:x+sw-span-(mini?7:9);
        const float fx=x+(wideMini?37.f:std::min(sw*.32f,mini?22.f:20.f));
        const auto&track=channel(index);
        const auto&meter=meterDisplay[index];
        const float peak=mixerPeakHold[index],peakDb=mixerDb(peak);
        const Color clip=mixerSignalColor(0);
        auto yAt=[&](float db){return bottom-h*mixerMeterPosition(db);};
        if(wideMini){
            p.fill({x+4,top-2,74,h+4},blend(panel,rgbColor(0x08131d),.48f),3);
            p.line(x+5,top-1,x+76,top-1,alpha(textColor,48));
            p.line(x+5,bottom+1,x+76,bottom+1,alpha(rgbColor(0x050b10),180));
        }
        // A restrained halo follows each smoothed meter below the warning range.
        for(int ch=0;ch<(mono?1:2);ch++){
            const float glowDb=mono?std::max(meter[0],meter[1]):meter[ch];
            const float glowTop=yAt(std::min(glowDb,-6.f));
            const float glowLeft=mx+ch*(lane+2),glowWidth=mono?span:lane;
            if(glowDb> -60.f&&glowTop<bottom)
                p.fill({glowLeft-.75f,glowTop,glowWidth+1.5f,bottom-glowTop},alpha(rgbColor(0x49e5cc),34));
        }
        float previous=top-16,previousLabel=top-16;
        for(float db:{0.f,-6.f,-12.f,-18.f,-24.f,-36.f,-48.f}){
            const float y=yAt(db);
            if(y-previous<(mini?7:12)||y>bottom-4)continue;
            previous=y;
            p.line(mx-4,y,mx-1,y,db==0?textColor:blend(muted,textColor,.28f));
            if(!mini&&mx-fx>=33)
                p.text(number(db),{fx+10,y-6,mx-fx-16,12},9,db==0?textColor:muted,false,2,false);
            else if(wideMini&&y-previousLabel>=11){
                p.text(number(db),{x+2,y-5,19,10},9,db==0?textColor:blend(muted,textColor,.22f),false,2,false);
                previousLabel=y;
            }
        }
        for(int ch=0;ch<(mono?1:2);ch++){
            float db=mono?std::max(meter[0],meter[1]):meter[ch];
            float left=mx+ch*(lane+2),w=mono?span:lane;
            p.fill({left,top,w,h},blend(bg,rgbColor(0x06161a),.45f),1);
            float start=bottom;
            for(float upper:{-6.f,0.f,4.f}){
                const float end=yAt(std::min(db,upper));
                if(end<start){
                    p.fill({left,end,w,start-end},mixerSignalColor(upper-1.f));
                    if(upper<0&&start-end>2.f)
                        p.fill({left+.5f,end+.5f,std::max(0.f,w-1.f),std::max(0.f,start-end-1.f)},alpha(rgbColor(0xb7fff2),55));
                }
                if(db<=upper)break;
                start=end;
            }
            // Fine divisions remain inside the meter glass, even in a short dock.
            if(h>=24)for(float y=bottom-(mini?5.f:6.f);y>top+2;y-=mini?5.f:6.f)
                p.line(left,y,left+w,y,alpha(bg,185),1);
        }
        // The held peak persists until clicked. Red is reserved for clipping,
        // even in custom themes whose main accent may be blue or green.
        if(peakDb> -60){
            float y=std::max(top,yAt(peakDb)-1);
            p.fill({mx-1,y,span+2,1.5f},blend(mixerSignalColor(peakDb),textColor,.34f));
        }
        if(peak>=1.f)p.fill({mx-1,top-4,span+2,2.5f},clip,1);
        auto peakHelp=d(L"Peak in dBFS · Click to reset",L"Пик в dBFS · Нажмите для сброса");
        addHit(MixerPeak,{mx-5,top-4,span+10,h+8},index,0,peakHelp);
        const float fy=bottom-h*(float)clamp(track.volume/1.5f,0,1);
        const Color accent=chosen?crimson:trackColor(index);
        p.fill({fx-3,top,6,h},blend(bg,rgbColor(0x030a0e),.42f),2);
        p.line(fx-2,top+1,fx-2,bottom-1,alpha(textColor,36));
        if(fy<bottom)p.fill({fx-1,fy,2,bottom-fy},alpha(accent,chosen?170:85));
        // A separate reference on the left marks unity on the linear fader.
        float unity=bottom-h/1.5f;
        if(!wideMini)p.line(fx-14,unity,fx-8,unity,accent,1.5f);
        if(!mini&&h>=50)p.text(L"0",{x+1,unity-6,fx-x-14,12},8,muted,false,1,false);
        // Keep the cap clear of the title and compact controls at either extreme.
        auto capClip=p.g.Save();
        const float capMargin=mini?4.f:5.f;
        p.g.SetClip(Rect{fx-13,top-capMargin,26,h+2*capMargin}.f(),CombineModeIntersect);
        if(wideMini){
            const auto yc=std::clamp(fy,top+3,bottom-3);
            p.fill({fx-12,yc-7,24,14},rgbColor(0x040608),3);
            orbitFinish(p,{fx-11,yc-6,22,12},2,rgbColor(0xffefd7),rgbColor(0x92867a));
            p.line(fx-9,yc-5,fx+9,yc-5,rgbColor(0xfff8ea));
            p.line(fx-10,yc,fx+10,yc,rgbColor(0x343233),1.6f);
            p.line(fx-10,yc+1.5f,fx+10,yc+1.5f,rgbColor(0xe4d9c6),1.f);
        }else{
        p.fill({fx-9,fy-5,18,10},rgbColor(0x080e14),2);
        p.fill({fx-8,fy-4,16,8},rgbColor(0xc9beb0),2);
        p.fill({fx-7,fy-4,14,2},rgbColor(0xf4eee2),1);
        p.fill({fx-7,fy+2,14,1.5f},rgbColor(0x80776e));
        p.line(fx-7,fy-2,fx-7,fy+2,alpha(rgbColor(0xffffff),110));
        p.line(fx+7,fy-2,fx+7,fy+2,alpha(rgbColor(0x343b3e),155));
        p.line(fx-6,fy,fx+6,fy,rgbColor(0x454746),1.2f);
        }
        p.g.Restore(capClip);
        addHit(Volume,{fx-13,top,26,h},index,1);
        if(!mini){
            const float mid=x+sw*.5f;
            Rect gainBox{x+3,bottom+6,sw*.5f-4,16},peakBox{mid+1,bottom+6,sw*.5f-4,16};
            p.fill(gainBox,alpha(bg,135),4);
            p.fill(peakBox,peak>=1.f?alpha(clip,40):alpha(bg,135),4);
            p.text(mixerReadout(track.volume),gainBox,10,textColor,false,1,false);
            p.text(mixerReadout(peak),peakBox,10,peak>0?mixerSignalColor(peakDb):muted,false,1,false);
            addHit(MixerExactVolume,gainBox,index,0,d(L"Set fader gain in dB",L"Задать усиление в дБ"));
            addHit(MixerPeak,peakBox,index,0,peakHelp);
        }
    }
    std::wstring panLabel(float pan)const{
        if(std::abs(pan)<.005f)return d(L"Center",L"Центр");
        return number(std::abs(pan)*100)+(pan<0?d(L"L",L"Л"):d(L"R",L"П"));
    }
    void masterOutputDisplay(Painter&p,Rect r,bool mono){
        const auto&level=meterDisplay[MasterChannel];
        p.fill(r,alpha(bg,165),5);
        p.text(mono?L"Mono  ·  dBFS":L"L / R  ·  dBFS",{r.x+3,r.y+1,r.w-6,17},9,muted,false,1,false);
        // Show both outgoing sides after pan, including when input is mono.
        for(int ch=0;ch<2;ch++){
            const float y=r.y+19+ch*25,db=level[ch];
            const Color tint=db<=-96?muted:mixerSignalColor(db);
            p.text(ch?L"R":L"L",{r.x+4,y,12,16},10,muted,false,1,false);
            p.text(db<=-96?L"−∞":number(db,1),{r.x+17,y,r.w-24,16},12,tint,true,2,false);
            p.fill({r.x+6,y+18,r.w-12,2},lineColor);
            if(db> -60)p.fill({r.x+6,y+18,(r.w-12)*mixerMeterPosition(db),2},tint);
        }
    }
    void panKnob(Painter&p,Rect r,int index){
        const auto&t=channel(index);
        const float cx=r.x+r.w/2,cy=r.y+r.h/2,radius=std::max(3.f,std::min(r.w,r.h)*.5f-2);
        auto knobClip=p.g.Save();
        p.g.SetClip(r.f(),CombineModeIntersect);
        Pen base(blend(lineColor,textColor,.16f),1.5f),arc(alpha(rgbColor(0xf0a262),200),1.5f);
        p.g.DrawArc(&base,cx-radius,cy-radius,radius*2,radius*2,135.f,270.f);
        float sweep=t.pan*135;
        if(sweep!=0)p.g.DrawArc(&arc,cx-radius,cy-radius,radius*2,radius*2,270.f+std::min(0.f,sweep),std::abs(sweep));
        p.circle(cx,cy,std::max(1.f,radius-2),rgbColor(0x080e14));
        if(radius>=7){
            p.circle(cx,cy-.5f,radius-3,blend(raised,rgbColor(0x687078),.35f));
            p.circle(cx,cy+.5f,radius-4,blend(panel,rgbColor(0x28333b),.38f));
            p.line(cx-radius*.35f,cy-radius*.48f,cx+radius*.25f,cy-radius*.48f,alpha(textColor,65));
        }else p.circle(cx,cy,std::max(1.f,radius-3),blend(raised,textColor,.15f));
        const double a=(sweep-90)*3.141592653589793/180;
        float dx=(float)cos(a),dy=(float)sin(a);
        p.line(cx+dx*radius*.2f,cy+dy*radius*.2f,cx+dx*(radius-1),cy+dy*(radius-1),rgbColor(0xff9a4f),1.6f);
        if(radius>=7)p.line(cx,cy-radius-2,cx,cy-radius,alpha(textColor,180));
        p.g.Restore(knobClip);
        addHit(Pan,r,index,2);
    }
    struct EqPreviewCache{std::array<double,32>parameters{};double rate=0;std::array<float,64>db{};};std::array<EqPreviewCache,TrackCount+1>eqPreviewCache;
    void eqPreview(Painter&p,Rect r,int index){auto&t=channel(index);Color c=t.channelEqEnabled?trackColor(index):muted;buttonSurface(p,r,t.channelEqEnabled,false,c);float sx=r.x+4,sy=r.y+r.h*.55f;auto fx=stripEq(index);p.line(sx,sy,r.x+r.w-4,sy,alpha(muted,80));if(fx){auto&cache=eqPreviewCache[index];bool dirty=cache.rate!=fx->rate;for(int i=0;i<32;i++)dirty|=cache.parameters[i]!=fx->values[i].load();if(dirty){cache.rate=fx->rate;for(int i=0;i<32;i++)cache.parameters[i]=fx->values[i].load();for(int i=0;i<64;i++)cache.db[i]=(float)fx->eqResponseDb(20*std::pow(1000.,i/63.));}for(int i=1;i<64;i++)p.line(sx+(r.w-8)*(i-1)/63,sy-(float)clamp(cache.db[i-1],-18,18)/36*(r.h-5),sx+(r.w-8)*i/63,sy-(float)clamp(cache.db[i],-18,18)/36*(r.h-5),c,1.3f);}p.text(L"EQ",{r.x+4,r.y,r.w-8,12},9,c);addHit(ChannelEq,r,index);p.circle(r.x+7,r.y+r.h-7,2,t.channelEqEnabled?Color(255,80,199,160):muted);addHit(ChannelEq,{r.x,r.y+12,14,r.h-12},index,1);}
    void fxTile(Painter&p,Rect r,int index,int slot){bool exists=pluginExists(index,slot);auto&t=channel(index);bool bypass=exists&&slot<(int)t.pluginBypass.size()&&t.pluginBypass[slot];Color accent=trackColor(index);buttonSurface(p,r,exists&&!bypass,false,bypass?muted:accent);if(exists&&bypass)p.fill({r.x+1,r.y+1,r.w-2,r.h-2},alpha(muted,30),4);p.text(number(slot+1)+L" "+(exists?pluto::wide(plugins[index][slot]->info.name):L"Empty"),{r.x+exists*11+3,r.y,r.w-(exists?33:6),r.h},r.w>110?11:9,bypass?muted:exists?textColor:muted,false,0,!exists);addHit(PluginSlot,{r.x+(exists?12:0),r.y,r.w-(exists?30:0),r.h},index,slot);if(exists){ui::drawPreviewIcon(p.g,{r.x+r.w-18,r.y,18,r.h},ui::ButtonIcon::X,RGB(muted.GetR(),muted.GetG(),muted.GetB()),11);addHit(RemovePlugin,{r.x+r.w-18,r.y,18,r.h},index,slot);p.circle(r.x+6,r.y+r.h/2,2,bypass?muted:accent);addHit(BypassPlugin,{r.x,r.y,12,r.h},index,slot);}}
    void mixer(Painter&p,bool mini){
        if(mixerSelection.empty())mixerSelection.insert(selected);
        // Keep held peak and clipping status for scrolled-out channels too.
        int clippedCount=0;
        for(int i=0;i<int(project.tracks.size());++i){
            mixerPeakHold[i]=std::max({mixerPeakHold[i],engine.peaksL[i].load(),engine.peaksR[i].load()});
            if(mixerPeakHold[i]>=1.f)++clippedCount;
        }
        mixerPeakHold[MasterChannel]=std::max({mixerPeakHold[MasterChannel],engine.masterPeakL.load(),engine.masterPeakR.load()});
        const float routeHeight=78.f;
        float top=mini?mixerDockTop():work.y+64,bottom=mini?height-48:height-67-routeHeight;
        int columns=std::clamp(int(work.w/(mini?65:78)),2,40);
        if(mini)columns=std::min(columns,std::max({2,(int)project.tracks.size()+1,(int)std::ceil(work.w/139.f)}));
        mixerPageTracks=columns-1;
        float sw=work.w/columns;
        if(!mini)trackOffset=std::min(trackOffset,std::max(0,(int)project.tracks.size()-mixerPageTracks));
        if(mini)mixerDockScroll=clamp(mixerDockScroll,0,std::max(0,(int)project.tracks.size()-mixerPageTracks));int maxSlots=0;if(!mini)for(int c=0;c<columns;c++){int i=c==columns-1?MasterChannel:trackOffset+c;if(i==MasterChannel||i<(int)project.tracks.size())if(!channel(i).fxCollapsed)maxSlots=std::max(maxSlots,(int)plugins[i].size());}
        int rows=mini?0:std::min({10,std::max(1,(int)((bottom-top-420)/22)),maxSlots});mixerFxRows=std::max(1,rows);mixerSlotOffset=(int)clamp(mixerSlotOffset,0,std::max(0,maxSlots-rows));float rackHeight=rows*22.f;
        if(!mini){
            const auto groupLabel=d(L"Selected · ",L"Выбрано · ")+number(mixerSelection.size());
            mixerButton(p,groupLabel,{work.x,work.y+30,128,25},MixerGroup,mixerSelection.size()>1);
            hits.back().label=d(L"Group gain, pan, routing and selection",L"Громкость, панорама, маршруты и выделение группы");
            ui::drawPreviewIcon(p.g,{work.x+112,work.y+35,14,15},ui::ButtonIcon::ChevronDown,RGB(muted.GetR(),muted.GetG(),muted.GetB()),11);
            mixerButton(p,L"+ Bus",{work.x+136,work.y+30,64,25},AddBus,false,0);
            mixerButton(p,L"+ Aux",{work.x+206,work.y+30,64,25},AddBus,false,1);
            mixerButton(p,L"Reset peaks",{work.x+276,work.y+30,96,25},MixerPeak,false,-1);
            const bool masterOver=mixerPeakHold[MasterChannel]>=1.f;
            const auto detail=clippedCount||masterOver ?
                d(L"≥ 0 dBFS  ·  ",L"≥ 0 dBFS  ·  ")+number(clippedCount)+(masterOver?d(L" + Master",L" + Мастер"):L"")
                : work.w>=810 ? d(L"Fader gain  /  Peak dBFS     ·     Ctrl + wheel for fine control",L"Усиление  /  Пик dBFS     ·     Ctrl + колесо для точной настройки")
                : d(L"Gain  /  Peak dBFS",L"Усиление  /  Пик dBFS");
            p.text(detail,{work.x+388,work.y+30,work.w-392,25},10,clippedCount||masterOver?mixerSignalColor(0):muted,false,2,false);
            mixerButton(p,L"‹",{editorHeaderRight()-74,work.y,32,24},TrackPrev);
            mixerButton(p,L"›",{editorHeaderRight()-35,work.y,32,24},TrackNext);
        }
        for(int c=0;c<columns+(mini?1:0);c++){bool master=c==columns-1+(mini?1:0);int index=master?MasterChannel:(mini?(int)std::floor(mixerDockScroll):trackOffset)+c;if(!master&&index>=(int)project.tracks.size())continue;auto&t=channel(index);float x=master?work.x+(columns-1)*sw:work.x+(c-(mini?(float)(mixerDockScroll-std::floor(mixerDockScroll)):0))*sw;if(mini&&!master&&(x>=work.x+work.w-sw||x+sw<=work.x))continue;size_t stripHits=hits.size();auto stripPaint=p.g.Save();if(mini&&!master)p.g.SetClip(RectF(work.x,top,work.w-sw,bottom-top),CombineModeIntersect);Rect strip{x+1,top,sw-2,bottom-top};p.g.SetClip(strip.f(),CombineModeIntersect);mixerStrips[index]=strip;smoothMixerMeter(index);bool chosen=mixerSelection.count(index);Color accent=trackColor(index);p.fill(strip,chosen?blend(raised,rgbColor(0x172636),.25f):master?blend(panel,crimson,.09f):blend(panel,rgbColor(0x102031),.18f),mini?2:5);p.line(x+2,top+3,x+2,bottom-2,alpha(textColor,32));p.line(x+sw-2,top+3,x+sw-2,bottom-2,alpha(bg,180));p.fill({x+1,top,sw-2,2},accent,1);
            p.line(x+4,bottom-1,x+sw-4,bottom-1,alpha(blend(textColor,rgbColor(0xa6a196),.35f),65));
            p.fill({x+2,top+3,sw-4,19},chosen?alpha(crimson,34):alpha(accent,22),4);
            p.line(x+5,top+22,x+sw-5,top+22,alpha(accent,100));
            const auto caption=master?d(L"Master",L"Мастер"):
                number(index+1)+L"  "+(t.vca?L"V"+number(t.vca)+L" ":L"")+pluto::wide(t.name);
            const bool compact=mini&&bottom-top<96;
            const bool wideMini=mini&&!compact&&sw>=108;
            float faderTop=top+(mini?27:224+rackHeight),faderBottom=bottom-(mini?(wideMini?30:compact?26:50):94);
            faderBottom=std::max(faderTop+1,faderBottom);
            const float fh=faderBottom-faderTop;
            // Keep the channel name clear of the fader even at maximum gain.
            const bool showDockGain=mini&&editGesture&&drag.index==index&&(drag.action==Volume||drag.action==Pan)&&mixerControl(drag);
            const auto title=showDockGain?(drag.action==Volume?mixerReadout(t.volume)+L" dB":panLabel(t.pan)):caption;
            p.text(title,{x+4,top+3,sw-8,19},mini&&!wideMini?10.f:11.5f,showDockGain?crimson:chosen?textColor:blend(textColor,muted,.16f),!mini,1,false);
            addHit(Select,{x+1,top+2,sw-2,20},index);
            bool mono=t.channelMode==1||(t.channelMode==0&&t.audioInput&&t.inputMode!=0);
            if(!mini){bool source=!plugins[index].empty()&&(plugins[index][0]->instrument()||plugins[index][0]->araActive());if(!master)mixerButton(p,t.bus?L"Bus / Aux":t.frozen?L"Frozen":t.audioInput?L"Audio Input":source?pluto::wide(plugins[index][0]->info.name):!t.zones.empty()?d(L"Layers ",L"Слои ")+number(t.zones.size()):t.sampler?L"Sampler":L"+ Source",{x+5,top+28,sw-10-(hasTrackSource(index)?20:0),23},MixerSource,source||t.audioInput||t.frozen||t.bus,index,accent);if(hasTrackSource(index))sourceRemoveButton(p,{x+sw-24,top+28,19,23},index);
                float half=(sw-13)/2;if(!master){mixerButton(p,L"REC",{x+4,top+55,half,20},ArmAudio,t.armed,index);mixerButton(p,L"MON",{x+8+half,top+55,half,20},MonitorAudio,t.monitor,index);mixerButton(p,L"IN ▾",{x+4,top+79,half,20},MixerInput,t.audioInput,index);mixerButton(p,L"",{x+8+half,top+79,half,20},MixerFreeze,t.frozen,index);}else masterOutputDisplay(p,{x+5,top+28,sw-10,71},mono);
                eqPreview(p,{x+5,top+104,sw-10,29},index);mixerButton(p,L"+FX",{x+5,top+138,half,22},AddFx,false,index);mixerButton(p,t.fxCollapsed?number(effectCount(index))+L" FX":L"Hide",{x+9+half,top+138,half,22},ToggleFx,t.fxCollapsed,index);
                if(!t.fxCollapsed&&rows){fxScroll[index]=clamp(fxScroll[index],0,std::max(0,(int)plugins[index].size()-rows));Rect area{x+5,top+164,sw-10,rackHeight};mixerFxAreas[index]=area;size_t fxHits=hits.size();auto save=p.g.Save();p.g.SetClip(area.f(),CombineModeIntersect);int count=(int)plugins[index].size();for(int row=0;row<rows+1;row++){int slot=(int)std::floor(fxScroll[index])+row;if(slot>=count)break;fxTile(p,{area.x,area.y+(float)(slot-fxScroll[index])*22,area.w-(count>rows?9:0),20},index,slot);}p.g.Restore(save);clipHits(fxHits,area);if(count>rows)navBar(p,{area.x+area.w-7,area.y,7,area.h},1000+index,fxScroll[index],count,rows,true);}
                float ry=top+168+rackHeight;if(master)mixerButton(p,d(L"Output",L"Выход"),{x+5,ry,sw-10,21},Devices);else mixerButton(p,t.output==MasterChannel?L"→ Master":L"→ "+pluto::wide(channel(t.output).name),{x+5,ry,sw-10,21},Route,false,index);if(!master)mixerButton(p,L"Sends ▾",{x+5,ry+24,sw-10,21},SendMenu,false,index);
            }
            mixerLevels(p,{x,faderTop,sw,fh},index,mini,mono,chosen,wideMini);
            if(!mini){
                panKnob(p,{x+(sw-28)/2,bottom-70,28,28},index);
                if(std::abs(t.pan)>=.005f){
                    float labelW=(sw-32)/2;
                    p.text(panLabel(t.pan),{x+(t.pan<0?2:sw-labelW-2),bottom-68,labelW,24},9,muted,false,1,false);
                }
                const float buttonW=(sw-12)*.5f;
                mixerButton(p,L"A",{x+4,bottom-39,buttonW,16},ChannelAutomation,t.automationRead,index);
                mixerButton(p,t.channelMode==0?d(L"Auto",L"Авто"):mono?d(L"Mono",L"Моно"):d(L"ST",L"СТ"),{x+8+buttonW,bottom-39,buttonW,16},ChannelMode,t.channelMode!=0,index,accent,9.5f);
                hits.back().label=d(L"Channel format · Auto / Mono / Stereo",L"Формат канала · Авто / Моно / Стерео");
            }
            if(wideMini){
                const float knob=std::min(36.f,sw-80);
                const float xPan=x+sw-(sw-78)*.5f-1;
                panKnob(p,{xPan-knob*.5f,top+27,knob,knob},index);
                if(fh>=52){
                    p.text(L"L",{xPan-17,top+26+knob,12,12},9,textColor,false,1,false);
                    p.text(L"R",{xPan+5,top+26+knob,12,12},9,textColor,false,1,false);
                }
                const float cell=std::min(27.f,(sw-14)/4),left=x+(sw-cell*4-9)*.5f;
                auto key=[&](int n,Action a,const wchar_t*name,bool on){
                    Rect box{left+n*(cell+3),bottom-23,cell,19};
                    if(!on){
                        p.fill({box.x-1,box.y,box.w+2,box.h+1},rgbColor(0x070b0e),4);
                        orbitFinish(p,box,3,blend(raised,textColor,.19f),rgbColor(0x10151c));
                        p.line(box.x+3,box.y+.5f,box.x+box.w-3,box.y+.5f,alpha(textColor,148));
                    }
                    mixerButton(p,name,box,a,on,index);
                };
                key(master?3:0,Mute,L"M",t.mute);
                if(!master){key(1,Solo,L"S",t.solo);key(2,ArmAudio,L"REC",t.armed);key(3,MonitorAudio,L"MON",t.monitor);}
            }
            else if(compact){float by=bottom-20,cell=(sw-6)/5;auto control=[&](int n){return Rect{x+3+n*cell,by,cell,17};};mixerButton(p,L"M",control(0),Mute,t.mute,index);if(!master)mixerButton(p,L"S",control(1),Solo,t.solo,index);panKnob(p,control(2),index);if(!master){mixerButton(p,L"REC",control(3),ArmAudio,t.armed,index);mixerButton(p,L"MON",control(4),MonitorAudio,t.monitor,index);}}
            else{if(mini){panKnob(p,{x+(sw-18)/2,bottom-43,18,18},index);if(!master){mixerButton(p,L"REC",{x+3,bottom-43,17,17},ArmAudio,t.armed,index);mixerButton(p,L"MON",{x+sw-20,bottom-43,17,17},MonitorAudio,t.monitor,index);}}float by=bottom-(mini?19:20);mixerButton(p,L"M",{x+5,by,23,mini?15.f:18.f},Mute,t.mute,index);if(!master)mixerButton(p,L"S",{x+sw-28,by,23,mini?15.f:18.f},Solo,t.solo,index);}
            p.g.Restore(stripPaint);Rect hitClip=strip;if(mini&&!master){hitClip.x=std::max(hitClip.x,work.x);hitClip.w=std::max(0.f,std::min(x+sw-1,work.x+work.w-sw)-hitClip.x);}clipHits(stripHits,hitClip);
        }if(mini)navBar(p,{work.x,height-45,work.w-sw,11},15,mixerDockScroll,std::max(mixerPageTracks,(int)project.tracks.size()),mixerPageTracks);if(!mini)mixerRouting(p,{work.x,height-59-routeHeight,work.w,routeHeight},sw);
    }
