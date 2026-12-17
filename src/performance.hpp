#pragma once
#include "engine.hpp"
#include <numeric>
#include <map>
namespace pluto {
// Sum serial delays, take the longest input at a merge, never charge unrelated inputs.
template<class Latency>
inline std::vector<std::pair<int,int>> monitorRouting(Project&session,int budget,Latency delays){
    std::vector<std::pair<int,int>> skipped;
    if(budget<0)return skipped;
    const int count=(int)session.tracks.size();
    std::array<int,TrackCount+1>incoming{},latency{};latency.fill(-1);
    std::vector<std::vector<int>>edges(TrackCount+1);
    std::vector<int>ready;
    for(int i=0;i<count;i++){
        auto&t=session.tracks[i];if(t.armed||t.monitor)latency[i]=0;
        auto edge=[&](int k){
            if((k>=0&&k<count||k==MasterChannel)&&k!=i){edges[i].push_back(k);incoming[k]++;}
        };
        edge(t.output);for(auto&s:t.sends)if(s.gain>0)edge(s.target);
    }
    for(int i=0;i<count;i++)if(!incoming[i])ready.push_back(i);
    for(size_t j=0;j<ready.size();j++){
        int id=ready[j];if(id==MasterChannel)continue;
        if(latency[id]>=0)delays(id,latency[id],budget,skipped);
        for(int next:edges[id]){
            latency[next]=std::max(latency[next],latency[id]);
            if(--incoming[next]==0)ready.push_back(next);
        }
    }
    if(latency[MasterChannel]>=0)delays(MasterChannel,latency[MasterChannel],budget,skipped);
    return skipped;
}
inline std::vector<std::pair<int,int>> bypassSlowEffects(Project&session,const PluginRack&rack,int budget){
    return monitorRouting(session,budget,[&](int n,int&used,int limit,auto&skip){
        auto&t=n==MasterChannel?session.master:session.tracks[n];
        for(size_t k=0;k<rack[n].size();k++){
            auto&p=rack[n][k];if(!p||(k<t.pluginBypass.size()&&t.pluginBypass[k]))continue;
            int latency=std::max(0,p->latency());
            if(!latency||latency<=limit-used||p->instrument()||p->araActive()){used+=latency;continue;}
            if(k>=t.pluginBypass.size())t.pluginBypass.resize(k+1);
            t.pluginBypass[k]=true;skip.emplace_back(n,k);
        }
    });
}
inline double arpPeriod(int mode){return mode==1?.5:mode==2?.25:mode==3?.125:1./3;}
inline int arpPosition(unsigned seq,int count,int mode){
    if(count<=1)return 0;
    if(mode==2){int k=seq%(count*2-2);return k<count?k:2*count-2-k;}
    return mode==1?count-1-int(seq%count):int(seq%count);
}
inline float fadeValue(double x,int shape){
    x=clamp(x,0,1);
    return (float)(shape==2?x*x*(3-2*x):shape==1?std::sin(x*1.5707963267948966):x);
}
inline int harmonizedPitch(int pitch,const std::vector<ChordChange>&chords,double beat,bool rootOnly=false){
    auto it=std::upper_bound(chords.begin(),chords.end(),beat,[](double b,const ChordChange&c){return b<c.beat;});
    if(it==chords.begin())return pitch;
    --it;
    constexpr int tones[][4]={{0,4,7,0},{0,3,7,0},{0,4,7,10},{0,3,7,10},{0,5,7,0}};
    for(int delta=0;delta<=11;delta++)for(int key:{pitch-delta,pitch+delta})if(key>=0&&key<=127)
        for(int interval:tones[it->quality])if((!rootOnly||!interval)&&(key-it->root+120)%12==interval)return key;
    return pitch;
}
inline std::vector<Note> midiChain(const Track&t,const std::vector<Note>&src,double length){
    auto notes=src;
    for(auto&n:notes){
        n.pitch=(int)clamp(n.pitch+t.transpose,0,127);
        n.velocity=(float)clamp(n.velocity*t.dynamics,0,1);
    }
    if(!t.arp)return notes;
    std::stable_sort(notes.begin(),notes.end(),[](auto&a,auto&b){return a.beat==b.beat?a.pitch<b.pitch:a.beat<b.beat;});
    std::vector<Note> result;double step=arpPeriod(t.arp);
    std::vector<size_t>keys;
    size_t i=0;double at=0;unsigned seq=0;
    while((i<notes.size()||!keys.empty())&&at<length-1e-7){
        keys.erase(std::remove_if(keys.begin(),keys.end(),[&](size_t k){return notes[k].beat+notes[k].length<=at+1e-7;}),keys.end());
        if(keys.empty()&&i<notes.size()&&notes[i].beat>at+1e-7){at=notes[i].beat;seq=0;if(at>=length)break;}
        while(i<notes.size()&&notes[i].beat<=at+1e-7){
            if(!notes[i].muted&&notes[i].beat+notes[i].length>at)keys.push_back(i);
            i++;
        }
        if(keys.empty())continue;
        std::stable_sort(keys.begin(),keys.end(),[&](size_t a,size_t b){return notes[a].pitch<notes[b].pitch;});
        auto n=notes[keys[arpPosition(seq++,(int)keys.size(),t.arpOrder)]];
        if(result.size()>=100000)throw std::runtime_error("MIDI pattern too long");
        double offset=at-n.beat;n.length=std::min({n.length-offset,length-at,step*t.arpGate});n.beat=at;
        for(auto&pt:n.expression)pt.beat-=offset;
        n.expression.erase(std::remove_if(n.expression.begin(),n.expression.end(),[&](auto&pt){return pt.beat<0||pt.beat>=n.length;}),n.expression.end());
        if(n.length>.000001)result.push_back(std::move(n));
        at+=step;
    }
    return result;
}
inline void autoCrossfade(Track&t,const TempoMap&clock,int shape=1,double limit=0){
    std::vector<Clip*>clips;
    for(auto&c:t.clips)if(!c.muted&&clipAudio(t,c))clips.push_back(&c);
    std::stable_sort(clips.begin(),clips.end(),[](auto*a,auto*b){return a->beat<b->beat;});
    for(size_t i=1;i<clips.size();i++){
        auto&a=*clips[i-1];auto&b=*clips[i];double end=a.beat+a.length;
        if(b.beat<=a.beat||b.beat>=end||b.beat+b.length<end)continue;
        double overlap=clock.duration(b.beat,end);
        if(!a.fadeOut&&!b.fadeIn){
            a.fadeOut=b.fadeIn=limit>0?std::min(overlap,limit):overlap;
            a.fadeShape=b.fadeShape=shape;
        }
    }
}
inline void setComp(Track&t,int take,double first,double last,const TempoMap&clock){
    std::vector<Clip>out;
    // Preserve the currently audible take outside the source material, even on a short last lap.
    double lo=last,hi=first;
    for(auto&c:t.clips)if(c.take==take&&c.beat<last&&c.beat+c.length>first){lo=std::min(lo,c.beat);hi=std::max(hi,c.beat+c.length);}
    first=std::max(first,lo);last=std::min(last,hi);if(last<=first)return;
    for(auto&c:t.clips){
        if(!c.take||c.beat>=last||c.beat+c.length<=first){out.push_back(c);continue;}
        auto part=[&](double a,double b,bool mute){
            if(b<=a+1e-6)return;
            Clip v=c;v.beat=a;v.length=b-a;v.muted=mute;v.offset+=clock.duration(c.beat,a);
            if(a>c.beat)v.fadeIn=.003;
            if(b<c.beat+c.length)v.fadeOut=.003;
            out.push_back(std::move(v));
        };
        double begin=std::max(first,c.beat),end=std::min(last,c.beat+c.length);
        part(c.beat,begin,c.muted);part(begin,end,c.take!=take);part(end,c.beat+c.length,c.muted);
    }
    if(out.size()>10000)throw std::runtime_error("Too many comp sections");
    t.clips.swap(out);
}
inline const SampleZone* chooseZone(const std::vector<SampleZone>&zones,int pitch,int velocity,unsigned round){
    int best=1000,count=0;
    for(auto&z:zones)if(z.sample&&!z.sample->missing&&pitch>=z.first&&pitch<=z.last&&velocity>=z.low&&velocity<=z.high){
        auto d=std::abs(z.root-pitch);if(d<best){best=d;count=0;}if(d==best)count++;
    }
    if(!count)return nullptr;
    auto wanted=round%count;
    for(auto&z:zones)if(z.sample&&!z.sample->missing&&pitch>=z.first&&pitch<=z.last&&velocity>=z.low&&velocity<=z.high&&std::abs(z.root-pitch)==best&&wanted--==0)return &z;
    return nullptr;
}
inline std::vector<Note> detectMelody(const Sample&s,double offset,double duration,double bpm,double threshold=.005,double minSeconds=.03,int minPitch=24,int maxPitch=100){
    if(s.rate<8000||s.left.size()!=s.right.size())return {};
    int stride=std::max(1,s.rate/8000);double sr=s.rate/double(stride);
    size_t pos=(size_t)clamp(offset*s.rate,0,s.left.size()),end=std::min(s.left.size(),pos+(size_t)(s.rate*clamp(duration,0,90)));
    int hop=(int)(sr*.015),lo=std::max(2,(int)(sr/1450)),hi=(int)(sr/45);
    std::vector<float>x(hi*3),diff(hi+1);
    std::vector<Note>notes;int last=-1,stable=0;double start=0,vel=0;
    auto flush=[&](double b){if(last>=minPitch&&last<=maxPitch&&stable>=2&&b-start>=minSeconds*bpm/60-1e-6)notes.push_back({start,std::max(.01,b-start),last,(float)clamp(vel*2.7,.1,1)});};
    for(size_t k=pos;k+x.size()*stride<=end;k+=hop*stride){
        double rms=0;
        for(int i=0;i<(int)x.size();i++){auto a=k+i*stride;x[i]=(s.left[a]+s.right[a])*.5f;rms+=x[i]*x[i];}
        rms=std::sqrt(rms/x.size());int pitch=-1;
        if(rms>threshold){
            double sum=0;
            for(int lag=1;lag<=hi;lag++){
                double delta=0;for(int n=0;n<hi*2;n++){double a=x[n]-x[n+lag];delta+=a*a;}
                sum+=delta;diff[lag]=(float)(sum>0?delta*lag/sum:1);
            }
            for(int i=lo;i<hi;i++)if(diff[i]<.18f&&diff[i+1]>=diff[i]){
                double denom=diff[i-1]-2*diff[i]+diff[i+1];
                double period=i+(denom>1e-6?.5*(diff[i-1]-diff[i+1])/denom:0);
                pitch=(int)std::round(69+12*std::log2(sr/period/440));break;
            }
        }
        double beat=(k-pos)/double(s.rate)*bpm/60;
        if(beat>=256){flush(256);return notes;}
        if(last!=pitch){flush(beat);start=beat;last=pitch;stable=0;vel=0;}
        stable++;vel=std::max(vel,rms);
    }
    flush(std::min(256.,(end-pos)/double(s.rate)*bpm/60));return notes;
}
}
