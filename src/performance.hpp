#pragma once
#include "engine.hpp"
#include <numeric>
#include <map>
namespace vamp {
inline std::vector<std::pair<int,int>> bypassSlowEffects(Project&session,const PluginRack&rack,int budget){
    std::vector<std::pair<int,int>> bypass;
    if(budget<0)return bypass;
    std::array<bool,TrackCount+1>live{};
    for(int i=0;i<(int)session.tracks.size();i++)if(session.tracks[i].monitor||session.tracks[i].armed)live[i]=true;
    for(size_t i=0;i<session.tracks.size();i++){
        bool changed=false;for(size_t n=0;n<session.tracks.size();n++)if(live[n]){
            auto mark=[&](int k){if(k>=0&&k<=MasterChannel&&!live[k]){live[k]=true;changed=true;}};
            mark(session.tracks[n].output);for(auto&s:session.tracks[n].sends)mark(s.target);
        }if(!changed)break;
    }
    for(int n=0;n<=MasterChannel;n++)if(live[n]){
        auto&t=n==MasterChannel?session.master:session.tracks[n];
        for(size_t k=0;k<rack[n].size();k++){
            auto&p=rack[n][k];if(!p||p->instrument()||p->araActive()||(k<t.pluginBypass.size()&&t.pluginBypass[k]))continue;
            if(p->latency()<=budget){budget-=std::max(0,p->latency());continue;}
            if(k>=t.pluginBypass.size())t.pluginBypass.resize(k+1);
            t.pluginBypass[k]=true;bypass.emplace_back(n,k);
        }
    }
    return bypass;
}
inline int harmonizedPitch(int pitch,const std::vector<ChordChange>&chords,double beat){
    auto it=std::upper_bound(chords.begin(),chords.end(),beat,[](double b,const ChordChange&c){return b<c.beat;});
    if(it==chords.begin())return pitch;
    --it;
    constexpr int tones[][4]={{0,4,7,0},{0,3,7,0},{0,4,7,10},{0,3,7,10},{0,5,7,0}};
    for(int delta=0;delta<=6;delta++)for(int key:{pitch-delta,pitch+delta})if(key>=0&&key<=127)
        for(int interval:tones[it->quality])if((key-it->root+120)%12==interval)return key;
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
    std::vector<Note> result;double step=t.arp==1?.5:t.arp==2?.25:t.arp==3?.125:1./3;
    for(size_t i=0;i<notes.size();){
        size_t end=i+1;while(end<notes.size()&&std::abs(notes[end].beat-notes[i].beat)<.001)end++;
        std::vector<size_t>keys;double stop=notes[i].beat;
        for(auto j=i;j<end;j++)if(!notes[j].muted){keys.push_back(j);stop=std::max(stop,notes[j].beat+notes[j].length);}
        stop=std::min(stop,length);
        for(int k=0;!keys.empty()&&notes[i].beat+k*step<stop-1e-6;k++){
            if(result.size()>=100000)throw std::runtime_error("Shorten the MIDI pattern before arpeggiating");
            auto n=notes[keys[k%keys.size()]];n.beat=notes[i].beat+k*step;n.length=std::min(step*.88,stop-n.beat);
            result.push_back(std::move(n));
        }
        i=end;
    }
    return result;
}
inline void autoCrossfade(Track&t,const TempoMap&clock){
    std::vector<Clip*>clips;
    for(auto&c:t.clips)if(!c.muted&&clipAudio(t,c))clips.push_back(&c);
    std::stable_sort(clips.begin(),clips.end(),[](auto*a,auto*b){return a->beat<b->beat;});
    for(size_t i=1;i<clips.size();i++){
        auto&a=*clips[i-1];auto&b=*clips[i];double end=a.beat+a.length;
        if(b.beat<=a.beat||b.beat>=end||b.beat+b.length<end)continue;
        double overlap=clock.duration(b.beat,end);
        if(!a.fadeOut&&!b.fadeIn)a.fadeOut=b.fadeIn=overlap;
    }
}
inline void setComp(Track&t,int take,double first,double last,const TempoMap&clock){
    std::vector<Clip>out;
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
    for(auto&z:zones)if(z.sample&&!z.sample->missing&&velocity>=z.low&&velocity<=z.high){
        auto d=std::abs(z.root-pitch);if(d<best){best=d;count=0;}if(d==best)count++;
    }
    if(!count)return nullptr;
    auto wanted=round%count;
    for(auto&z:zones)if(z.sample&&!z.sample->missing&&velocity>=z.low&&velocity<=z.high&&std::abs(z.root-pitch)==best&&wanted--==0)return &z;
    return nullptr;
}
inline std::vector<Note> detectMelody(const Sample&s,double offset,double duration,double bpm){
    if(s.rate<8000||s.left.size()!=s.right.size())return {};
    int stride=std::max(1,s.rate/8000);double sr=s.rate/double(stride);
    size_t pos=(size_t)clamp(offset*s.rate,0,s.left.size()),end=std::min(s.left.size(),pos+(size_t)(s.rate*clamp(duration,0,90)));
    int hop=(int)(sr*.015),lo=std::max(2,(int)(sr/1450)),hi=(int)(sr/45);
    std::vector<float>x(hi*3),diff(hi+1);
    std::vector<Note>notes;int last=-1,stable=0;double start=0,vel=0;
    auto flush=[&](double b){if(last>0&&stable>=3)notes.push_back({start,std::max(.01,b-start),last,(float)clamp(vel*2.7,.1,1)});};
    for(size_t k=pos;k+x.size()*stride<=end;k+=hop*stride){
        double rms=0;
        for(int i=0;i<(int)x.size();i++){auto a=k+i*stride;x[i]=(s.left[a]+s.right[a])*.5f;rms+=x[i]*x[i];}
        rms=std::sqrt(rms/x.size());int pitch=-1;
        if(rms>.005){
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
