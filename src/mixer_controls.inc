    std::set<int>mixerSelection;int mixerAnchor=0,mixerSlotOffset=0,mixerFxRows=2;
    std::array<Rect,TrackCount+1>mixerStrips{},mixerFxAreas{};
    std::array<float,TrackCount+1>mixerPeakHold{};
    struct MixerValue{int track;float volume,pan;};std::vector<MixerValue>mixerGesture;

    bool mixerControl(const Hit&h)const{return h.index>=0&&h.index<=MasterChannel&&mixerStrips[h.index].w>0&&mixerStrips[h.index].contains(h.rect.x+h.rect.w/2,h.rect.y+h.rect.h/2);}
    std::set<int>mixerTargets(int index)const{
        if(index!=MasterChannel&&mixerSelection.count(index)){std::set<int>result;for(int i:mixerSelection)if(i>=0&&i<(int)project.tracks.size())result.insert(i);if(!result.empty())return result;}
        return {index};
    }
    void mixerSelect(int index,bool visual=false){
        bool control=GetKeyState(VK_CONTROL)&0x8000,shift=GetKeyState(VK_SHIFT)&0x8000;
        auto group=mixerSelection;int anchor=mixerAnchor;
        if(index==MasterChannel){group={index};anchor=index;}
        else if(shift&&anchor>=0&&anchor<(int)project.tracks.size()){
            if(!control)group.clear();group.erase(MasterChannel);int first=visual?playlistRowIndex(anchor):-1,last=visual?playlistRowIndex(index):-1;
            if(first>=0&&last>=0){for(int i=std::min(first,last);i<=std::max(first,last);i++)if(!projectRows[i].folder)group.insert(projectRows[i].id);}
            else for(int i=std::min(anchor,index);i<=std::max(anchor,index);i++)group.insert(i);
        }else if(control){group.erase(MasterChannel);if(!group.erase(index))group.insert(index);if(group.empty())group.insert(index);anchor=index;}
        else{group={index};anchor=index;}
        int lead=group.count(index)?index:*group.begin();select(lead);mixerSelection=std::move(group);mixerAnchor=anchor;
    }
    void beginMixerGesture(const Hit&h){
        mixerGesture.clear();auto group=mixerControl(h)?mixerTargets(h.index):std::set<int>{h.index};
        for(int i:group){auto&t=channel(i);mixerGesture.push_back({i,t.volume,t.pan});}
    }
    void changeMixerValue(const Hit&h,float value,bool pan){
        if(mixerGesture.empty())beginMixerGesture(h);
        auto owner=std::find_if(mixerGesture.begin(),mixerGesture.end(),[&](auto&v){return v.track==h.index;});
        if(owner==mixerGesture.end())return;
        for(auto&v:mixerGesture){auto&t=channel(v.track);if(pan)t.pan=(float)clamp(v.pan+value-owner->pan,-1,1);else t.volume=(float)clamp(owner->volume>1e-8?v.volume*value/owner->volume:v.volume+value,0,1.5);}
        changed();
    }
    void mixerExact(const Hit&h,bool pan){
        auto&t=channel(h.index);double initial=pan?t.pan*100:t.volume>0?20*log10(t.volume):-96;
        auto input=TextPrompt::show(window,pan?L"Pan / -100…100%":L"Volume / -96…+3.52 dB, -inf",!pan&&t.volume<=0?L"-inf":number(initial,pan?1:2));if(!input)return;
        try{auto text=*input;std::replace(text.begin(),text.end(),L',',L'.');size_t used=0;double value=std::stod(text,&used);
            while(used<text.size()&&iswspace(text[used]))used++;
            if(used!=text.size()||(pan?(!std::isfinite(value)||value< -100||value>100):(!std::isfinite(value)&&value!=-INFINITY)||value>20*log10(1.5)+.00001))throw std::runtime_error("range");
            if(!pan&&std::isfinite(value)&&value< -96)throw std::runtime_error("range");
            beginMixerGesture(h);history();changeMixerValue(h,pan?(float)(value/100):std::isinf(value)?0.f:(float)std::pow(10.,value/20),pan);mixerGesture.clear();
        }catch(...){notify(pan?L"Enter pan from -100 to 100%":L"Enter volume from -96 to +3.52 dB, or -inf");}
    }
    bool mixerWheel(float x,float y,int delta){
        if(!editorVisible||maximizedPane==5||maximizedPane==6)return false;
        const bool dock=mode!=3;
        if(dock&&(!dockHeight()||x<work.x||x>=work.x+work.w||y<mixerDockTop()||y>=height-34))return false;
        for(auto&h:hits)if((h.action==Volume||h.action==Pan)&&h.rect.contains(x,y)&&mixerControl(h)){
            if(editGesture)return true;
            auto&t=channel(h.index);
            double step=(GetKeyState(VK_CONTROL)&0x8000)?.1:.5;
            double change=delta/double(WHEEL_DELTA)*step;
            float value;
            if(h.action==Pan)value=(float)clamp(t.pan+change/50,-1,1);
            else{
                const double db=t.volume>0?20*std::log10(double(t.volume)):-96.;
                value=db+change< -96.?0.f:(float)std::min(1.5,std::pow(10.,(db+change)/20));
            }
            if(value==(h.action==Pan?t.pan:t.volume))return true;
            beginMixerGesture(h);history();
            changeMixerValue(h,value,h.action==Pan);mixerGesture.clear();return true;
        }
        if(dock){
            // The wheel belongs to the dock here. Never scroll the song behind it.
            setNavigation(15,clamp(mixerDockScroll-delta/double(WHEEL_DELTA)*1.25,0,
                                   std::max(0,(int)project.tracks.size()-mixerPageTracks)));
            return true;
        }
        for(int i:channelIds())if(auto&r=mixerFxAreas[i];r.w>0&&r.contains(x,y)){fxScroll[i]=clamp(fxScroll[i]-delta/double(WHEEL_DELTA)*.7,0,std::max(0,(int)plugins[i].size()-mixerFxRows));InvalidateRect(window,nullptr,FALSE);return true;}
        return false;
    }
    void mixerSwitch(const Hit&h,bool solo){
        bool value=solo?!channel(h.index).solo:!channel(h.index).mute;
        history();auto group=mixerControl(h)?mixerTargets(h.index):std::set<int>{h.index};
        for(int i:group)if(solo){if(i!=MasterChannel)channel(i).solo=value;}else channel(i).mute=value;changed();
    }
    enum class MixerBatch { Down3,Up3,SpreadHalf,SpreadWide,Mirror };
    // One common gain factor preserves relative balances, including silent members.
    // Stop the whole group at the first fader's upper limit.
    bool mixerBatch(MixerBatch op){
        const auto group=mixerTargets(selected);
        const bool trim=op==MixerBatch::Down3||op==MixerBatch::Up3;
        const bool spread=op==MixerBatch::SpreadHalf||op==MixerBatch::SpreadWide;
        if(spread&&group.size()<2)return false;
        float factor=std::pow(10.f,(op==MixerBatch::Down3?-3.f:3.f)/20.f);
        if(trim)for(int i:group)if(channel(i).volume>0)factor=std::min(factor,1.5f/channel(i).volume);
        bool edited=false;
        int position=0;
        for(int i:group){
            auto&t=channel(i);
            float&current=trim?t.volume:t.pan;
            float next=trim?std::min(1.5f,current*factor):-current;
            if(spread)next=(2.f*position++/float(group.size()-1)-1.f)*(op==MixerBatch::SpreadHalf?.5f:1.f);
            if(next==current)continue;
            if(!edited)history();
            current=next;
            edited=true;
        }
        if(edited)changed();
        return edited;
    }
    bool selectClippedChannels(){
        std::set<int> clipped;
        for(int i=0;i<int(project.tracks.size());++i)if(mixerPeakHold[i]>=1.f)clipped.insert(i);
        if(clipped.empty()){
            if(mixerPeakHold[MasterChannel]<1.f)return false;
            select(MasterChannel);
        }else{
            select(*clipped.begin());
            mixerSelection=std::move(clipped);
        }
        return true;
    }
    void mixerGroupMenu(){
        HMENU menu=CreatePopupMenu();
        const wchar_t*labels[]={L"Select all channels",L"Select current channel only",L"Reset volume to 0 dB",L"Center pan",L"Mute selected channels",L"Unmute selected channels",L"Solo selected channels",L"Clear all solos",L"Route selected channels…",L"Reset all peak meters",L"Group / move selected tracks to folder…"};
        auto item=[&](int id,const std::wstring&label,bool enabled=true){
            AppendMenuW(menu,MF_STRING|(enabled?0:MF_GRAYED),id,label.c_str());
        };
        auto separator=[&]{AppendMenuW(menu,MF_SEPARATOR,0,nullptr);};
        const bool multi=mixerTargets(selected).size()>1;
        item(1,labels[0]);item(2,labels[1]);
        item(12,d(L"Select channels peaking at 0 dBFS or above",L"Выделить каналы с пиками от 0 dBFS"));
        separator();
        item(13,d(L"Lower group by 3 dB",L"Убавить группу на 3 дБ"));
        item(14,d(L"Raise group by up to 3 dB",L"Прибавить группе до 3 дБ"));
        item(3,labels[2]);
        separator();
        item(15,d(L"Spread pan evenly from 50L to 50R",L"Распределить по панораме от 50Л до 50П"),multi);
        item(16,d(L"Spread pan evenly from 100L to 100R",L"Распределить по панораме от 100Л до 100П"),multi);
        item(17,d(L"Mirror pan left / right",L"Отразить панораму зеркально"));
        item(4,labels[3]);
        separator();
        for(int i=5;i<=8;i++)item(i,labels[i-1]);
        separator();
        item(9,labels[8],selected!=MasterChannel);item(11,labels[10],selected!=MasterChannel);item(10,labels[9]);
        POINT pt;GetCursorPos(&pt);int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);if(!id)return;
        if(id==12){if(!selectClippedChannels())notify(d(L"No peaks at or above 0 dBFS",L"Пиков от 0 dBFS нет"));return;}
        if(id>=13&&id<=17){
            constexpr MixerBatch commands[]={MixerBatch::Down3,MixerBatch::Up3,MixerBatch::SpreadHalf,MixerBatch::SpreadWide,MixerBatch::Mirror};
            if(!mixerBatch(commands[id-13])&&id==14)notify(d(L"No gain change. Check fader limits.",L"Громкость не изменилась. Проверьте пределы фейдеров."));
            return;
        }
        if(id==11){groupTracksMenu();return;}if(id==1){mixerSelection.clear();for(int i=0;i<(int)project.tracks.size();i++)mixerSelection.insert(i);if(selected==MasterChannel){select(0);mixerSelection.clear();for(int i=0;i<(int)project.tracks.size();i++)mixerSelection.insert(i);}}
        else if(id==2)mixerSelection={selected};
        else if(id==10)mixerPeakHold.fill(0);
        else if(id==9){int dest=chooseDestination(selected);if(dest>=0){auto candidate=project;for(int i:mixerTargets(selected))if(i!=MasterChannel)candidate.tracks[i].output=dest;applyRouting(candidate);}}
        else{history();auto group=mixerTargets(selected);if(id==7||id==8)for(auto&t:project.tracks)t.solo=false;
            for(int i:group){auto&t=channel(i);if(id==3)t.volume=1;if(id==4)t.pan=0;if(id==5)t.mute=true;if(id==6)t.mute=false;if(id==7&&i!=MasterChannel)t.solo=true;}changed();}
        InvalidateRect(window,nullptr,FALSE);
    }
