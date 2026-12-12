    float dockHeight()const{return maximizedPane>=0||!mixerDockVisible||!editorVisible||(mode!=0&&mode!=2)?0:mixerDockHeight;}
    void toggleMaximize(int pane){if(editGesture)mouseUp();if(pane<5||pane==7||pane==8||pane==9)editorVisible=true;if(pane==5)leftPanelVisible=true;if(pane==6)inspectorVisible=true;if(maximizedPane==pane){maximizedPane=-1;if(maximizeRestoreMode>=0)mode=maximizeRestoreMode;maximizeRestoreMode=-1;}else{maximizeRestoreMode=(pane==8||(pane==3&&(mode==0||mode==2)))?mode:-1;maximizedPane=pane;if(pane==8){mixerDockVisible=true;mode=3;}else if((pane>=0&&pane<=4)||pane==7||pane==9)mode=pane;}canvasScrollX=canvasScrollY=0;InvalidateRect(window,nullptr,FALSE);}
    struct ScrollThumb { float length, travel, offset; };
    static ScrollThumb scrollThumb(const NavBar& bar){
        const float length=bar.vertical?bar.rail.h:bar.rail.w;
        const float thumb=std::min(length,std::max(24.f,length*float(bar.page/bar.total)));
        const float travel=length-thumb;
        const float offset=bar.total>bar.page?travel*float(bar.value/(bar.total-bar.page)):0;
        return {thumb,travel,offset};
    }
    void navBar(Painter&p,Rect rail,int id,double value,double total,double page,bool vertical=false){
        if(rail.w<=4||rail.h<=4||page<=0)return;
        total=std::max(page,total);
        NavBar bar{rail,id,clamp(value,0,total-page),total,page,vertical};
        const auto thumb=scrollThumb(bar);
        const bool active=editGesture&&drag.action==NavScrollbar&&activeNav.id==id;
        const Rect handle=vertical?Rect{rail.x+2,rail.y+thumb.offset,rail.w-4,thumb.length}
                                  :Rect{rail.x+thumb.offset,rail.y+2,thumb.length,rail.h-4};
        p.fill(rail,raised,5);
        p.fill(handle,total>page?blend(muted,crimson,active?.58f:.28f):lineColor,4);
        if(total>page&&id==2){
            const float cx=handle.x+handle.w*.5f,cy=handle.y+handle.h*.5f;
            for(float x:{cx-3,cx,cx+3})p.line(x,cy-3,x,cy+3,alpha(textColor,160));
        }
        navBars.push_back(bar);
        addHit(NavScrollbar,rail,int(navBars.size())-1);
    }
    void setNavigation(int id,double value){if(id>=1000&&id<=1000+MasterChannel){fxScroll[id-1000]=value;InvalidateRect(window,nullptr,FALSE);return;}switch(id){case 15:mixerDockScroll=value;break;case 14:sequencerStepStart=clamp(value,0,std::max(0.,sequencerSteps()-sequencerVisibleSteps()));break;case 13:arrangerRoleOffset=(int)std::round(value);break;case 0:viewStart=value;break;case 1:trackOffset=(int)std::round(value);break;case 2:pianoStart=clamp(value,0,std::max(0.,pianoTimelineLength()-pianoSpan));break;case 3:octave=128-pianoKeys-(int)std::round(value);break;case 4:sequencerPage=(int)clamp(std::round(value),0,64-sequencerBars);break;case 5:browserScroll=(int)std::round(value);break;case 6:slotOffset=(int)std::round(value);break;case 7:audioStart=value;break;case 11:playlistRowOffset=clamp(value,0,playlistLayout.maxOffset());break;case 12:projectTreeScroll=(int)std::round(value);break;case 10:automationStart=value;normalizeAutomationView();break;case 8:case 9:folderScroll[id-8]=(int)std::round(value);folderFocus=id-8;break;}normalizeView();InvalidateRect(window,nullptr,FALSE);}
    void navDrag(float x,float y){
        const auto&bar=activeNav;
        const auto thumb=scrollThumb(bar);
        const float at=bar.vertical?y-bar.rail.y:x-bar.rail.x;
        const double value=thumb.travel>0?(at-navGrab)/thumb.travel*(bar.total-bar.page):0;
        setNavigation(bar.id,clamp(value,0,bar.total-bar.page));
    }
    void beginNav(int index,float x,float y){
        if(index<0||index>=int(navBars.size()))return;
        activeNav=navBars[index];
        const auto&bar=activeNav;
        const auto thumb=scrollThumb(bar);
        const float at=bar.vertical?y-bar.rail.y:x-bar.rail.x;
        navGrab=at>=thumb.offset&&at<=thumb.offset+thumb.length?at-thumb.offset:thumb.length/2;
        drag={NavScrollbar,bar.rail,0,80};
        editGesture=true;
        SetCapture(window);
        navDrag(x,y);
    }
    void navigationChrome(Painter&p){
        if(maximizedPane<0){
            if(leftPanelVisible){button(p,L"□",{work.x-65,146,22,22},MaximizePane,false,5);button(p,L"×",{work.x-40,146,22,22},ClosePane,false,5);}
            if(inspectorVisible){float x=width-69;button(p,L"□",{x,146,22,22},MaximizePane,false,6);button(p,L"×",{x+25,146,22,22},ClosePane,false,6);}
        }
        if(maximizedPane==5||maximizedPane==6){button(p,L"□",{width-83,146,26,24},MaximizePane,true,maximizedPane);button(p,L"×",{width-51,146,26,24},ClosePane,false,maximizedPane);return;}
        if(editorVisible&&mode==1){float right=work.x+work.w,h=pianoToolbarCollapsed?20.f:24.f;button(p,L"⋯",{right-105,work.y,24,h},PianoToolbarMenu);button(p,L"",{right-78,work.y,24,h},PianoToolbarToggle,pianoToolbarCollapsed);button(p,L"□",{right-51,work.y,24,h},MaximizePane,maximizedPane>=0,maximizedPane>=0?maximizedPane:mode);button(p,L"×",{right-24,work.y,24,h},ClosePane,false,maximizedPane>=0?maximizedPane:mode);}
        else if(editorVisible){button(p,L"⋯",{work.x+work.w-90,work.y,26,25},WorkflowTools);button(p,L"□",{work.x+work.w-59,work.y,26,25},MaximizePane,maximizedPane>=0,maximizedPane>=0?maximizedPane:mode);button(p,L"×",{work.x+work.w-28,work.y,26,25},ClosePane,false,maximizedPane>=0?maximizedPane:mode);}
        if(!editorVisible&&maximizedPane<0)return;
        if(mode==7){navBar(p,{automationPlot.x,automationPlot.y+automationPlot.h+8,automationPlot.w,13},10,automationStart,std::max(project.bars*4.,automationSpan),automationSpan);return;}
        if(mode==0){navBar(p,{arrangement.x,arrangement.y+arrangement.h+3,arrangement.w,13},0,viewStart,std::max(project.bars*4.,visibleBars*4),visibleBars*4);navBar(p,{arrangement.x+arrangement.w+3,arrangement.y,13,arrangement.h},11,playlistRowOffset,playlistLayout.maxOffset()+std::max(1.,playlistLayout.end(playlistRowOffset)-playlistRowOffset),std::max(1.,playlistLayout.end(playlistRowOffset)-playlistRowOffset),true);}
        if(mode==1&&selected!=MasterChannel){pianoHorizontalNav(p);navBar(p,{piano.x+piano.w+3,piano.y,13,piano.h},3,128-pianoKeys-octave,128,pianoKeys,true);}
        if(mode==2){auto grid=sequencerGrid();navBar(p,{grid.x,grid.y+grid.h+3,grid.w,13},14,sequencerStepStart,sequencerSteps(),sequencerVisibleSteps());navBar(p,{work.x+work.w-14,grid.y,13,grid.h},1,trackOffset,project.tracks.size(),sequencerRows(),true);}
        if(mode==3)navBar(p,{work.x,height-50,work.w,13},1,trackOffset,project.tracks.size(),mixerPageTracks);
        if(mode==4&&!stemLabTab&&selected!=MasterChannel&&editingSample())navBar(p,{audioWave.x,audioWave.y+audioWave.h+3,audioWave.w,13},7,audioStart,editingSample()->left.size()/double(editingSample()->rate),audioSpan);
        if(maximizedPane<0&&mixerDockVisible&&(mode==0||mode==2)){button(p,L"□",{work.x+work.w-55,mixerDockHeaderY(),24,20},MaximizePane,false,8);button(p,L"×",{work.x+work.w-27,mixerDockHeaderY(),24,20},ClosePane,false,8);}
    }
    bool navigationKey(UINT key,bool control,bool alt){if(control)return false;bool horizontal=key==VK_LEFT||key==VK_RIGHT,vertical=key==VK_UP||key==VK_DOWN;if(!horizontal&&!vertical)return false;if(alt&&mode!=1)return false;if(!editorVisible&&navigationFocus==0)return false;if(mode==1&&navigationFocus==0&&!noteSelection.empty())return false;int direction=key==VK_LEFT||key==VK_UP?-1:1;
        if(navigationFocus==1){if(vertical)setNavigation(5,clamp(browserScroll+direction,0,std::max(0,(int)browserEntries.size()-browserVisibleRows)));return true;}if(navigationFocus==2){if(vertical)setNavigation(6,clamp(slotOffset+direction,0,12));return true;}
        if(mode==9){setNavigation(13,clamp(arrangerRoleOffset+direction,0,std::max(0,(int)project.tracks.size()-arrangerRoleRows)));return true;}if(mode==4&&stemLabTab)return true;if(mode==0&&vertical){setNavigation(11,clamp(playlistRowOffset+direction,0,playlistLayout.maxOffset()));return true;}if(mode==0||mode==2||mode==3){if(vertical||mode==3)setNavigation(1,clamp(trackOffset+direction,0,std::max(0,(int)project.tracks.size()-(mode==3?mixerPageTracks:mode==2?sequencerRows():8))));else if(mode==0)setNavigation(0,clamp(viewStart+direction*std::max(.25,visibleBars/4),0,std::max(0.,project.bars*4.-visibleBars*4)));else setNavigation(4,clamp(sequencerPage+direction,0,64-sequencerBars));}
        if(mode==1&&selected!=MasterChannel){if(vertical)setNavigation(3,clamp(128-pianoKeys-octave+direction*3,0,128-pianoKeys));else setNavigation(2,clamp(pianoStart+direction*pianoSpan*.1,0,std::max(0.,pianoTimelineLength()-pianoSpan)));}
        if(mode==4&&selected!=MasterChannel&&editingSample()){if(horizontal)setNavigation(7,clamp(audioStart+direction*audioSpan*.1,0,std::max(0.,editingSample()->left.size()/double(editingSample()->rate)-audioSpan)));}return true;
    }
