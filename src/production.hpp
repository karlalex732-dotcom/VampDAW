#pragma once
#include "loudness.hpp"
#include <future>
#include <set>
namespace vamp {
inline std::wstring safeStemName(const Track&t,int index){
    auto s=wide(t.name);for(auto&c:s)if(c<32||std::wstring(L"\\/:*?\"<>|").find(c)!=std::wstring::npos)c=L'_';
    if(s.size()>72)s.resize(72);
    return std::to_wstring(index+1)+L" - "+s+L".wav";
}
inline std::unique_ptr<RenderPlan> scenePreview(Project p,const PluginRack&rack,int scene,double rate){
    double length=4;
    for(auto&t:p.tracks){
        t.clips.clear();int pat=t.scenes[scene]-1;
        if(t.frozen||pat<0||pat>(int)t.patterns.size())continue;
        length=std::max(length,patternLength(t,pat));
    }
    bool any=false;
    for(auto&t:p.tracks){
        int pat=t.scenes[scene]-1;
        if(t.frozen||pat<0||pat>(int)t.patterns.size()){if(t.frozen)t.mute=true;continue;}
        double len=patternLength(t,pat);
        for(double start=0;start<length-.0001;start+=std::max(len,.0625))t.clips.push_back({start,std::min(len,length-start),pat});
        any=true;
    }
    if(!any)throw std::runtime_error("Add a pattern to this scene first");
    p.bars=(int)std::ceil(length/4);p.loop=p.rangeEnabled=true;p.loopStart=0;p.loopEnd=length;
    auto plan=compile(p,rack,nullptr,rate);plan->length=length;return plan;
}
inline double sampleLevel(const Sample&s){
    ProgramMeter meter(s.rate);size_t frames=std::min({s.left.size(),s.right.size(),size_t(s.rate)*30});
    for(size_t i=0;i<frames;i++)meter.add(s.left[i],s.right[i]);
    return meter.finish().first;
}
inline void exportChannels(Project p,const PluginRack&rack,std::set<int>ids,bool dry,
                           const fs::path&path,const ExportOptions&o,ExportControl&progress){
    int done=0;
    for(int id:ids){
        if(progress.cancel)throw std::runtime_error("Cancelled");
        auto&t=p.tracks.at(id);auto bypass=t.pluginBypass;bool eq=t.channelEqEnabled;
        if(dry){
            t.channelEqEnabled=false;t.pluginBypass.resize(rack[id].size());
            for(size_t k=0;k<rack[id].size();k++)if(!rack[id][k]->instrument()&&!rack[id][k]->araActive())t.pluginBypass[k]=true;
        }
        auto plan=compile(p,rack,nullptr,o.rate);
        t.pluginBypass=bypass;t.channelEqEnabled=eq;
        plan->tapTrack=id;plan->postFader=!dry;plan->latency=plan->tracks.at(id).outputLatency;
        renderWav(*plan,path/safeStemName(t,id),o,&progress);
        progress.progress=++done/double(ids.size());
    }
}
}
