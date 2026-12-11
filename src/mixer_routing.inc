    // Sidechain controls edit the existing signal edge, so graph validation and PDC stay shared.
    int sidechainPage=0,sidechainFocusSource=-1,sidechainFocusSlot=-1;
    struct SidechainLink {int source,slot;};
    int sidechainRows()const{return height<830?1:height<880?2:3;}
    std::vector<SidechainLink> sidechainLinks()const{
        std::vector<SidechainLink> result;
        for(int source=0;source<(int)project.tracks.size();source++)
            for(int slot=0;slot<(int)project.tracks[source].sends.size();slot++){
                auto&send=project.tracks[source].sends[slot];
                if(source==selected||send.target==selected)result.push_back({source,slot});
            }
        return result;
    }
    Send* sidechainSend(int source,int slot){
        if(source<0||source>=(int)project.tracks.size()||slot<0||slot>=(int)project.tracks[source].sends.size())return nullptr;
        auto&send=project.tracks[source].sends[slot];return &send;
    }
    std::wstring routeName(int index)const{return index==MasterChannel?L"MASTER":number(index+1)+L" / "+vamp::wide(channel(index).name);}
    void addSidechain(){
        if(selected==MasterChannel){notify(L"Select a source track to create a sidechain");return;}
        if(channel(selected).sends.size()>=16){notify(L"Maximum 16 sends per track");return;}
        int destination=chooseDestination(selected);if(destination<0)return;
        auto candidate=project;candidate.tracks[selected].sends.push_back({destination,1,true,false});
        applyRouting(candidate);sidechainPage=0;
    }
    void sidechainContext(int source,int slot){
        auto*send=sidechainSend(source,slot);if(!send)return;
        HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Exact send level…");
        AppendMenuW(menu,MF_STRING,2,send->preFader?L"Switch to POST":L"Switch to PRE");
        AppendMenuW(menu,MF_STRING,3,L"Remove route");POINT pt;GetCursorPos(&pt);
        int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);
        if(id==1)sidechainExact(source,slot);
        else if(id==2||id==3){auto candidate=project;auto&sends=candidate.tracks[source].sends;
            if(id==2)sends[slot].preFader=!sends[slot].preFader;else sends.erase(sends.begin()+slot);applyRouting(candidate);}
    }
    void sidechainExact(int source,int slot){
        auto*send=sidechainSend(source,slot);if(!send)return;
        auto value=TextPrompt::show(window,L"Send level / 0–150%",number(send->gain*100,1));if(!value)return;
        try{size_t consumed=0;double amount=std::stod(*value,&consumed);
            if(consumed!=value->size()||!std::isfinite(amount)||amount<0||amount>150)throw std::runtime_error("Invalid sidechain level");
            history();send->gain=(float)(amount/100);changed();
        }catch(...){notify(L"Enter a send level from 0 to 150%");}
    }
    void sidechainMode(int source,int slot){
        if(!sidechainSend(source,slot))return;
        auto candidate=project;auto&send=candidate.tracks[source].sends[slot];send.preFader=!send.preFader;applyRouting(candidate);
    }
    void mixerRouting(Painter&p,Rect rect,float stripWidth){
        auto links=sidechainLinks();int rows=sidechainRows();sidechainPage=(int)clamp(sidechainPage,0,std::max(0,((int)links.size()-1)/rows));
        ui::ButtonState tone;tone.tone=ui::ButtonTone::Monitor;Color cable=ui::nativeColor(ui::buttonStateAccent(buttonPalette(),tone));
        p.fill(rect,panel,6);ui::drawPreviewIcon(p.g,{rect.x+12,rect.y+7,16,22},ui::ButtonIcon::Waypoints,RGB(cable.GetR(),cable.GetG(),cable.GetB()));
        p.text(L"SENDS / SC",{rect.x+35,rect.y+6,92,24},11,cable,true);
        p.text(routeName(selected),{rect.x+132,rect.y+6,std::max(1.f,rect.w-373),24},10,textColor);
        if(selected!=MasterChannel)button(p,L"+ Add route",{rect.x+rect.w-184,rect.y+6,106,27},SidechainAdd);
        if((int)links.size()>rows){p.text(number(sidechainPage+1)+L" / "+number(((int)links.size()+rows-1)/rows),{rect.x+rect.w-236,rect.y+6,47,27},10,muted,false,2);button(p,L"‹",{rect.x+rect.w-71,rect.y+6,27,27},SidechainPage,false,-1);button(p,L"›",{rect.x+rect.w-38,rect.y+6,27,27},SidechainPage,false,1);}
        p.text(L"Amount: drag up / down · Wheel · Ctrl: fine · Double-click: exact",{rect.x+12,rect.y+30,rect.w-24,17},9,muted);
        auto stripX=[&](int index)->float{if(index==MasterChannel)return work.x+(mixerPageTracks+.5f)*stripWidth;
            return index>=trackOffset&&index<trackOffset+mixerPageTracks?work.x+(index-trackOffset+.5f)*stripWidth:-1;};
        for(int row=0;row<rows;row++){int n=sidechainPage*rows+row;if(n>=(int)links.size())break;auto link=links[n];auto&send=project.tracks[link.source].sends[link.slot];float from=stripX(link.source),to=stripX(send.target);
            if(from<0||to<0)continue;bool focused=sidechainFocusSource==link.source&&sidechainFocusSlot==link.slot;float y=rect.y-10;
            GraphicsPath path;path.AddBezier(from,y,from,rect.y-1,to,rect.y-1,to,y);Pen wire(alpha(cable,send.gain<=0?45:focused?230:105),focused?2.f:1.2f);p.g.DrawPath(&wire,&path);
            p.circle(from,y,2,cable);p.line(to-3,y+3,to,y,cable);p.line(to+3,y+3,to,y,cable);
        }
        if(links.empty()){p.text(selected==MasterChannel?L"Select a source channel, then add a route to the channel you want to control.":L"Add a route: this channel triggers an effect on the target channel.",{rect.x+12,rect.y+52,rect.w-24,24},10,textColor);return;}
        for(int row=0;row<rows;row++){int n=sidechainPage*rows+row;if(n>=(int)links.size())break;auto link=links[n];auto&send=project.tracks[link.source].sends[link.slot];
            Rect r{rect.x+8,rect.y+51+row*48,rect.w-16,44};bool focused=sidechainFocusSource==link.source&&sidechainFocusSlot==link.slot;
            p.fill(r,focused?blend(raised,cable,.09f):raised,5);p.fill({r.x,r.y+7,2,r.h-14},send.gain>0?cable:muted,1);
            float cell=(r.w-292)/2;Rect source{r.x+8,r.y+4,cell,36},target{r.x+cell+44,r.y+4,cell,36};
            for(auto endpoint:{std::make_pair(source,link.source),std::make_pair(target,send.target)}){
                p.text(endpoint.second==link.source?L"SOURCE":send.sidechain?L"SIDECHAIN":L"AUX SEND",{endpoint.first.x,endpoint.first.y,endpoint.first.w,13},8,muted);
                p.text(routeName(endpoint.second),{endpoint.first.x,endpoint.first.y+13,endpoint.first.w,21},11,textColor,false,0,false);addHit(Select,endpoint.first,endpoint.second);
            }
            float arrowX=source.x+source.w+6,arrowY=r.y+24;Color signal=send.gain>0?cable:muted;
            p.line(arrowX,arrowY,arrowX+23,arrowY,alpha(signal,130),1.5f);p.line(arrowX+18,arrowY-4,arrowX+23,arrowY,signal,1.5f);p.line(arrowX+18,arrowY+4,arrowX+23,arrowY,signal,1.5f);
            if(animationLevel==3&&motion&&engine.playing&&send.gain>0&&engine.peaks[link.source]>.0005f){float phase=(float)(engine.beat.load()*.5-std::floor(engine.beat.load()*.5));p.circle(arrowX+phase*20,arrowY,2.3f,textColor);}
            float cx=r.x+r.w-218,cy=r.y+22,radius=12;Pen track(alpha(muted,65),3.f),arc(signal,3.f);arc.SetStartCap(LineCapRound);arc.SetEndCap(LineCapRound);
            p.g.DrawArc(&track,cx-radius,cy-radius,radius*2,radius*2,135.f,270.f);
            float fraction=(float)clamp(send.gain/1.5f,0,1);if(fraction>0)p.g.DrawArc(&arc,cx-radius,cy-radius,radius*2,radius*2,135.f,270.f*fraction);
            double angle=(135+270*fraction)*3.141592653589793/180;p.line(cx,cy,cx+(float)cos(angle)*8,cy+(float)sin(angle)*8,textColor,1.5f);
            p.text(L"AMOUNT",{cx+20,r.y+4,69,13},8,muted);p.mono(number(send.gain*100,0)+L"%",{cx+18,r.y+17,69,23},13,textColor);
            addHit(SidechainGain,{cx-18,r.y+2,108,40},link.source,link.slot);
            button(p,send.preFader?L"PRE":L"POST",{r.x+r.w-116,r.y+9,49,26},SidechainMode,send.preFader,link.source);hits.back().extra=link.slot;
            button(p,L"⋯",{r.x+r.w-60,r.y+9,25,26},SidechainLinkMenu,focused,link.source);hits.back().extra=link.slot;
            button(p,L"×",{r.x+r.w-29,r.y+9,23,26},SidechainRemove,false,link.source);hits.back().extra=link.slot;
        }
    }
