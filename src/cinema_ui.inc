    // Finite UI-thread transitions. No audio callbacks, screenshots, file reads or
    // background render loop. The existing frame limiter paces every effect.
    struct CinemaEntrance {int key=-1;ULONGLONG started=0;};
    std::array<CinemaEntrance,6>cinemaEntrances{};
    ULONGLONG cinemaUntil=0,cinemaClockOverride=0,cinemaClickTime=0,cinemaTabTime=0;
    Rect cinemaClickRect{},cinemaTabFrom{},cinemaTabTo{};ui::ButtonTone cinemaClickTone=ui::ButtonTone::Accent;
    bool cinemaClickBorderless=false;
    int cinemaTab=-1,cinemaClickContext=-1;float cinemaLastValue=0;Rect cinemaValueRect{};ULONGLONG cinemaValueTime=0;
    int cinemaContext()const{return mode+100*(settingsOpen?settingsTab+1:0)+1000*(openMenu+1)+10000*int(exportSettingsOpen)+20000*int(generatorOpen)+30000*int(deskOpen);}
    ULONGLONG cinemaNow()const{return cinemaClockOverride?cinemaClockOverride:GetTickCount64();}
    bool cinemaEnabled()const{return animationLevel==3&&motion;}
    bool cinemaAnimating()const{return cinemaEnabled()&&cinemaNow()<cinemaUntil;}
    static float cinemaEase(float t){t=std::clamp(t,0.f,1.f);return 1-std::pow(1-t,3.f);}
    void resetCinema(){cinemaUntil=cinemaClickTime=cinemaTabTime=cinemaValueTime=0;cinemaTab=-1;for(auto&s:cinemaEntrances)s={};}
    void cinemaClicked(const Hit&hit){
        if(!cinemaEnabled()||hit.rect.w<16||hit.rect.h<16||hit.rect.h>70)return;
        cinemaClickBorderless=mixerBorderlessAction(hit.action)&&mixerControl(hit);cinemaClickRect=hit.rect;cinemaClickTone=buttonActionTone(hit.action,hit.index);cinemaClickTime=cinemaNow();cinemaClickContext=cinemaContext();cinemaUntil=std::max(cinemaUntil,cinemaClickTime+300);
    }
    void cinemaEntrance(Painter&p,int channel,int key,Rect rect,bool veil=true){
        auto&state=cinemaEntrances[channel];if(!cinemaEnabled()){state.key=-1;state.started=0;return;}
        if(rect.w<10||rect.h<10){state.key=-1;return;}
        auto now=cinemaNow();if(state.key!=key){state.key=key;state.started=now;cinemaUntil=std::max(cinemaUntil,now+360);}
        float t=std::min(1.f,(now-state.started)/360.f),e=cinemaEase(t);if(t>=1)return;
        auto saved=p.g.Save();p.g.SetClip(rect.f(),CombineModeIntersect);
        if(veil)p.fill(rect,alpha(bg,(int)(22*(1-e))));
        Color light=ui::nativeColor(ui::buttonAccent(buttonPalette()));
        float travel=rect.w*e,length=std::min(120.f,rect.w*.3f),x=rect.x+travel;
        LinearGradientBrush sheen(PointF(x-length,rect.y),PointF(x+1,rect.y),alpha(light,0),alpha(light,(int)(130*(1-t))));
        p.g.FillRectangle(&sheen,x-length,rect.y+1,length,2.f);
        p.line(rect.x+1,rect.y+4,rect.x+1,rect.y+4+(rect.h-8)*e,alpha(light,(int)(105*(1-t))),1.5f);
        // Brief embers stay in the title margin and never replace note/audio data.
        for(int i=0;i<5;i++){float xx=rect.x+12+i*19+e*25,yy=rect.y+8+(i%3)*5-e*9;p.circle(xx,yy,.7f+(i%2)*.4f,alpha(light,(int)(65*std::sin(t*3.14159265f))));}
        p.g.Restore(saved);
    }
    void cinemaPanels(Painter&p){
        if(!cinemaEnabled()){resetCinema();return;}
        cinemaEntrance(p,0,editorVisible?mode+20*(maximizedPane+1):-2,editorVisible?work:Rect{},true);
        if(maximizedPane<0){cinemaEntrance(p,1,leftPanelVisible?browserTab*10+browserSub+100*vampBrowserSub:-2,leftPanelVisible?Rect{12,168,work.x-26,height-212}:Rect{},true);
            cinemaEntrance(p,2,inspectorVisible?selected:-2,inspectorVisible?Rect{width-inspectorWidth-14,168,inspectorWidth,height-212}:Rect{},true);}
        else {cinemaEntrances[1].key=cinemaEntrances[2].key=-1;}
        if(settingsOpen||exportSettingsOpen||openMenu>=0||generatorOpen||deskOpen)return;
        auto now=cinemaNow();
        for(const auto&h:hits)if(h.action==Tab&&h.index==mode){
            if(cinemaTab!=mode){cinemaTabFrom=cinemaTabTo.w>0?cinemaTabTo:h.rect;cinemaTabTo=h.rect;cinemaTab=mode;cinemaTabTime=now;cinemaUntil=std::max(cinemaUntil,now+260);}
            if(now-cinemaTabTime<260){float e=cinemaEase((now-cinemaTabTime)/260.f);Rect r{cinemaTabFrom.x+(cinemaTabTo.x-cinemaTabFrom.x)*e,cinemaTabTo.y,cinemaTabFrom.w+(cinemaTabTo.w-cinemaTabFrom.w)*e,cinemaTabTo.h};p.line(r.x+7,r.y+r.h-2,r.x+r.w-7,r.y+r.h-2,alpha(textColor,(int)(160*(1-e))),1.3f);}break;
        }
        if(now-cinemaEntrances[0].started<360){
            // Reveal the actual rows/pads/sections in sequence; no synthetic
            // meters or notes and no changes to their hit rectangles.
            int order=0;for(const auto&hit:hits){bool row=(mode==0||mode==2||mode==3)&&hit.action==Select&&hit.rect.h<=100;
                bool pad=mode==4&&hit.action==AudioPad,section=mode==9&&hit.action==ArrangerCommand&&hit.index==11&&hit.rect.h>=40;
                if((!row&&!pad&&!section)||hit.rect.x<work.x||hit.rect.x+hit.rect.w>work.x+work.w||order>=24)continue;
                float t=((float)(now-cinemaEntrances[0].started)-order++*8)/170.f;if(t<=0||t>=1)continue;float strength=std::sin(t*3.14159265f);auto r=hit.rect;
                Color ink=mode==2?Color(255,110,159,232):pad?Color(255,72,199,199):section?Color(255,231,204,97):ui::nativeColor(ui::buttonAccent(buttonPalette()));
                if(row)p.line(r.x+2,r.y+4,r.x+2,r.y+r.h-4,alpha(ink,(int)(145*strength)),2);
                else {GraphicsPath outline;ui::buttonPath(outline,{r.x+1,r.y+1,r.w-2,r.h-2},4);Pen pen(alpha(ink,(int)(150*strength)),1.3f);p.g.DrawPath(&pen,&outline);}
            }
            float t=(now-cinemaEntrances[0].started)/360.f,strength=std::sin(t*3.14159265f);
            if(mode==1&&piano.h>0)for(int pitch=octave;pitch<octave+pianoKeys;pitch++)if(pitch%12==0){float y=piano.y+(octave+pianoKeys-1-pitch)*pianoRow+pianoRow*.5f;p.circle(work.x+57,y,2+2*(1-t),Color((BYTE)(140*strength),179,146,237));}
            if(mode==7&&automationPlot.w>0){int visible=0;for(const auto&point:channel(selected).automation){if(point.beat<automationStart||point.beat>automationStart+automationSpan)continue;if(visible++>=24)break;float x=automationPlot.x+(float)((point.beat-automationStart)/automationSpan)*automationPlot.w,y=automationPlot.y+(1-point.value)*automationPlot.h;Pen ring(Color((BYTE)(130*strength),72,199,199),1.2f);float radius=4+5*(1-t);p.g.DrawEllipse(&ring,x-radius,y-radius,radius*2,radius*2);}}
        }
        if(engine.playing){
            float pulse=(float)std::pow(std::max(0.,1-std::fmod(std::max(0.,engine.beat.load()),1.)),3);
            const auto play=transportPlayButton();
            p.circle(play.x+play.w-5,play.y+headerLift()+play.h*.5f,1+1.5f*pulse,Color((BYTE)(55+110*pulse),73,201,139));
            if(mode==2){auto grid=sequencerGrid();double step=engine.beat.load()*4-sequencerPage*16-sequencerStepStart;float x=grid.x+(float)std::floor(step)*sequencerStepWidth();if(step>=0&&x<grid.x+grid.w){float w=std::min(sequencerStepWidth(),grid.x+grid.w-x);p.fill({x,grid.y,std::max(0.f,w),grid.h},Color((BYTE)(8+10*pulse),110,159,232));p.line(x,grid.y-3,x+w,grid.y-3,Color((BYTE)(100+100*pulse),110,159,232),2);}}
            if(mode==7&&automationPlot.w>0){float x=automationPlot.x+(float)((engine.beat.load()-automationStart)/automationSpan)*automationPlot.w;if(x>=automationPlot.x&&x<=automationPlot.x+automationPlot.w){p.fill({x-2,automationPlot.y,4,automationPlot.h},Color((BYTE)(20+20*pulse),72,199,199));p.circle(x,automationPlot.y-4,2.5f,Color(255,72,199,199));}}
        }
        if(mode==1&&piano.h>0){for(int note:keyPitch)if(note>=octave&&note<octave+pianoKeys){float y=piano.y+(octave+pianoKeys-1-note)*pianoRow;p.line(piano.x,y+pianoRow*.5f,piano.x+std::min(40.f,piano.w),y+pianoRow*.5f,Color(80,73,201,139),1);}}
    }
    void cinemaModals(Painter&p){
        if(!cinemaEnabled())return;
        int key=-1;Rect r{};
        if(deskOpen){key=200+deskTab;r=deskBox;}
        else if(generatorOpen){key=100+generatorTab;r=generatorBox;}
        else if(settingsOpen){key=settingsTab;r={std::max(24.f,(width-800)/2),std::max(30.f,(height-590)/2),800,590};}
        else if(exportSettingsOpen){key=300;r={std::max(15.f,(width-700)/2),std::max(20.f,(height-660)/2),700,660};}
        if(r.w>0){cinemaEntrance(p,3,key,{r.x+18,r.y+110,r.w-36,r.h-130},true);}
        else {cinemaEntrances[3].key=-1;}
        if(openMenu>=0)cinemaEntrance(p,4,openMenu,menuDrop,true);else cinemaEntrances[4].key=-1;
        auto now=cinemaNow();
        if(generatorOpen){auto r=generatorBox;int seed=(int)((generatorTab==0?rhythmOptions.seed:generatorTab==1?harmonyOptions.seed:melodyOptions.seed)%1000000);cinemaEntrance(p,5,seed*10+generatorTab,{r.x+20,r.y+(generatorTab==0?502.f:372.f),r.w-40,generatorTab==0?61.f:191.f},true);}else cinemaEntrances[5].key=-1;
        if(cinemaClickTime&&cinemaClickContext==cinemaContext()&&now-cinemaClickTime<300){
            auto r=cinemaClickRect;float t=(now-cinemaClickTime)/300.f,e=cinemaEase(t);ui::ButtonState tone;tone.tone=cinemaClickTone;auto c=ui::nativeColor(ui::buttonStateAccent(buttonPalette(),tone));
            if(!cinemaClickBorderless){GraphicsPath ring;ui::buttonPath(ring,{r.x+1,r.y+1,r.w-2,r.h-2},ui::buttonRadius(r.f()));Pen edge(alpha(c,(int)(135*(1-e))),1.8f);p.g.DrawPath(&edge,&ring);}
            float x=r.x+4+(r.w-8)*e;p.line(r.x+4,r.y+r.h-2,x,r.y+r.h-2,alpha(c,(int)(200*(1-t))),1.7f);
        }
        // Fine parameter changes leave a finite halo on the actual edited control.
        if(editGesture&&(drag.action==Volume||drag.action==Pan||drag.action==SidechainGain)){
            float value=drag.action==SidechainGain?(sidechainSend(drag.index,drag.extra)?sidechainSend(drag.index,drag.extra)->gain:0):drag.action==Pan?channel(drag.index).pan:channel(drag.index).volume;
            if(cinemaLastValue!=value){cinemaValueRect=drag.rect;cinemaValueTime=now;cinemaLastValue=value;cinemaUntil=std::max(cinemaUntil,now+380);}
        }
        if(cinemaValueTime&&now-cinemaValueTime<380){float f=1-(now-cinemaValueTime)/380.f;auto r=cinemaValueRect;Pen pen(Color((BYTE)(140*f),72,199,199),1.2f);GraphicsPath path;ui::buttonPath(path,r.f(),3);p.g.DrawPath(&pen,&path);}
    }
