    bool playlistStretch=false;
    PlaylistClipEdit playlistClipEdit=PlaylistClipEdit::None;
    std::tuple<int,int,PlaylistClipEdit>playlistHover{-1,-1,PlaylistClipEdit::None};
    struct PlaylistClipHit {int track=-1,index=-1;PlaylistClipEdit edit=PlaylistClipEdit::None;Rect rect;};
    static int playlistPatternId(const Track&t,int id){
        return id>0&&id<=int(t.patterns.size())?id:0;
    }
    static std::string playlistClipLabel(const Track&t,const Clip&c,bool audio){
        if(!c.name.empty())return c.name;
        if(audio)return t.name;
        int id=playlistPatternId(t,c.pattern);
        const auto&name=id?t.patterns[id-1].name:t.patternName;
        return name.empty()?"Pattern "+std::to_string(id+1):name;
    }
    Rect playlistClipRect(int track,const Clip&c)const{return playlistClipRectAtRow(playlistRowIndex(track),c);}
    Rect playlistClipRectAtRow(int row,const Clip&c)const{
        if(row<0||row>=playlistLayout.count()||visibleBars<=0)return{};
        float unit=arrangement.w/(float)(visibleBars*4);return{arrangement.x+(float)(c.beat-viewStart)*unit+1,arrangement.y+playlistLayout.y(row,playlistRowOffset)+3,std::max(1.f,(float)c.length*unit-2),std::max(1.f,playlistLayout.height(row)-6)};}
    float playlistFadeX(const Clip&c,Rect r,bool in)const{return playlistFadeX(c,r,in,songClock(project));}
    float playlistFadeX(const Clip&c,Rect r,bool in,const TempoMap&clock)const{
        if(!(c.length>0))return r.x;
        double duration=clock.duration(c.beat,c.beat+c.length),second=in?c.fadeIn:duration-c.fadeOut;double beat=clock.beat(clock.seconds(c.beat)+second);float x=r.x+(float)((beat-c.beat)/c.length)*r.w;return(float)clamp(x,r.x+11,r.x+r.w-11);}
    PlaylistClipHit playlistClipHit(float x,float y,const TempoMap*clock=nullptr)const{
        PlaylistClipHit hit;
        if(!arrangement.contains(x,y))return hit;
        int row=playlistLayout.hit(y-arrangement.y,playlistRowOffset);
        if(row<0||row>=int(projectRows.size())||projectRows[row].folder)return hit;
        int track=projectRows[row].id;
        if(track<0||track>=int(project.tracks.size()))return hit;
        const auto&t=project.tracks[track];
        for(int i=(int)t.clips.size()-1;i>=0;i--){auto&c=t.clips[i];auto r=playlistClipRectAtRow(row,c);if(!r.contains(x,y))continue;hit={track,i,PlaylistClipEdit::None,r};bool audio=(bool)clipAudio(t,c);
            if(audio&&r.w>=40&&r.h>=16&&std::abs(y-(r.y+6))<=6){
                // Construct a clock only when hit-testing a handle outside a paint pass.
                std::optional<TempoMap> localClock;
                if(!clock){localClock.emplace(songClock(project));clock=&*localClock;}
                float a=playlistFadeX(c,r,true,*clock),b=playlistFadeX(c,r,false,*clock);
                if(std::abs(x-a)<=6||std::abs(x-b)<=6){hit.edit=std::abs(x-a)<=std::abs(x-b)?PlaylistClipEdit::FadeIn:PlaylistClipEdit::FadeOut;return hit;}}
            float edge=std::min(5.f,r.w*.2f);if(audio&&x<=r.x+edge)hit.edit=PlaylistClipEdit::TrimStart;else if(x>=r.x+r.w-edge)hit.edit=audio&&playlistStretch?PlaylistClipEdit::StretchEnd:PlaylistClipEdit::TrimEnd;else if(y<=r.y+std::min(18.f,r.h))hit.edit=PlaylistClipEdit::Move;return hit;
        }return hit;
    }
    bool playlistClipOwnsPointer(float x,float y)const{auto hit=playlistClipHit(x,y);return hit.edit!=PlaylistClipEdit::None;}
    void updatePlaylistHover(float x,float y){auto hit=editorVisible&&mode==0?playlistClipHit(x,y):PlaylistClipHit{};auto key=std::make_tuple(hit.track,hit.index,hit.edit);if(key!=playlistHover){playlistHover=key;InvalidateRect(window,nullptr,FALSE);}}
    bool playlistClipCursor(float x,float y){if(!editorVisible||mode!=0||tool>1||settingsOpen||exportSettingsOpen||openMenu>=0)return false;auto h=playlistClipHit(x,y);if(h.track<0||project.tracks[h.track].frozen)return false;auto id=h.edit==PlaylistClipEdit::Move?IDC_HAND:(h.edit==PlaylistClipEdit::FadeIn||h.edit==PlaylistClipEdit::FadeOut)?IDC_CROSS:(h.edit==PlaylistClipEdit::TrimStart||h.edit==PlaylistClipEdit::TrimEnd||h.edit==PlaylistClipEdit::StretchEnd)?IDC_SIZEWE:IDC_ARROW;SetCursor(LoadCursorW(nullptr,id));return true;}
    Clip playlistClipPreview(const Clip&c)const{return playlistClipPreview(c,songClock(project));}
    Clip playlistClipPreview(const Clip&c,const TempoMap&clock)const{
        if(std::abs(clipGestureDelta)<1e-9||drag.index<0||drag.index>=int(project.tracks.size()))return c;
        double minimum=snapping&&!(GetKeyState(VK_MENU)&0x8000)?std::min(snapStep,c.length):.01;
        if(playlistClipEdit==PlaylistClipEdit::TrimStart)return trimAudioStart(c,c.beat+clipGestureDelta,clock,minimum);
        auto audio=clipAudio(project.tracks[drag.index],c);
        if(playlistClipEdit==PlaylistClipEdit::TrimEnd){if(audio)return trimAudioEnd(c,c.beat+c.length+clipGestureDelta,*audio,clock,minimum);Clip out=c;out.length=clamp(c.length+clipGestureDelta,minimum,16384-c.beat);return out;}
        if(playlistClipEdit==PlaylistClipEdit::StretchEnd&&audio)return stretchAudioEnd(c,c.beat+c.length+clipGestureDelta,*audio,clock,minimum);
        Clip out=c;if(playlistClipEdit==PlaylistClipEdit::FadeIn)out.fadeIn=clamp(oldValue+clipGestureDelta,0,clock.duration(c.beat,c.beat+c.length));if(playlistClipEdit==PlaylistClipEdit::FadeOut)out.fadeOut=clamp(oldValue-clipGestureDelta,0,clock.duration(c.beat,c.beat+c.length));return out;
    }
    void drawPlaylistClipChrome(Painter&p,const Clip&c,Rect r,Color color,const std::string&label,bool audio,bool chosen,const TempoMap&clock,const PlaylistClipHit&hit){
        bool hover=hoverMouseInside&&r.contains(gestureX,gestureY)&&arrangement.contains(gestureX,gestureY);
        float header=std::min(18.f,r.h);
        if(c.muted)p.fill(r,alpha(bg,148));
        auto ink=c.muted?muted:blend(color,textColor,.57f);
        float left=std::max(r.x,arrangement.x),right=std::min(r.x+r.w,arrangement.x+arrangement.w);
        float span=right-left;
        if(r.h>24&&span>=28){
            p.fill({left,r.y,span,header},alpha(color,c.muted?13:chosen?64:hover?75:42),2);
            p.line(left,r.y+header,right,r.y+header,alpha(color,78));
        }
        if(span>=30){
            bool handles=audio&&r.w>=40&&r.h>=16&&(chosen||hover);
            float pad=handles?20.f:7.f;
            bool icon=span>=99&&r.h>=31;
            if(icon)ui::drawPreviewIcon(p.g,{right-(handles?31.f:19.f),r.y,14,header},
                c.muted?ui::ButtonIcon::VolumeX:audio?ui::ButtonIcon::AudioLines:ui::ButtonIcon::Piano,RGB(ink.GetR(),ink.GetG(),ink.GetB()),12);
            float labelWidth=span-pad-(icon?(handles?35:23):handles?20:5);
            if(labelWidth>15){
                if(audio||r.h<=24){
                    // Local contrast preserves the full-height sample drawing outside its short caption.
                    float width=std::min(labelWidth,12+p.labelWidth(pluto::wide(label),11,true));
                    p.fill({left+pad-3,r.y+1,width,header-2},alpha(bg,178),3);
                }
                p.text(pluto::wide(label)+(audio&&c.warp?L"  ↔":L""),{left+pad,r.y,labelWidth,header},
                       10.8f+2*(float)playlistZoomY,ink,chosen,0,false);
            }
        }
        if(!audio||!(c.length>0))return;float bottom=r.y+r.h-1,top=r.y+std::min(header,r.h*.3f);
        auto fade=[&](bool in){double seconds=in?c.fadeIn:c.fadeOut;if(seconds<=0||bottom<=top)return;double b=in?clock.beat(clock.seconds(c.beat)+seconds):clock.beat(clock.seconds(c.beat+c.length)-seconds);float at=r.x+(float)((b-c.beat)/c.length)*r.w,edge=in?r.x:r.x+r.w;
            float px=edge,py=bottom;
            int shape=std::max(0,c.fadeShape);
            for(int j=1;j<=20;j++){
                float xx=edge+(at-edge)*j/20,yy=bottom-(bottom-top)*fadeValue(j/20.,shape);
                PointF points[4]={{px,top},{px,py},{xx,yy},{xx,top}};SolidBrush shade(alpha(bg,155));p.g.FillPolygon(&shade,points,4);
                p.line(px,py,xx,yy,alpha(textColor,220),1.4f);px=xx;py=yy;
            }
        };fade(true);fade(false);
        if((chosen||hover)&&r.w>=40&&r.h>=16){for(bool in:{true,false}){float x=playlistFadeX(c,r,in,clock);bool active=hover&&hit.edit==(in?PlaylistClipEdit::FadeIn:PlaylistClipEdit::FadeOut);p.fill({x-4,r.y+2,8,8},active?textColor:color,2);p.line(x-2,r.y+6,x+2,r.y+6,bg,1);}p.line(r.x+2,r.y+std::min(header+3,r.h*.6f),r.x+2,bottom-2,alpha(color,210),2);p.line(r.x+r.w-2,r.y+std::min(header+3,r.h*.6f),r.x+r.w-2,bottom-2,alpha(color,210),2);}
    }
    void queuePlaylistWarp(int track,int index,const Clip&clip){
        if(warpBusy)throw std::runtime_error("Wait for Warp processing to finish");if(warpWorker.joinable())warpWorker.join();auto source=clipAudio(project.tracks.at(track),clip);if(!source)throw std::runtime_error("This clip has no audio");warpJobs={{track,index,clip,source,{}}};warpRevision=poolRevision;warpResult.reset();warpError.clear();warpCompleted=0;warpDone=false;warpBusy=true;auto clock=songClock(project);
        warpWorker=std::thread([this,clock]{try{warpJobs[0].result=renderWarp(*warpJobs[0].source,warpJobs[0].clip,clock);warpResult=warpJobs[0].result;warpCompleted=1;}catch(const std::exception&e){warpError=e.what();}warpDone=true;});refreshLoading();
    }
