    void toggleMixerPort(int target){
        if(selected==MasterChannel||target==selected){notify(d(L"Select a source channel first",L"Сначала выберите канал-источник"));return;}
        int slot=mixerSendSlot(project,selected,target);
        if(slot<0&&channel(selected).output==target){mixerPortMenu(target);return;}
        auto candidate=project;
        try{if(slot>=0)candidate.tracks[selected].sends.erase(candidate.tracks[selected].sends.begin()+slot);else slot=configureMixerSend(candidate,selected,target,false);
            if(applyRouting(candidate)){sidechainFocusSource=selected;sidechainFocusSlot=slot;}}
        catch(const std::exception&e){notify(pluto::wide(e.what()));}
    }
    void mixerPortMenu(int target){
        if(selected==MasterChannel||target==selected){notify(d(L"Select a source channel first",L"Сначала выберите канал-источник"));return;}
        int source=selected,slot=mixerSendSlot(project,source,target);auto*send=sidechainSend(source,slot);
        HMENU menu=CreatePopupMenu();auto item=[&](int id,const wchar_t*label,bool checked=false){AppendMenuW(menu,MF_STRING|(checked?MF_CHECKED:0),id,label);};
        item(1,d(L"Route to this channel",L"Направить звук на этот канал").c_str(),send&&!send->sidechain||channel(source).output==target);
        item(2,d(L"Route to this channel only",L"Направить звук только на этот канал").c_str());AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        item(3,d(L"Sidechain to this channel",L"Сайдчейн на этот канал").c_str(),send&&send->sidechain);
        item(4,d(L"Use only this sidechain target",L"Оставить только этот приёмник сайдчейна").c_str());
        if(send){AppendMenuW(menu,MF_SEPARATOR,0,nullptr);item(5,L"Exact send level…");item(6,L"Remove route");}
        POINT point;GetCursorPos(&point);int command=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);
        if(!command)return;if(command==5){sidechainExact(source,slot);return;}auto candidate=project;
        try{if(command==6)candidate.tracks[source].sends.erase(candidate.tracks[source].sends.begin()+slot);
            else slot=configureMixerSend(candidate,source,target,command==3||command==4,command==2||command==4);
            if(applyRouting(candidate)){sidechainFocusSource=source;sidechainFocusSlot=command==6?-1:slot;}}
        catch(const std::exception&e){notify(pluto::wide(e.what()));}
    }
    void mixerRouting(Painter&p,Rect r,float stripWidth){
        p.fill(r,panel,5);auto links=sidechainLinks();sidechainPage=(int)clamp(sidechainPage,0,std::max(0,int(links.size())-1));
        auto position=[&](int index){if(index==MasterChannel)return work.x+(mixerPageTracks+.5f)*stripWidth;return index>=trackOffset&&index<trackOffset+mixerPageTracks?work.x+(index-trackOffset+.5f)*stripWidth:-1.f;};
        auto ink=[&](bool sidechain){ui::ButtonState state;state.tone=sidechain?ui::ButtonTone::Monitor:ui::ButtonTone::Blue;return ui::nativeColor(ui::buttonStateAccent(buttonPalette(),state));};
        // All outgoing connections are visible, independently of the detail selection.
        if(selected!=MasterChannel)for(auto&send:channel(selected).sends){float from=position(selected),to=position(send.target);if(from<0||to<0)continue;Color color=ink(send.sidechain);GraphicsPath cable;cable.AddBezier(from,r.y+17,from,r.y-1,to,r.y-1,to,r.y+17);Pen line(alpha(color,send.gain>0?145:45),send.sidechain?1.8f:1.2f);p.g.DrawPath(&line,&cable);}
        for(int column=0;column<=mixerPageTracks;column++){
            int target=column==mixerPageTracks?MasterChannel:trackOffset+column;if(target!=MasterChannel&&target>=int(project.tracks.size()))continue;
            float cx=work.x+(column+.5f)*stripWidth,cy=r.y+15;bool source=target==selected;
            int slot=selected==MasterChannel?-1:mixerSendSlot(project,selected,target);auto*send=sidechainSend(selected,slot);bool direct=selected!=MasterChannel&&channel(selected).output==target;
            Color color=source?crimson:send?ink(send->sidechain):direct?ink(false):muted;
            if(send){Pen base(alpha(muted,60),2.3f),arc(color,2.3f);arc.SetStartCap(LineCapRound);arc.SetEndCap(LineCapRound);p.g.DrawArc(&base,cx-9,cy-9,18.f,18.f,135.f,270.f);float amount=(float)clamp(send->gain/1.5f,0,1);if(amount>0)p.g.DrawArc(&arc,cx-9,cy-9,18.f,18.f,135.f,270*amount);double a=(135+270*amount)*3.141592653589793/180;p.line(cx,cy,cx+(float)cos(a)*6,cy+(float)sin(a)*6,textColor,1.3f);addHit(SidechainGain,{cx-14,r.y+1,28,26},selected,slot);}
            else if(source)p.circle(cx,cy,3.3f,color);
            else ui::drawPreviewIcon(p.g,{cx-9,cy-9,18,18},direct?ui::ButtonIcon::Route:ui::ButtonIcon::ArrowUpToLine,RGB(color.GetR(),color.GetG(),color.GetB()),15);
            if(!source&&selected!=MasterChannel){ui::drawPreviewIcon(p.g,{cx-7,r.y+27,14,12},send&&send->sidechain?ui::ButtonIcon::Sidechain:ui::ButtonIcon::ChevronUp,RGB(color.GetR(),color.GetG(),color.GetB()),12);addHit(MixerRoutePort,{cx-15,r.y+27,30,14},target,0,L"Channel routing");if(!send)addHit(MixerRoutePort,{cx-14,r.y+1,28,26},target,0,L"Channel routing");}
        }
        p.line(r.x+6,r.y+42,r.x+r.w-6,r.y+42,lineColor);
        if(links.empty()){p.text(d(L"Select source → right-click a destination arrow → Sidechain to this channel",L"Выберите источник → ПКМ по стрелке приёмника → Сайдчейн на этот канал"),{r.x+10,r.y+45,r.w-20,25},10,muted);return;}
        for(int n=0;n<int(links.size());n++)if(links[n].source==sidechainFocusSource&&links[n].slot==sidechainFocusSlot)sidechainPage=n;
        auto link=links[sidechainPage];auto&send=project.tracks[link.source].sends[link.slot];Color color=ink(send.sidechain);
        p.text((send.sidechain?L"SC  ":L"SEND  ")+routeName(link.source)+L"  →  "+routeName(send.target),{r.x+10,r.y+46,std::max(1.f,r.w-294),23},10,color);
        p.mono(number(send.gain*100,1)+L"%",{r.x+r.w-280,r.y+46,65,24},11,textColor);addHit(SidechainGain,{r.x+r.w-282,r.y+44,68,29},link.source,link.slot);
        button(p,send.preFader?L"PRE":L"POST",{r.x+r.w-210,r.y+46,47,24},SidechainMode,send.preFader,link.source);hits.back().extra=link.slot;
        button(p,L"⋯",{r.x+r.w-156,r.y+46,27,24},SidechainLinkMenu,false,link.source);hits.back().extra=link.slot;
        button(p,L"‹",{r.x+r.w-122,r.y+46,25,24},SidechainPage,false,-1);p.text(number(sidechainPage+1)+L"/"+number(links.size()),{r.x+r.w-93,r.y+46,48,24},9,muted,false,1);button(p,L"›",{r.x+r.w-39,r.y+46,25,24},SidechainPage,false,1);
    }
