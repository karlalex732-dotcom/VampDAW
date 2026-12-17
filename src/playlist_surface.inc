#ifndef __APPLE__
    // Only the clipped track rows are retained. The ruler, playhead, automation,
    // navigation, meters and drag overlays are always painted from current data.
    struct TrackSurface{
        std::vector<uint64_t> key;
        std::vector<BYTE> pixels;
        std::vector<Hit> controls;
        int x=0,y=0,w=0,h=0;
        uint64_t restores=0;
    } retainedRows;
    bool useTrackSurface=true;
    std::vector<uint64_t> rowKey(Painter&p){
        std::vector<uint64_t> keys;
        if(!useTrackSurface||!paintPixels||p.resources!=&paintResources||editGesture||buttonPointerDown||
           audioRecording||recording||warpBusy||hoverAnimating()||uiTheme==7)return keys;
        keys.reserve(400);
        auto push=[&](auto v){
            static_assert(sizeof(v)<=sizeof(uint64_t));
            uint64_t bits=0;std::memcpy(&bits,&v,sizeof(v));keys.push_back(bits);
        };
        auto word=[&](const std::string&s){push(std::hash<std::string>{}(s));};
        push(projectRevision);push(importGeneration);push(poolRevision);push(playlistWaveforms.version());
        push(paintW);push(paintH);push(scale);push(canvasScrollX);push(canvasScrollY);push(workspaceTop());
        push(work.x);push(work.w);push(work.y);push(work.h);
        push(arrangement.x);push(arrangement.y);push(arrangement.w);push(arrangement.h);
        push(playlistZoomY);push(playlistRowOffset);push(viewStart);push(visibleBars);push(waveformZoom);
        push(project.bars);push(project.bpm);push(project.loopStart);push(project.loopEnd);push(project.rangeEnabled);
        push(snapStep);push(uiTheme);push(int(ui::language));push(spaceBackdrop.get());
        for(auto c:{crimson,lineColor,barGridColor,panel,raised,muted,textColor,bg})push(c.GetValue());
        for(auto c:colors)push(c.GetValue());
        push(selected);push(selectedClip);
        push(hoverMouseInside);push(hoverGlowEnabled);push(animationLevel);
        for(auto&trail:hoverTrails)if(trail.envelope.value>0){push(trail.rect.x);push(trail.rect.y);push(trail.rect.w);push(trail.rect.h);push(trail.envelope.value);}
        if(hoverMouseInside&&arrangement.contains(gestureX,gestureY)){push(gestureX);push(gestureY);}
        push(project.tempoMap.size());for(auto& pt:project.tempoMap){push(pt.beat);push(pt.bpm);push(pt.ramp);}
        push(project.meterMap.size());for(auto& pt:project.meterMap){push(pt.beat);push(pt.numerator);push(pt.denominator);}
        push(project.markers.size());push(hasSelectedMarker()?selectedMarker:-1);
        for(auto& m:project.markers){push(m.beat);push(m.color);}
        push(playlistLayout.edges.back());
        for(int pos=int(std::floor(playlistRowOffset));pos<playlistLayout.end(playlistRowOffset)&&pos<int(projectRows.size());++pos){
            auto& e=projectRows[pos];if(e.folder)return {};
            int index=e.id;auto&t=project.tracks[index];
            push(index);push(playlistLayout.y(pos,playlistRowOffset));push(playlistLayout.height(pos));
            push(playlistTracksFocused?playlistSelectedTracks.count(index):mixerSelection.count(index));
            push(t.mute);push(t.solo);push(t.armed);push(t.frozen);push(t.volume);push(t.pan);push(t.color);
            word(t.name);push(t.activePattern);word(t.patternName);push(t.clips.size());
            if(t.clips.size()>8192)return {};
            for(size_t i=0;i<t.clips.size();++i){
                auto& c=t.clips[i];
                if(c.beat+c.length<viewStart||c.beat>viewStart+visibleBars*4)continue;
                push(i);push(c.beat);push(c.length);push(c.offset);push(c.color);push(c.muted);push(c.pattern);
                push(c.fadeIn);push(c.fadeOut);push(c.fadeShape);push(c.warp);push(c.warpBpm);push(c.warpKey);
                push(c.gain);push(c.patternOffset);word(c.name);push(clipSelection.count({index,int(i)}));
                auto s=c.warp&&c.warpAudio?c.warpAudio:clipAudio(t,c);
                push(s.get());
                if(s){push(s->rate);push(s->left.size());push(c.warpPoints.size());
                    for(auto& point:c.warpPoints){push(point.beat);push(point.second);}
                }else{
                    const auto& notes=patternNotes(t,c.pattern);push(notes.data());push(notes.size());
                    push(patternLength(t,c.pattern));
                    if(c.pattern>0&&c.pattern<=int(t.patterns.size()))word(t.patterns[c.pattern-1].name);
                }
                if(keys.size()>65536)return {};
            }
        }
        return keys;
    }
    bool restoreRows(Painter&p,const std::vector<uint64_t>& key){
        auto& c=retainedRows;
        if(key.empty()||key!=c.key)return false;
        p.g.Flush(FlushIntentionSync);
        for(int i=0;i<c.h;i++)std::memcpy(paintPixels+4*((c.y+i)*paintW+c.x),c.pixels.data()+4*i*c.w,4*c.w);
        hits.insert(hits.end(),c.controls.begin(),c.controls.end());++c.restores;return true;
    }
    void storeRows(Painter&p,std::vector<uint64_t>& key,size_t first){
        auto& c=retainedRows;c.key.clear();if(key.empty())return;
        int x=int(std::floor(work.x*scale-canvasScrollX));
        int y=int(std::floor((arrangement.y+workspaceTop())*scale-canvasScrollY));
        int right=int(std::ceil((work.x+work.w)*scale-canvasScrollX));
        int bottom=int(std::ceil((arrangement.y+arrangement.h+workspaceTop())*scale-canvasScrollY));
        if(x<0||y<0||right>paintW||bottom>paintH||right<=x||bottom<=y||
           int64_t(right-x)*(bottom-y)>8*1024*1024)return;
        c.x=x;c.y=y;c.w=right-x;c.h=bottom-y;
        try{
            c.pixels.resize(size_t(c.w)*c.h*4);c.controls.assign(hits.begin()+first,hits.end());
            p.g.Flush(FlushIntentionSync);
            for(int i=0;i<c.h;i++)std::memcpy(c.pixels.data()+4*i*c.w,paintPixels+4*((y+i)*paintW+x),4*c.w);
            c.key.swap(key);
        }catch(const std::bad_alloc&){c.key.clear();}
    }
#endif
