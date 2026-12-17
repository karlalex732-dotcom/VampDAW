#pragma once
#include "loudness.hpp"
#include <future>
#include <set>
namespace pluto {
inline std::wstring safeStemName(const Track&t,int index){
    auto s=wide(t.name);for(auto&c:s)if(c<32||std::wstring(L"\\/:*?\"<>|").find(c)!=std::wstring::npos)c=L'_';
    if(s.size()>72){s.resize(72);if(s.back()>=0xd800&&s.back()<=0xdbff)s.pop_back();}
    return std::to_wstring(index+1)+L" - "+s+L".wav";
}
inline double sceneLength(const Project&p,int slot){
    double span=0;
    for(auto&t:p.tracks){int pat=t.scenes[slot]-1;if(!t.frozen&&pat>=0&&pat<=(int)t.patterns.size())span=std::max(span,patternLength(t,pat));}
    return span;
}
inline void appendScene(Project&p,int slot,double at,double duration){
    if(at<0||duration<=0||at+duration>16384.00001)throw std::runtime_error("Scene exceeds the song range");
    for(auto&t:p.tracks){
        int pat=t.scenes[slot]-1;if(t.frozen||pat<0||pat>(int)t.patterns.size())continue;
        Clip part{at,duration,pat};part.name=p.sceneNames[slot];
        if(t.clips.size()>=10000)throw std::runtime_error("Too many clips on track");
        t.clips.push_back(part);
    }
    p.bars=std::max(p.bars,(int)std::ceil((at+duration-1e-8)/4));
}
inline double nextSection(const Project&p){
    double end=0;for(auto&t:p.tracks)for(auto&c:t.clips)end=std::max(end,c.beat+c.length);
    return 4*std::ceil((end-1e-8)/4);
}
inline std::unique_ptr<RenderPlan> scenePreview(Project p,const PluginRack&rack,int scene,double rate){
    double length=0;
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
inline double sampleLevel(const Sample&s,double start=0){
    ProgramMeter meter(s.rate);size_t frames=std::min({s.left.size(),s.right.size(),size_t(s.rate)*30});
    size_t begin=size_t(clamp(start*s.rate,0,std::min(s.left.size(),s.right.size())));frames=std::min(frames,std::min(s.left.size(),s.right.size())-begin);
    for(size_t i=begin;i<begin+frames;i++)meter.add(s.left[i],s.right[i]);
    return meter.finish().first;
}
inline double mixLevel(RenderPlan&plan,int rate,double start,ExportControl&control){
    plan.loop=false;plan.headroom=true;
    auto renderer=std::make_unique<Renderer>();renderer->rate=rate;
    renderer->locate(plan.clock.seconds(start)*rate);
    std::array<float,MaxBlock*2>out{};ProgramMeter meter(rate);
    int total=int(clamp(plan.clock.duration(start,plan.length),0.,30.)*rate);
    if(!total)throw std::runtime_error("Place the playhead before the end of the song");
    for(int pos=0;pos<total;){
        if(control.cancel)throw std::runtime_error("Cancelled");
        int block=std::min(total-pos,MaxBlock);
        renderer->render(plan,out.data(),block,true);
        for(int i=0;i<block;i++)meter.add(out[2*i],out[2*i+1]);
        control.progress=(pos+=block)/double(total);
    }
    return meter.finish().first;
}
inline void exportChannels(Project p,const PluginRack&rack,std::set<int>ids,bool dry,
                           const fs::path&path,const ExportOptions&o,ExportControl&progress){
    if(ids.empty())return;
    int done=0;progress.batchCount=(int)ids.size();
    struct Restore{ExportControl&c;~Restore(){c.base=0;c.renderWeight=1;c.batchCount=0;}}restore{progress};
    for(auto&t:p.tracks){t.monitor=t.armed=false;}
    Json report={{"rate",o.rate},{"bits",o.bits},{"firstBeat",o.startBeat},{"lastBeat",o.endBeat},{"tailSeconds",o.tailSeconds},{"beforeEffects",dry},{"files",Json::array()}};

    for(int id:ids){
        if(progress.cancel)throw std::runtime_error("Cancelled");
        progress.batch=done+1;progress.base=done/double(ids.size());progress.renderWeight=1./ids.size();
        auto&t=p.tracks.at(id);auto bypass=t.pluginBypass;bool eq=t.channelEqEnabled;
        if(dry){
            t.channelEqEnabled=false;t.pluginBypass.resize(rack[id].size());
            for(size_t k=0;k<rack[id].size();k++)if(!rack[id][k]->instrument()&&!rack[id][k]->araActive())t.pluginBypass[k]=true;
        }
        auto plan=compile(p,rack,nullptr,o.rate);
        t.pluginBypass=bypass;t.channelEqEnabled=eq;
        plan->tapTrack=id;plan->postFader=!dry;plan->latency=plan->tracks.at(id).outputLatency;
        auto file=path/safeStemName(t,id);
        if(fs::exists(file))throw std::runtime_error("Stem file already exists");
        renderWav(*plan,file,o,&progress);
        report["files"].push_back({{"name",file.filename().u8string()},{"bus",t.bus},{"track",id+1},{"muted",!plan->tracks[id].audible}});
        std::ofstream(path/"channels.json")<<report.dump(2);
        progress.progress=++done/double(ids.size());
    }
}
}
