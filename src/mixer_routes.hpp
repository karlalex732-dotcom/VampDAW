#pragma once
#include "model.hpp"
#include <stdexcept>
namespace pluto {
inline int mixerSendSlot(const Project&p,int source,int target){
    if(source<0||source>=int(p.tracks.size()))return -1;
    auto&sends=p.tracks[source].sends;
    for(int i=0;i<int(sends.size());i++)if(sends[i].target==target)return i;
    return -1;
}
// Sidechain edges feed the detector bus only. The source's audible output stays intact.
inline int configureMixerSend(Project&p,int source,int target,bool sidechain,bool exclusive=false){
    if(source<0||source>=int(p.tracks.size())||target==source||
       (target!=MasterChannel&&(target<0||target>=int(p.tracks.size()))))
        throw std::runtime_error("Choose a different destination channel");
    auto&t=p.tracks[source];
    if(exclusive&&!sidechain){
        t.output=target;
        t.sends.erase(std::remove_if(t.sends.begin(),t.sends.end(),[](auto&s){return !s.sidechain;}),t.sends.end());
        return -1;
    }
    if(exclusive)t.sends.erase(std::remove_if(t.sends.begin(),t.sends.end(),[&](auto&s){return s.sidechain&&s.target!=target;}),t.sends.end());
    int slot=mixerSendSlot(p,source,target);
    if(!sidechain&&t.output==target){if(slot>=0)t.sends.erase(t.sends.begin()+slot);return -1;}
    if(slot>=0){t.sends[slot].sidechain=sidechain;return slot;}
    if(t.sends.size()>=16)throw std::runtime_error("Maximum 16 sends per track");
    t.sends.push_back({target,1,sidechain,false});return int(t.sends.size())-1;
}
}
