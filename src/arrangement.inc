    #include "playlist_dense.inc"
    void paintPlaylistNotes(Painter&p,const Track&t,const Clip&c,Rect r,float start,float unit,Color color){
        const auto&notes=patternNotes(t,c.pattern);
        const double length=patternLength(t,c.pattern);
        if(notes.empty()||!(length>0)||!(unit>0)||!(c.length>0))return;
        const double first=c.beat-std::fmod(c.patternOffset,length);
        const double visibleA=std::max(c.beat,viewStart-2/unit),visibleB=std::min(c.beat+c.length,viewStart+visibleBars*4+2/unit);
        if(visibleB<=visibleA)return;
        auto&summary=playlistNoteSummary(notes,length);
        const double begin=first+std::max(0.,std::floor((visibleA-first-summary.tail)/length))*length;
        const double workEstimate=std::ceil((visibleB-begin)/length)*notes.size();
        if(workEstimate>std::max(16384.,double(arrangement.w)*12)){
            paintDensePlaylistNotes(p,summary,notes,c,r,first,unit,color);
            return;
        }
        // Keep the original subpixel positioning and overdraw at normal density.
        float w=(float)c.length*unit;
        for(double base=begin;base<visibleB;base+=length){
            for(auto&n:notes){
                double beat=base+n.beat,end=std::min(beat+n.length,c.beat+c.length);
                if(end<visibleA||beat>visibleB||n.muted)continue;
                float xx=arrangement.x+(float)(std::max(beat,c.beat)-viewStart)*unit,yy=r.y+r.h-4-(n.pitch%24)*std::max(.25f,(r.h-17)/24);
                if(xx>arrangement.x+arrangement.w)continue;
                p.line(xx,yy,std::min(arrangement.x+(float)(end-viewStart)*unit,start+w-2),yy,blend(color,textColor,.19f),std::clamp(r.h*.035f,1.f,2.4f));
            }
        }
    }
    float playlistHeaderWidth()const{return std::clamp(work.w*.18f,154.f,202.f);}
    void playlist(Painter&p){
        preparePlaylistView();
        refreshProjectRows();
        constexpr float zoomGap=9,barWidth=100,toolbarGap=8;
        constexpr float toolWidth=69,addWidth=26,countWidth=31;
        const float barX=editorHeaderRight()-barWidth;
        const float zoomBudget=barX-work.x-(toolWidth+addWidth+countWidth+3*toolbarGap);
        const float zoomWidth=std::min(119.f,(zoomBudget-3*zoomGap)/3);
        float controlX=work.x;
        scalar(p,{controlX,work.y-3,zoomWidth,30},1,playlistZoomX,d(L"Time  ",L"Время  ")+number(playlistZoomX*100)+L"%");
        controlX+=zoomWidth+zoomGap;
        scalar(p,{controlX,work.y-3,zoomWidth,30},2,playlistZoomY,d(L"Height  ",L"Высота  ")+number(playlistZoomY*100)+L"%");
        controlX+=zoomWidth+zoomGap;
        scalar(p,{controlX,work.y-3,zoomWidth,30},3,std::log(waveformZoom)/std::log(16.),d(L"Waveform  ",L"Волна  ")+number(waveformZoom,1)+L"×");
        controlX+=zoomWidth+zoomGap;
        button(p,L"Tools ▾",{controlX,work.y,toolWidth,24},PlaylistCustomize);
        controlX+=toolWidth+toolbarGap;
        button(p,L"+",{controlX,work.y,addWidth,24},AddTrack);
        controlX+=addWidth+toolbarGap;
        button(p,d(L"Add tracks",L"Добавить дорожки"),{controlX,work.y,countWidth,24},AddTrackCount);
        button(p,ui::barCount(project.bars),{barX,work.y,barWidth,24},BarsUp);
        bool narrow=work.w<750;float y=work.y+33,x=work.x;int visible=0;for(int i=0;i<7;i++)if(playlistToolMask&(1u<<i)){if(playlistTwoRows&&visible==4){y+=27;x=work.x;}button(p,L"",{x,y,24,23},PianoTool,tool==i,i);x+=27;visible++;}
        if(playlistTwoRows){y=work.y+33;x=work.x+4*27+9;}else x+=6;
        std::wstring snap=snapping?(snapStep>=4?L"1 bar":L"1/"+number(4/snapStep)):L"Off";button(p,snap+L" ▾",{x,y,69,23},PianoSnap,snapping);x+=74;
        button(p,ui::patternLabel(selected==MasterChannel?1:channel(selected).activePattern+1)+L" ▾",{x,y,77,23},PatternMenu);x+=82;button(p,L"+",{x,y,24,23},NewPattern);x+=29;
        if(!narrow){button(p,L"REC",{x,y,44,23},Record,audioRecording);x+=49;}button(p,narrow?L"↔":L"Stretch",{x,y,narrow?26.f:58.f,23},PlaylistStretch,playlistStretch);x+=narrow?31:63;
        button(p,L"Auto",{x,y,45,23},AutoOverlay,automationVisible&&!tempoAutomation);x+=50;button(p,L"BPM",{x,y,45,23},AutoTempo,automationVisible&&tempoAutomation);
        if(automationVisible){float ay=work.y+(playlistTwoRows?91:64);automationToolbar(p,work.x,ay,std::max(1.f,work.w-190),true);button(p,tempoAutomation?L"Tempo":pluto::wide(channel(selected).automationName)+L" ▾",{work.x+work.w-185,ay,115,23},AutoTarget,true,selected);button(p,L"Last touched",{work.x+work.w-66,ay,28,23},AutoLastTouched);button(p,L"□",{work.x+work.w-32,ay,30,23},Tab,false,7);}
        float bottom=playlistContentBottom(),timeline=playlistTimelineY();automationHeight=(float)clamp(automationHeight,48,std::max(48.f,bottom-timeline-174));float available=bottom-timeline;trackHeight=24+180*(float)playlistZoomY;float headerWidth=playlistHeaderWidth();arrangement={work.x+headerWidth,timeline,work.w-headerWidth-18,std::max(24.f,available)};layoutPlaylistRows();revealPendingTrack();float gridBottom=timeline+std::max(0.f,std::min(arrangement.h,playlistLayout.edges.back()-playlistLayout.position(playlistRowOffset)));p.fill({work.x,timeline-27,work.w,arrangement.h+27},panel,5);if(uiTheme==3)p.fill(arrangement,bg,4);else paintSpaceBackdrop(p,arrangement);float unit=arrangement.w/(float)(visibleBars*4);
        if(project.loopEnd>project.loopStart){float a=arrangement.x+(float)(project.loopStart-viewStart)*unit,b=arrangement.x+(float)(project.loopEnd-viewStart)*unit;a=clamp(a,arrangement.x,arrangement.x+arrangement.w);b=clamp(b,arrangement.x,arrangement.x+arrangement.w);if(b>a){p.fill({a,timeline-24,b-a,arrangement.h+24},alpha(project.rangeEnabled?crimson:muted,18));p.fill({a,timeline-24,b-a,24},alpha(project.rangeEnabled?crimson:muted,56),3);p.line(a,timeline-24,b,timeline-24,project.rangeEnabled?crimson:muted,2);p.fill({a,timeline-23,3,22},project.rangeEnabled?crimson:muted);p.fill({b-3,timeline-23,3,22},project.rangeEnabled?crimson:muted);}p.text(number((project.loopEnd-project.loopStart)/4,2)+L" bars",{work.x+4,timeline-25,headerWidth-7,22},9,project.rangeEnabled?crimson:muted,true);}
        auto clock=songClock(project);auto ruler=playlistRuler(viewStart,visibleBars*4,arrangement.w,snapStep,clock);double grid=ruler.gridStep;auto rulerState=p.g.Save();p.g.SetClip(RectF(arrangement.x,timeline-26,arrangement.w,arrangement.h+26),CombineModeIntersect);
        for(double beat=std::ceil((viewStart-1e-7)/grid)*grid;beat<=viewStart+visibleBars*4+1e-7;beat+=grid){float x=arrangement.x+(float)(beat-viewStart)*unit;bool bar=std::abs(beat-clock.barStart(beat))<1e-7;p.line(x,timeline,x,gridBottom,bar?barGridColor:blend(bg,lineColor,.36f),bar?1.2f:1);}
        if(unit>=6)for(double beat=std::ceil(viewStart);beat<=viewStart+visibleBars*4+1e-7;beat++){float x=arrangement.x+(float)(beat-viewStart)*unit;bool bar=std::abs(beat-clock.barStart(beat))<1e-7;p.line(x,timeline,x,gridBottom,bar?blend(lineColor,barGridColor,.6f):blend(bg,lineColor,.72f),bar?1.2f:1);p.line(x,timeline-5,x,timeline,bar?crimson:muted,1);}
        for(auto&label:ruler.labels){float x=arrangement.x+(float)(label.beat-viewStart)*unit;bool bar=std::abs(label.beat-clock.barStart(label.beat))<1e-7;p.text(label.text,{x+4,timeline-25,(float)(ruler.labelStep*unit)-8,19},11,bar?textColor:muted,bar);p.line(x,timeline-6,x,timeline,bar?crimson:muted);}
        p.g.Restore(rulerState);
        drawPlaylistMarkers(p,timeline,unit);
        size_t rowHits=hits.size();
#ifndef __APPLE__
        auto signature=rowKey(p);
        if(!restoreRows(p,signature)){
#endif
        const auto cursorHit=hoverMouseInside&&arrangement.contains(gestureX,gestureY)
            ?playlistClipHit(gestureX,gestureY,&clock):PlaylistClipHit{};
        const int rowEnd=std::min(playlistLayout.end(playlistRowOffset),int(projectRows.size()));
        auto rowsPaint=p.g.Save();p.g.SetClip(Rect{work.x,timeline,work.w,arrangement.h}.f(),CombineModeIntersect);for(int pos=(int)std::floor(playlistRowOffset);pos<rowEnd;pos++){if(pos<0)continue;auto&entry=projectRows[pos];float y=timeline+playlistLayout.y(pos,playlistRowOffset),trackHeight=playlistLayout.height(pos);if(entry.folder){auto*f=trackFolder(entry.id);if(!f)continue;p.fill({work.x,y,work.w-18,trackHeight-1},blend(raised,crimson,.12f),3);p.text((f->collapsed?L"▸ ":L"▾ ")+pluto::wide(f->name)+L"  /  "+number(folderTracks(f->id).size()),{work.x+6+std::min(48,entry.depth*9),y+2,work.w-40,trackHeight-4},11,textColor,true,0,false);addHit(ProjectFolderToggle,{work.x,y,work.w-18,trackHeight},f->id);p.line(work.x+36,y+trackHeight-2,work.x+61,y+trackHeight-2,muted);addHit(PlaylistTrackResize,{work.x,y+trackHeight-4,work.w-18,8},f->id,1);continue;}int index=entry.id;if(index<0||index>=int(project.tracks.size()))continue;auto&t=project.tracks[index];bool trackChosen=playlistTracksFocused?playlistSelectedTracks.count(index):mixerSelection.count(index);p.fill({work.x+1,y,headerWidth-2,trackHeight-1},trackChosen?blend(raised,trackColor(index),.075f):panel,2);if(trackHeight>=12)p.fill({work.x+1,y+3,2,trackHeight-6},alpha(trackColor(index),trackChosen?250:155),1);if(trackChosen)p.fill({arrangement.x,y,arrangement.w,trackHeight},alpha(trackColor(index),12));float labelSize=11+3*(float)playlistZoomY,bh=std::min(18.f+6*(float)playlistZoomY,trackHeight-4),by=y+std::max(2.f,(trackHeight-bh)/2);bool tall=trackHeight>=62;if(tall)by=y+25;
            float labelW=tall?headerWidth-12:headerWidth-81,labelH=tall?21.f:trackHeight-4;
            if(labelW>=78){
                float idWidth=index>=99?25.f:19.f;
                p.text((index<9?L"0":L"")+number(index+1),{work.x+7,y+2,idWidth,labelH},labelSize-1,trackChosen?trackColor(index):muted,false,0,false);
                float left=work.x+8+idWidth;
                if(t.frozen){ui::drawPreviewIcon(p.g,{left,y+2,14,labelH},ui::ButtonIcon::Snowflake,RGB(132,224,250),13);left+=16;}
                p.text(pluto::wide(t.name),{left,y+2,labelW-(left-work.x-6),labelH},labelSize,textColor,false,0,false);
            }else p.text(number(index+1)+L" "+pluto::wide(t.name),{work.x+6,y+2,labelW,labelH},labelSize,textColor,false,0,false);addHit(Select,{work.x,y,headerWidth-2,trackHeight},index);float controlsX=tall?work.x+5:arrangement.x-78;
            mixerButton(p,L"M",{controlsX,by,21,bh},Mute,t.mute,index,crimson,9+3*(float)playlistZoomY);mixerButton(p,L"S",{controlsX+24,by,21,bh},Solo,t.solo,index,crimson,9+3*(float)playlistZoomY);mixerButton(p,L"REC",{controlsX+48,by,27,bh},ArmAudio,t.armed,index,crimson,8+2*(float)playlistZoomY);
            if(tall){float vy=y+trackHeight-12;float vw=std::max(26.f,headerWidth-66);p.line(work.x+8,vy,work.x+8+vw,vy,lineColor,3);float level=vw*std::clamp(t.volume/1.5f,0.f,1.f);p.line(work.x+8,vy,work.x+8+level,vy,trackColor(index),3);p.circle(work.x+8+level,vy,4,bg);p.circle(work.x+8+level,vy,2.8f,textColor);addHit(Volume,{work.x+5,vy-6,vw+6,12},index);panKnob(p,{arrangement.x-34,y+trackHeight-31,27,27},index);}
            p.line(work.x,y+trackHeight,arrangement.x+arrangement.w,y+trackHeight,lineColor);addHit(PlaylistTrackResize,{work.x,y+trackHeight-3,headerWidth-2,6},index);
            auto state=p.g.Save();p.g.SetClip(Rect{arrangement.x,y,arrangement.w,trackHeight}.f(),CombineModeIntersect);
            std::optional<Clip> preview;
            if(editGesture&&drag.extra==41&&playlistClipEdit!=PlaylistClipEdit::Move&&index==drag.index&&
               selectedClip>=0&&selectedClip<int(t.clips.size()))
                preview.emplace(playlistClipPreview(t.clips[selectedClip],clock));
            for(size_t i=0;i<t.clips.size();i++){
                const auto&c=preview&&i==size_t(selectedClip)?*preview:t.clips[i];
                float start=arrangement.x+(float)(c.beat-viewStart)*unit,w=(float)c.length*unit;
                if(start+w<arrangement.x||start>arrangement.x+arrangement.w)continue;
                auto audio=c.warp&&c.warpAudio?c.warpAudio:clipAudio(t,c);
                Rect r{start+1,y+3,w-2,trackHeight-6};r.w=std::max(1.5f,r.w);Color color=playlistColor(c.color>=0?c.color:t.color);bool chosen=clipSelection.count({index,(int)i})||(selected==index&&selectedClip==(int)i);p.fill(r,alpha(color,c.muted?18:chosen?82:43),3);
                if(r.w>=14&&r.h>22){
                    p.line(r.x+2,r.y+.5f,r.x+r.w-2,r.y+.5f,alpha(color,c.muted?42:135));
                    p.line(r.x+2,r.y+r.h-.5f,r.x+r.w-2,r.y+r.h-.5f,alpha(color,c.muted?22:64));
                }
                p.fill({r.x,r.y,std::min(3.f,r.w),r.h},c.muted?muted:color,1);
                auto label=playlistClipLabel(t,c,bool(audio));
                auto clipPaint=p.g.Save();p.g.SetClip(r.f(),CombineModeIntersect);
                if(audio){drawPlaylistWaveform(p,audio,c,r,start,unit,color,clock);}
                else{paintPlaylistNotes(p,t,c,r,start,unit,color);}
                drawPlaylistClipChrome(p,c,r,color,label,bool(audio),chosen,clock,cursorHit);p.g.Restore(clipPaint);if(chosen){p.fill(r,alpha(textColor,22),2);p.line(r.x,r.y,r.x,r.y+r.h,textColor,1.6f);p.line(r.x+r.w,r.y,r.x+r.w,r.y+r.h,textColor,1.6f);p.line(r.x,r.y,r.x+r.w,r.y,textColor);p.line(r.x,r.y+r.h,r.x+r.w,r.y+r.h,textColor);}}
            liveRecordingClip(p,index,y,unit,trackHeight);p.g.Restore(state);
        }
        p.g.Restore(rowsPaint);clipHits(rowHits,{work.x,timeline,work.w,arrangement.h});
#ifndef __APPLE__
        storeRows(p,signature,rowHits);
        }
#endif
        if(editGesture&&drag.extra==41&&playlistClipEdit==PlaylistClipEdit::Move){auto state=p.g.Save();p.g.SetClip(arrangement.f(),CombineModeIntersect);for(auto&item:gestureClips){const auto&c=std::get<2>(item);int destination=std::get<0>(item)+clipGestureTrackDelta;int row=playlistRowIndex(destination);if(row<0)continue;double at=c.beat+clipGestureDelta,length=c.length;Rect r{arrangement.x+(float)(at-viewStart)*unit,arrangement.y+playlistLayout.y(row,playlistRowOffset)+2,(float)length*unit,playlistLayout.height(row)-4};p.line(r.x,arrangement.y-6,r.x,arrangement.y+arrangement.h,textColor,1.3f);p.fill(r,Color(100,crimson.GetR(),crimson.GetG(),crimson.GetB()),3);p.line(r.x,r.y,r.x+r.w,r.y,textColor,2);p.text(clipGestureCopy?L"+ COPY":L"MOVE",{r.x+4,r.y,r.w-7,r.h},8,textColor,true);}p.g.Restore(state);}
        if(editGesture&&drag.extra==40){auto marqueePaint=p.g.Save();p.g.SetClip(arrangement.f(),CombineModeIntersect);p.fill(clipSelectBox,alpha(crimson,35));p.line(clipSelectBox.x,clipSelectBox.y,clipSelectBox.x+clipSelectBox.w,clipSelectBox.y,crimson);p.line(clipSelectBox.x,clipSelectBox.y+clipSelectBox.h,clipSelectBox.x+clipSelectBox.w,clipSelectBox.y+clipSelectBox.h,crimson);p.g.Restore(marqueePaint);}
        if(automationVisible){int row=playlistRowIndex(selected);if(row>=0){Rect area{arrangement.x,arrangement.y+playlistLayout.y(row,playlistRowOffset)+4,arrangement.w,playlistLayout.height(row)-8};float lo=std::max(area.y,arrangement.y),hi=std::min(area.y+area.h,arrangement.y+arrangement.h);if(hi>lo){autoLane={area.x,lo,area.w,hi-lo};automationCurve(p,autoLane,viewStart,visibleBars*4,true);}}else if(tempoAutomation){autoLane={arrangement.x,arrangement.y,arrangement.w,std::min(96.f,arrangement.h)};automationCurve(p,autoLane,viewStart,visibleBars*4,true);}}
        drawPlayhead(p,arrangement,visibleBars*4,viewStart);miniMixer(p);
    }
    void renameClip(){auto*clip=editingClip();if(!clip)return;auto text=TextPrompt::show(window,L"Название клипа",pluto::wide(clip->name));if(text){history();clip->name=utf8(*text);changed();}}
    void deleteTrack(int index){++importGeneration;if(sampleBusy){notify(L"Дождись окончания обработки аудио");return;}if(index==MasterChannel||index<0||index>=(int)project.tracks.size())return;finishMidiRecording();finishAudioRecording();bool playing=engine.playing;engine.stop();engine.stopAudition();capturePluginStates();history();size_t previous=project.tracks.size();removeTrack(project,index);for(int i=index;i+1<(int)previous;i++)plugins[i]=std::move(plugins[i+1]);plugins[previous-1].clear();for(auto&track:inputNoteTracks)track=-1;keyPitch.fill(-1);select(std::min(index,(int)project.tracks.size()-1));normalizeView();publish();engine.start(desiredAudio);engine.playing=playing;changed();notify(L"Дорожка удалена. Ctrl+Z — вернуть вместе с нотами, клипами и VST.");}
    void trackContext(int index){if(index==MasterChannel)return;if(!mixerSelection.count(index))select(index);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,10,L"Cut track\tCtrl+X");AppendMenuW(menu,MF_STRING,11,L"Copy track\tCtrl+C");AppendMenuW(menu,MF_STRING|(trackClipboard?0:MF_GRAYED),12,L"Paste track\tCtrl+V");AppendMenuW(menu,MF_STRING,5,L"Duplicate track\tCtrl+Shift+C");AppendMenuW(menu,MF_STRING,4,L"Delete track\tDelete");AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,1,L"Rename\tF2");AppendMenuW(menu,MF_STRING,2,L"Choose instrument…");AppendMenuW(menu,MF_STRING,8,channel(index).frozen?L"Unfreeze track":L"Freeze track");AppendMenuW(menu,MF_STRING,14,L"Copy channel settings");AppendMenuW(menu,MF_STRING|(mixerClipboard?0:MF_GRAYED),13,L"Paste channel settings");AppendMenuW(menu,MF_STRING,100,L"Track color…");AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,3,L"Add track");AppendMenuW(menu,MF_STRING,20,L"Insert MIDI track");AppendMenuW(menu,MF_STRING,21,L"Import audio…");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==1)renameTrack(index);if(id==2)runCommand(21);if(id==3)addTracks();if(id==4)deleteTrack(index);if(id==5)duplicateTrack();if(id==8)toggleFreeze(index);if(id==10)copyPlaylistTrack(index,true);if(id==11)copyPlaylistTrack(index);if(id==12)pastePlaylistTrack();if(id==13)pasteMixerSettings(index);if(id==14)copyMixerSettings(index);if(id==100)openColorPalette(index);if(id==20){addTracks();openPluginPicker(true);}if(id==21)importWav();}

    bool playlistClipValid(int track,int index)const{
        return track>=0&&track<int(project.tracks.size())&&index>=0&&index<int(project.tracks[track].clips.size());
    }
    void cutClip(int track,int index,double beat){if(!playlistClipValid(track,index))return;auto&t=project.tracks[track];auto c=t.clips[index];double cut=quantize(beat);if(cut<=c.beat+.001||cut>=c.beat+c.length-.001)return;history();Clip original=c;double delta=cut-c.beat;t.clips[index].length=delta;c.beat=cut;c.length-=delta;if(clipAudio(t,c)){if(c.warp)cutWarp(original,t.clips[index],c,delta);else c.offset+=songClock(project).duration(original.beat,cut);t.clips[index].fadeOut=0;c.fadeIn=0;}else c.patternOffset=std::fmod(c.patternOffset+delta,patternLength(t,c.pattern));t.clips.push_back(c);changed();}
    void sliceAtCursor(){if(selected==MasterChannel)return;auto&t=channel(selected);for(int i=0;i<(int)t.clips.size();i++)if(editCursorBeat>t.clips[i].beat&&editCursorBeat<t.clips[i].beat+t.clips[i].length){cutClip(selected,i,editCursorBeat);return;}}
    void eraseSelectedClips(){
        if(selected!=MasterChannel&&(selected<0||selected>=int(project.tracks.size())))return;
        if(selected!=MasterChannel&&channel(selected).frozen){notify(L"Unfreeze the track before editing its clips");return;}for(const auto&item:clipSelection)if(!playlistClipValid(item.first,item.second))return;
            for(auto&item:clipSelection)if(project.tracks[item.first].frozen){notify(L"Unfreeze the track before editing its clips");return;}if(clipSelection.empty()&&playlistClipValid(selected,selectedClip))clipSelection.insert({selected,selectedClip});if(clipSelection.empty())return;history();for(auto i=clipSelection.rbegin();i!=clipSelection.rend();i++)if(i->first<(int)project.tracks.size()){auto&clips=project.tracks[i->first].clips;if(i->second<(int)clips.size())clips.erase(clips.begin()+i->second);}clipSelection.clear();selectedClip=-1;changed();}
    bool beginPlaylistSelection(float x,float y,double beat,int track,int found,bool control,bool shift){playlistTrackMarquee=shift;playlistTracksFocused=shift;if(shift)playlistSelectedTracks.clear();playlistCtrlPending=control;playlistCtrlTrack=track;playlistCtrlClip=found;playlistCtrlBase=clipSelection;clipSelectionBase=shift?clipSelection:std::set<std::pair<int,int>>{};if(!control)clipSelection=clipSelectionBase;dragStartX=x;dragStartY=y;gestureX=x;gestureY=y;playlistAnchorBeat=beat;playlistAnchorRow=playlistLayout.row(y-arrangement.y,playlistRowOffset);selectionScrollTime=GetTickCount64();clipSelectBox={x,y,0,0};drag={None,arrangement,track,40};editGesture=true;SetCapture(window);return true;}
    bool arrangementInput(float x,float y,bool right,bool twice){if(warpBusy){notify(L"Wait for Warp processing to finish");return true;}if(audioRecording){notify(L"Заверши дубль перед редактированием Playlist");return true;}if(beginTimelineRange(x,y,right))return true;if(right&&Rect{work.x,arrangement.y,work.w,arrangement.h}.contains(x,y)&&playlistTrackAtY(y)<0){emptyPlaylistContext();return true;}if(!arrangement.contains(x,y))return false;int track=playlistTrackAtY(y);if(track>=int(project.tracks.size()))return true;if(track<0){if(!right){double at=viewStart+(x-arrangement.x)/arrangement.w*visibleBars*4;return beginPlaylistSelection(x,y,at,selected==MasterChannel?0:selected,-1,GetKeyState(VK_CONTROL)&0x8000,GetKeyState(VK_SHIFT)&0x8000);}return true;}double beat=viewStart+(x-arrangement.x)/arrangement.w*visibleBars*4;editCursorBeat=beat;auto&t=project.tracks[track];if(t.frozen){select(track);if(right)trackContext(track);else notify(L"Unfreeze the track before editing its clips");return true;}int found=-1;for(int i=(int)t.clips.size()-1;i>=0;i--)if(beat>=t.clips[i].beat&&beat<t.clips[i].beat+t.clips[i].length){found=i;break;}
        bool control=GetKeyState(VK_CONTROL)&0x8000,shift=GetKeyState(VK_SHIFT)&0x8000;if(!right&&(tool==2||control||shift||(found<0&&tool!=1&&!twice))){return beginPlaylistSelection(x,y,beat,track,found,control,shift);}
        playlistTracksFocused=false;playlistSelectedTracks.clear();if(found>=0){selected=track;liveTrack=track;selectedClip=found;if(tool==7&&!right){clipSelection={{track,found}};eraseSelectedClips();return true;}if(right){clipContext(track,found,beat);return true;}if(twice){auto hit=playlistClipHit(x,y);if((GetKeyState(VK_SHIFT)&0x8000)&&(hit.edit==PlaylistClipEdit::FadeIn||hit.edit==PlaylistClipEdit::FadeOut)){history();auto&c=t.clips[found];c.fadeShape=((c.fadeShape<0?project.crossfadeShape:c.fadeShape)+1)%3;changed();return true;}if(hit.edit==PlaylistClipEdit::FadeIn||hit.edit==PlaylistClipEdit::FadeOut){history();if(hit.edit==PlaylistClipEdit::FadeIn)t.clips[found].fadeIn=0;else t.clips[found].fadeOut=0;changed();return true;}t.activePattern=playlistPatternId(t,t.clips[found].pattern);showEditor(clipAudio(t,t.clips[found])?4:1);audioStart=0;audioSpan=0;noteSelection.clear();InvalidateRect(window,nullptr,FALSE);return true;}if(tool==3){cutClip(track,found,beat);return true;}if(tool==4){history();t.clips[found].muted=!t.clips[found].muted;changed();return true;}if(tool==5){engine.seek=beat;engine.playing=true;return true;}if(tool==6){viewStart=t.clips[found].beat;visibleBars=clamp(t.clips[found].length/4,.25,256);InvalidateRect(window,nullptr,FALSE);return true;}auto hit=playlistClipHit(x,y);playlistClipEdit=hit.edit;if(auto source=clipAudio(t,t.clips[found]);source&&(source->missing||source->left.empty())&&playlistClipEdit!=PlaylistClipEdit::Move&&playlistClipEdit!=PlaylistClipEdit::None){notify(L"Relink the missing audio before trimming, fading or stretching");return true;}
            if(!clipSelection.count({track,found})||playlistClipEdit!=PlaylistClipEdit::Move)clipSelection={{track,found}};
            if(playlistClipEdit==PlaylistClipEdit::None){InvalidateRect(window,nullptr,FALSE);return true;}
            for(const auto&item:clipSelection)if(!playlistClipValid(item.first,item.second))return true;
            for(auto&item:clipSelection)if(project.tracks[item.first].frozen){notify(L"Unfreeze the track before editing its clips");return true;}
            gestureClips.clear();for(auto&index:clipSelection)if(index.first<(int)project.tracks.size()&&index.second<(int)project.tracks[index.first].clips.size())gestureClips.push_back({index.first,index.second,project.tracks[index.first].clips[index.second]});
            clipGestureDelta=0;clipGestureTrackDelta=0;clipGestureCopy=shift&&playlistClipEdit==PlaylistClipEdit::Move;dragStartBeat=beat;dragStartX=x;dragStartY=y;oldValue=(float)(playlistClipEdit==PlaylistClipEdit::FadeIn?t.clips[found].fadeIn:t.clips[found].fadeOut);resizeNote=false;drag={None,arrangement,track,41};editGesture=true;SetCapture(window);InvalidateRect(window,nullptr,FALSE);return true;}
        if(tool==7)return true;if(!right){if(t.sample&&!t.sampler&&(t.sample->left.empty()||t.sample->rate<=0)){notify(d(L"Relink the missing audio before placing a clip",L"Восстанови связь с аудио перед добавлением клипа"));return true;}if(t.audioInput){notify(L"Запись аудио: REC на дорожке → ● REC сверху");return true;}history();select(track);double at=quantize(beat),length=t.sample&&!t.sampler?std::min(4.,t.sample->left.size()/double(t.sample->rate)*project.bpm/60.):patternLength(t,t.activePattern);t.clips.push_back({at,length,t.activePattern});selectedClip=(int)t.clips.size()-1;clipSelection={{track,selectedClip}};if(tool==1){drag={None,arrangement,track,44};editGesture=true;paintedCells={{(int)std::floor(at/length),track}};SetCapture(window);}changed();}return true;
    }
    void arrangementGesture(float x,float y){if(drag.extra==45){dragPlaylistMarker(x);return;}double beat=clamp(viewStart+(x-arrangement.x)/arrangement.w*visibleBars*4,0,project.bars*4.);if(drag.extra==42){moveTimelineRange(beat,x);return;}
        if(drag.extra==40){if(playlistCtrlPending&&std::abs(x-dragStartX)+std::abs(y-dragStartY)<5)return;playlistCtrlPending=false;
            double endBeat=clamp(viewStart+(clamp(x,arrangement.x,arrangement.x+arrangement.w)-arrangement.x)/arrangement.w*visibleBars*4,0,project.bars*4.);
            double endRow=playlistLayout.row((float)clamp(y-arrangement.y,0,arrangement.h),playlistRowOffset);
            if(playlistTrackMarquee){playlistSelectedTracks.clear();int first=(int)std::floor(std::min(playlistAnchorRow,endRow)),last=(int)std::floor(std::max(playlistAnchorRow,endRow));for(int r=first;r<=last&&r<(int)projectRows.size();r++)if(r>=0&&!projectRows[r].folder)playlistSelectedTracks.insert(projectRows[r].id);mixerSelection=playlistSelectedTracks;clipSelection.clear();}auto enclosed=playlistRectangle(playlistAnchorBeat,endBeat,playlistAnchorRow,endRow);clipSelection=clipSelectionBase;if(!playlistTrackMarquee)clipSelection.insert(enclosed.begin(),enclosed.end());
            float ax=arrangement.x+(float)((playlistAnchorBeat-viewStart)/(visibleBars*4))*arrangement.w,ay=arrangement.y+playlistLayout.y(playlistAnchorRow,playlistRowOffset);
            float bx=(float)clamp(x,arrangement.x,arrangement.x+arrangement.w),by=(float)clamp(y,arrangement.y,arrangement.y+arrangement.h);
            float left=std::max(arrangement.x,std::min(ax,bx)),top=std::max(arrangement.y,std::min(ay,by)),right=std::min(arrangement.x+arrangement.w,std::max(ax,bx)),bottom=std::min(arrangement.y+arrangement.h,std::max(ay,by));clipSelectBox={left,top,std::max(0.f,right-left),std::max(0.f,bottom-top)};
            InvalidateRect(window,nullptr,FALSE);return;}

        if(drag.extra==41){
            double delta=beat-dragStartBeat;
            if(playlistClipEdit==PlaylistClipEdit::FadeIn||playlistClipEdit==PlaylistClipEdit::FadeOut){auto clock=songClock(project);clipGestureDelta=clock.duration(dragStartBeat,beat);InvalidateRect(window,nullptr,FALSE);return;}
            if(snapping&&!(GetKeyState(VK_MENU)&0x8000))delta=std::round(delta/snapStep)*snapStep;
            double minimum=16384,maximum=0;int first=TrackCount-1,last=0;for(auto&item:gestureClips){minimum=std::min(minimum,std::get<2>(item).beat);maximum=std::max(maximum,std::get<2>(item).beat+std::get<2>(item).length);first=std::min(first,std::get<0>(item));last=std::max(last,std::get<0>(item));}
            bool moving=playlistClipEdit==PlaylistClipEdit::Move;clipGestureDelta=moving?clamp(delta,-minimum,16384-maximum):delta;int target=playlistTrackAtY((float)clamp(y,arrangement.y,arrangement.y+arrangement.h-.01));if(target<0)target=drag.index;clipGestureTrackDelta=moving?(int)clamp(target-drag.index,-first,(int)project.tracks.size()-1-last):0;InvalidateRect(window,nullptr,FALSE);return;
        }

        if(drag.extra==44){if(drag.index<0||drag.index>=int(project.tracks.size()))return;auto&t=project.tracks[drag.index];double length=patternLength(t,t.activePattern);if(!(length>0))return;double at=std::floor(beat/length)*length;auto key=std::make_pair((int)std::floor(at/length),drag.index);if(paintedCells.insert(key).second&&t.clips.size()<10000){t.clips.push_back({at,length,t.activePattern});changed();}}
    }
    bool arrangeClipboardCommand(UINT command){if(mode!=0)return false;if(command=='A'){clipSelection.clear();for(int track=0;track<(int)project.tracks.size();track++)for(int i=0;i<(int)project.tracks[track].clips.size();i++)clipSelection.insert({track,i});InvalidateRect(window,nullptr,FALSE);return true;}if(command=='B'){if(clipSelection.empty()&&selectedClip>=0&&selected!=MasterChannel)clipSelection.insert({selected,selectedClip});double first=16384,last=0;for(auto&index:clipSelection){if(!playlistClipValid(index.first,index.second))return true;auto&c=project.tracks[index.first].clips[index.second];first=std::min(first,c.beat);last=std::max(last,c.beat+c.length);}if(last<=first)return true;try{auto candidate=project;auto copies=transformClips(candidate,clipSelection,last-first,0,true);history();project=std::move(candidate);clipSelection=std::move(copies);selected=clipSelection.begin()->first;selectedClip=clipSelection.begin()->second;changed();}catch(const std::exception&e){error(e.what());}return true;}if(command=='C'||command=='X'){if(clipSelection.empty()&&selectedClip>=0&&selected!=MasterChannel)clipSelection.insert({selected,selectedClip});if(clipSelection.empty())return true;double first=16384,last=0;int firstTrack=TrackCount;for(auto&index:clipSelection){if(!playlistClipValid(index.first,index.second))return true;auto&c=project.tracks[index.first].clips[index.second];first=std::min(first,c.beat);last=std::max(last,c.beat+c.length);firstTrack=std::min(firstTrack,index.first);}arrangeClipboard.clear();clipboardBaseTrack=firstTrack;for(auto&index:clipSelection){auto&t=project.tracks[index.first];ClipCopy item;item.track=index.first-firstTrack;item.clip=t.clips[index.second];item.clip.beat-=first;item.sample=t.sample;item.sampler=t.sampler;item.chromatic=t.chromatic;item.slices=t.slices;item.oneShot=t.oneShot;item.rootNote=t.rootNote;item.sampleBpm=t.sampleBpm;item.sampleKey=t.sampleKey;if(!item.clip.audio&&(!t.sample||t.sampler))item.pattern=Pattern{"Copied",patternLength(t,item.clip.pattern),patternNotes(t,item.clip.pattern)};arrangeClipboard.push_back(std::move(item));}if(command=='X'){eraseSelectedClips();return true;}if(command=='C'){notify(L"Группа клипов скопирована");return true;}editCursorBeat=last;command='V';selected=firstTrack;}
        if(command=='V'&&!arrangeClipboard.empty()){int base=selected==MasterChannel?liveTrack.load():selected;auto candidate=project;std::set<std::pair<int,int>>added;try{for(auto&item:arrangeClipboard){int index=base+item.track;if(index<0||index>=TrackCount)throw std::runtime_error("Paste exceeds 512 tracks");while(index>=(int)candidate.tracks.size())appendTrack(candidate);auto&t=candidate.tracks[index];if(!item.clip.audio&&item.sample&&t.sample!=item.sample&&!t.clips.empty())throw std::runtime_error("Paste audio onto empty tracks or tracks using the same source");if(!item.clip.audio&&!item.sample&&t.sample&&!t.sampler)throw std::runtime_error("Paste MIDI onto instrument tracks");if(!item.clip.audio&&item.sample){t.sample=item.sample;t.sampler=item.sampler;t.chromatic=item.chromatic;t.slices=item.slices;t.oneShot=item.oneShot;t.rootNote=item.rootNote;t.sampleBpm=item.sampleBpm;t.sampleKey=item.sampleKey;}auto c=item.clip;c.beat+=quantize(editCursorBeat);if(item.pattern){if(t.patterns.size()>=255)throw std::runtime_error("Maximum 256 patterns");t.patterns.push_back(*item.pattern);c.pattern=(int)t.patterns.size();}t.clips.push_back(c);added.insert({index,(int)t.clips.size()-1});candidate.bars=std::min(4096,std::max(candidate.bars,barsForEnd(c.beat+c.length)));}history();project=std::move(candidate);clipSelection=std::move(added);changed();}catch(const std::exception&e){error(e.what());}return true;}return false;
    }

    void playlistSelectionScroll(){
        if(!editGesture||(drag.extra!=40&&drag.extra!=45&&!(drag.extra==42&&timelineRangeDragged))||mode!=0)return;if(drag.extra==45&&!markerDragChanged)return;auto now=GetTickCount64();if(now-selectionScrollTime<70)return;selectionScrollTime=now;
        double oldTrack=playlistRowOffset;double oldStart=viewStart;const float margin=18;
        if(drag.extra==40){if(playlistCtrlPending&&std::abs(gestureX-dragStartX)+std::abs(gestureY-dragStartY)<5)return;playlistCtrlPending=false;if(gestureY<arrangement.y+margin)playlistRowOffset=std::max(0.,playlistRowOffset-.2);else if(gestureY>arrangement.y+arrangement.h-margin)playlistRowOffset=std::min(playlistLayout.maxOffset(),playlistRowOffset+.2);}
        if(gestureX<arrangement.x+margin)viewStart=std::max(0.,viewStart-visibleBars*.08);else if(gestureX>arrangement.x+arrangement.w-margin)viewStart=std::min(std::max(0.,project.bars*4.-visibleBars*4),viewStart+visibleBars*.08);
        if(oldTrack!=playlistRowOffset||oldStart!=viewStart)arrangementGesture(gestureX,gestureY);
    }
