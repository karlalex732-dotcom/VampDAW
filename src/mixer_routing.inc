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
    std::wstring routeName(int index)const{return index==MasterChannel?L"MASTER":number(index+1)+L" / "+pluto::wide(channel(index).name);}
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
    #include "mixer_patchbay.inc"
