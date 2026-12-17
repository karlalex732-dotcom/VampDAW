#include "engine.hpp"
#include "performance.hpp"
#include <map>
#include "metronome.hpp"
#include "song_tools.hpp"
#include "native_fx.hpp"
#ifdef _WIN32
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <avrt.h>
#include <functiondiscoverykeys_devpkey.h>
#include <ks.h>
#include <ksmedia.h>
#include <xmmintrin.h>
#endif
#include <stdexcept>
#include <cstring>
#ifdef _WIN32
#include <mmddk.h>
#endif

namespace pluto {
std::unique_ptr<RenderPlan>compile(const Project&p,const PluginRack&plugins,const RenderPlan*previous,double sampleRate){
    if(p.tracks.empty()||p.tracks.size()>TrackCount)throw std::runtime_error("Expected 1–512 tracks");
    auto plan=std::make_unique<RenderPlan>();plan->bpm=p.bpm;plan->clock=songClock(p);plan->length=p.bars*4.;plan->loop=p.loop;plan->loopStart=p.rangeEnabled&&p.loopEnd>p.loopStart?p.loopStart:0;plan->loopEnd=p.rangeEnabled&&p.loopEnd>p.loopStart?p.loopEnd:plan->length;plan->tracks.resize(p.tracks.size());
    auto setup=[&](const Track&t,RenderTrack&out,int channel,const RenderTrack*old){
        out.pluginEnvelopes.resize(plugins[channel].size());out.mono=t.channelMode==1;
        out.channelEqEnabled=t.channelEqEnabled&&!t.frozen;out.channelEqState=t.channelEqState;if(t.channelEqEnabled||!t.channelEqState.empty()){if(old&&old->channelEq&&old->channelEq->rate==sampleRate&&old->channelEq->state()==t.channelEqState)out.channelEq=old->channelEq;else{out.channelEq=std::make_shared<NativeEffect>(0,sampleRate);if(!t.channelEqState.empty())out.channelEq->restore(t.channelEqState);}}
        for(size_t slot=0;slot<plugins[channel].size();slot++)if(plugins[channel][slot]->araActive()&&(channel==MasterChannel||slot!=0||t.sampler||t.audioInput||t.external))throw std::runtime_error("ARA requires the first slot of a dedicated Playlist audio track");
        out.pluginSourceTrack=t.frozen?-1:t.pluginSourceTrack;out.pluginSourceSlot=t.pluginSourceSlot;out.pluginSourceBus=t.pluginSourceBus;out.pluginSourceChannel=t.pluginSourceChannel;out.frozen=t.frozen;out.volume=t.volume;out.pan=t.pan;out.audible=!t.mute;out.sound=t.sound;out.external=t.external;out.midiChannel=t.midiChannel;
        if(t.vca>=1&&t.vca<=8)out.volume*=std::pow(10.f,p.vcaDb[t.vca-1]/20.f);
        out.zones=t.zones;out.arp=t.arp;out.arpGate=t.arpGate;out.arpOrder=t.arpOrder;out.dynamics=t.dynamics;out.transpose=t.transpose;out.mpe=t.mpe;
        float center=channel==MasterChannel?1.41421356237f:1;out.gainL=out.volume*center*(float)cos((t.pan+1)*.7853981633974483);out.gainR=out.volume*center*(float)sin((t.pan+1)*.7853981633974483);
        out.automation=t.automation;out.autoEnabled=t.automationEnabled;out.autoTarget=t.automationTarget;out.autoSlot=t.automationSlot;out.autoParam=t.automationParam;
        auto envelope=[&](const AutomationLane&lane){if(!t.automationRead||!lane.enabled||lane.points.empty())return;if(lane.target==0){out.volumeEnvelope=lane.points;out.volumeAutomation=true;}else if(lane.target==1){out.panEnvelope=lane.points;out.panAutomation=true;}else if(lane.slot>=0&&lane.slot<(int)out.pluginEnvelopes.size()){auto&lines=out.pluginEnvelopes[lane.slot];auto found=std::find_if(lines.begin(),lines.end(),[&](auto&line){return line.parameter==lane.parameter;});if(found==lines.end())lines.push_back(lane);else *found=lane;}};for(auto&lane:t.automationLanes)envelope(lane);envelope({t.automationTarget,t.automationSlot,t.automationParam,t.automationName,t.automationEnabled,t.automation});
        out.sample=t.sample;out.sampler=t.sampler;out.chromatic=t.chromatic;out.oneShot=t.oneShot;out.rootNote=t.rootNote;out.slices=t.slices;out.plugins=plugins[channel];out.bypass=t.pluginBypass;out.scheduled=!t.clips.empty();out.monitor=t.monitor;out.armed=t.armed;out.inputPair=t.inputPair;out.inputMode=t.inputMode;out.asioInputPair=t.asioInputPair;out.audioInput=t.audioInput;
        if(t.frozen){if(!t.freezeAudio)throw std::runtime_error("Frozen audio is missing; unfreeze the track");if(std::abs(t.freezeBpm-p.bpm)>1e-6)throw std::runtime_error("Unfreeze tracks before changing tempo");out.plugins.clear();out.monitor=false;out.armed=false;out.external=false;out.audioInput=false;out.sample.reset();out.sampler=false;out.scheduled=true;}
        bool noteInput=false;for(auto&plugin:out.plugins)noteInput|=plugin->acceptsNotes();size_t capacity=noteInput?MaxBlockEvents:0;out.dsp=old&&old->dsp&&old->dsp->notes.size()==capacity?old->dsp:std::make_shared<TrackDSP>(capacity);
        for(size_t slot=0;slot<out.plugins.size();slot++)if(slot>=out.bypass.size()||!out.bypass[slot])out.pluginLatency+=out.plugins[slot]->latency();
    };
    const int count=(int)p.tracks.size();int noteId=0;bool solo=false;std::array<bool,TrackCount>enabled{};std::array<int,TrackCount>incoming{};
    for(int i=0;i<count;i++){
        noteId=0;auto&t=p.tracks[i];auto&out=plan->tracks[i];const RenderTrack*old=previous&&i<(int)previous->tracks.size()?&previous->tracks[i]:nullptr;setup(t,out,i,old);solo|=t.solo;enabled[i]=t.solo;
        auto edge=[&](int target,float gain,bool sidechain,bool pre){if(target!=MasterChannel&&(target<0||target>=count))throw std::runtime_error("Routing target does not exist");if(target==i)throw std::runtime_error("A channel cannot feed itself");if(target!=MasterChannel&&p.tracks[target].frozen)return;out.edges.push_back({target,gain,sidechain,pre,{}});if(target!=MasterChannel)incoming[target]++;};
        edge(t.output,1,false,false);for(auto&s:t.sends)edge(s.target,s.gain,s.sidechain,s.preFader);
        auto araTarget=[&](int target){return target!=MasterChannel&&target>=0&&target<count&&!plugins[target].empty()&&plugins[target][0]->araActive();};if(araTarget(t.output))throw std::runtime_error("Route to a bus after ARA, not into an ARA source track");for(auto&s:t.sends)if(!s.sidechain&&araTarget(s.target))throw std::runtime_error("An ARA source track cannot receive audio sends");
        std::vector<Clip>cached;if(t.frozen){Clip c;c.length=audioBeatLength(p,0,t.freezeAudio->left.size()/double(t.freezeAudio->rate));c.audio=t.freezeAudio;cached.push_back(c);}
        if(p.crossfades&&!t.frozen){Track copy;copy.clips=t.clips;copy.sample=t.sample;copy.audioInput=t.audioInput;copy.sampler=t.sampler;autoCrossfade(copy,plan->clock,p.crossfadeShape,p.crossfadeLimit);cached.swap(copy.clips);}
        std::map<int,std::vector<Note>> transformed;
        auto playbackNotes=[&](int pat)->const std::vector<Note>&{
            if(!t.transpose&&!t.arp&&t.dynamics==1)return patternNotes(t,pat);
            auto it=transformed.find(pat);if(it!=transformed.end())return it->second;
            return transformed.emplace(pat,midiChain(t,patternNotes(t,pat),patternLength(t,pat))).first->second;
        };
        for(auto&clip:t.frozen||p.crossfades?cached:t.clips){if(clip.muted)continue;auto audio=clipAudio(t,clip);if(audio){if(audio->missing||(clip.warp&&clip.warpReference&&clip.warpReference->missing))continue;out.clipSamples.push_back(audio);double offset=clip.offset;if(clip.warp){audio=renderWarp(*audio,clip,plan->clock);out.clipSamples.push_back(audio);offset=0;}double seconds=std::min(plan->clock.duration(clip.beat,clip.beat+clip.length),std::max(0.,audio->left.size()/double(audio->rate)-offset));if(seconds<=0)continue;int id=++noteId;plan->events.push_back({clip.beat,i,60,id,1,true,offset,seconds,clip.fadeIn,clip.fadeOut,clip.gain});plan->events.back().audio=audio.get();plan->events.back().fadeShape=clip.fadeShape>=0?clip.fadeShape:0;plan->events.push_back({plan->clock.beat(plan->clock.seconds(clip.beat)+seconds),i,60,id,0,false});plan->events.back().audio=audio.get();}
            else if(!t.audioInput){double length=patternLength(t,clip.pattern);for(double start=clip.beat-std::fmod(clip.patternOffset,length);start<clip.beat+clip.length-.00001;start+=length)for(auto&n:playbackNotes(clip.pattern)){if(n.muted)continue;double beat=start+n.beat,end=std::min(beat+n.length,clip.beat+clip.length);if(beat>=clip.beat+clip.length-.00001||beat>=plan->length||end<=clip.beat)continue;int id=++noteId;
                    double begin=std::max(beat,clip.beat);
                    int pitch=t.followChords&&!n.fixedPitch?harmonizedPitch(n.pitch,p.chords,begin,t.chordRoot):n.pitch;
                    int ch=t.mpe&&n.channel==0?1+(id-1)%15:n.channel;
                    if(n.articulation>=0){
                        auto keyId=++noteId;double at=std::max(0.,begin-.02);
                        plan->events.push_back({at,i,n.articulation,keyId,.8f,true});plan->events.back().switchOnly=true;
                        plan->events.push_back({at+.015,i,n.articulation,keyId,0,false});plan->events.back().switchOnly=true;
                    }
                    plan->events.push_back({begin,i,pitch,id,n.velocity,true,0,plan->clock.duration(begin,end),0,0,1,0,n.pan,n.fine,ch});
                    if(t.mpe)for(auto&pt:n.expression)if(beat+pt.beat<end){
                        Event ex{};ex.beat=std::max(begin,beat+pt.beat);ex.track=i;ex.id=id;ex.channel=ch;ex.expression=(pt.message&~15u)|ch;
                        plan->events.push_back(ex);
                    }
                    plan->events.push_back({end,i,pitch,id,0,false,0,0,0,0,1,0,0,0,ch});
                    if(plan->events.size()>4000000)throw std::runtime_error("Too many MIDI events");}}
            if(plan->events.size()>4000000)throw std::runtime_error("Project exceeds four million scheduled note events");
        }
    }
    plan->pluginReturns.resize(count);
    for(int target=0;target<count;target++){auto&t=plan->tracks[target];if(t.pluginSourceTrack<0)continue;int source=t.pluginSourceTrack;if(source>=count||source==target||t.pluginSourceSlot<0||t.pluginSourceBus<0||t.pluginSourceChannel<0||t.pluginSourceChannel>=64)throw std::runtime_error("Invalid plugin output return");plan->pluginReturns[source].push_back(target);incoming[target]++;}
    setup(p.master,plan->master,MasterChannel,previous?&previous->master:nullptr);plan->master.external=false;
    std::vector<const Plugin*>instances;for(auto&t:plan->tracks)for(auto&plug:t.plugins){if(std::find(instances.begin(),instances.end(),plug.get())!=instances.end())plan->parallelSafe=false;instances.push_back(plug.get());}for(auto&plug:plan->master.plugins)if(std::find(instances.begin(),instances.end(),plug.get())!=instances.end())plan->parallelSafe=false;
    for(int i=0;i<count;i++)if(!incoming[i])plan->order.push_back(i);
    for(size_t head=0;head<plan->order.size();head++){int source=plan->order[head];for(auto&edge:plan->tracks[source].edges)if(edge.target!=MasterChannel&&--incoming[edge.target]==0)plan->order.push_back(edge.target);for(int target:plan->pluginReturns[source])if(--incoming[target]==0)plan->order.push_back(target);}
    if((int)plan->order.size()!=count)throw std::runtime_error("Routing creates a feedback cycle. Choose another destination.");
    std::array<int,TrackCount>depth{};for(int i:plan->order){for(auto&e:plan->tracks[i].edges)if(e.target!=MasterChannel)depth[e.target]=std::max(depth[e.target],depth[i]+1);for(int target:plan->pluginReturns[i])depth[target]=std::max(depth[target],depth[i]+1);}for(int i:plan->order){if(plan->levels.size()<=(size_t)depth[i])plan->levels.resize(depth[i]+1);plan->levels[depth[i]].push_back(i);}
    if(solo){for(int pass=0;pass<count;pass++){bool change=false;for(int i=0;i<count;i++)for(auto&e:plan->tracks[i].edges)if(e.target!=MasterChannel&&enabled[e.target]&&!enabled[i]){enabled[i]=true;change=true;}for(int source=0;source<count;source++)for(int target:plan->pluginReturns[source])if(enabled[target]&&!enabled[source]){enabled[source]=true;change=true;}if(!change)break;}
        for(int i:plan->order)if(enabled[i])for(auto&e:plan->tracks[i].edges)if(e.target!=MasterChannel)enabled[e.target]=true;
        for(int i=0;i<count;i++)plan->tracks[i].audible&=enabled[i];}
    for(int i:plan->order){auto&track=plan->tracks[i];if(track.pluginSourceTrack>=0){auto&source=plan->tracks[track.pluginSourceTrack];int tapLatency=source.inputLatency;int end=std::min(int(source.plugins.size()),track.pluginSourceSlot+1);for(int slot=0;slot<end;slot++)if(slot>=int(source.bypass.size())||!source.bypass[slot])tapLatency+=source.plugins[slot]->latency();track.inputLatency=std::max(track.inputLatency,tapLatency);}track.outputLatency=track.inputLatency+track.pluginLatency;
        for(auto&edge:track.edges){auto&target=edge.target==MasterChannel?plan->master:plan->tracks[edge.target];target.inputLatency=std::max(target.inputLatency,track.outputLatency);}}
    plan->latency=plan->master.inputLatency+plan->master.pluginLatency;
    if(plan->latency>1048576)throw std::runtime_error("The routing graph exceeds the PDC limit of 1048576 samples");
    for(int i=0;i<count;i++){auto&track=plan->tracks[i];const RenderTrack*old=previous&&i<(int)previous->tracks.size()?&previous->tracks[i]:nullptr;
        track.sourceDelay=old&&old->sourceDelay&&old->sourceDelay->samples==track.inputLatency?old->sourceDelay:std::make_shared<StereoDelay>(track.inputLatency);
        for(size_t edgeIndex=0;edgeIndex<track.edges.size();edgeIndex++){auto&edge=track.edges[edgeIndex];int targetLatency=edge.target==MasterChannel?plan->master.inputLatency:plan->tracks[edge.target].inputLatency;int delay=targetLatency-track.outputLatency;
            if(old&&edgeIndex<old->edges.size()){auto&prior=old->edges[edgeIndex];if(prior.target==edge.target&&prior.sidechain==edge.sidechain&&prior.preFader==edge.preFader&&prior.delay&&prior.delay->samples==delay)edge.delay=prior.delay;}
            if(!edge.delay)edge.delay=std::make_shared<StereoDelay>(delay);}}
    std::stable_sort(plan->events.begin(),plan->events.end(),[](const Event&a,const Event&b){return a.beat==b.beat?a.on<b.on:a.beat<b.beat;});uint64_t signature=1469598103934665603ull;auto hash=[&](uint64_t value){signature^=value;signature*=1099511628211ull;};auto real=[&](double value){uint64_t bits;memcpy(&bits,&value,8);hash(bits);};real(plan->length);real(plan->bpm);for(auto&t:p.tempoMap){real(t.beat);real(t.bpm);hash(t.ramp);}for(auto&m:p.meterMap){real(m.beat);hash(m.numerator);hash(m.denominator);}real(plan->loopStart);real(plan->loopEnd);for(auto&track:plan->tracks){hash(track.audible);hash(track.sound);hash(track.external);hash(track.audioInput);hash(track.sampler);hash(track.chromatic);hash(track.rootNote);hash(track.mpe);for(auto&zone:track.zones){hash((uintptr_t)zone.sample.get());hash(zone.low);hash(zone.high);hash(zone.root);}for(auto&slice:track.slices){real(slice.start);real(slice.end);real(slice.semitones);real(slice.gain);hash(slice.reverse);}hash((uintptr_t)track.sample.get());}for(auto&event:plan->events){uint64_t eventHash=1469598103934665603ull;auto add=[&](uint64_t value){eventHash^=value;eventHash*=1099511628211ull;};auto addReal=[&](double value){uint64_t bits;memcpy(&bits,&value,8);add(bits);};addReal(event.beat);add(event.pitch);addReal(event.velocity);addReal(event.sampleOffset);addReal(event.duration);addReal(event.fadeIn);addReal(event.fadeOut);addReal(event.clipGain);addReal(event.pan);addReal(event.fine);add(event.channel);add((uintptr_t)event.audio);add(event.fadeShape);hash(event.fadeShape);hash(event.expression);event.signature=eventHash;if(event.on&&!event.expression){auto&signatures=plan->tracks[event.track].eventSignatures;if(signatures.size()<(size_t)event.id)signatures.resize(event.id);signatures[event.id-1]=eventHash;}real(event.beat);hash(event.track);hash(event.pitch);hash(event.on);real(event.velocity);real(event.sampleOffset);real(event.duration);real(event.fadeIn);real(event.fadeOut);real(event.clipGain);real(event.pan);real(event.fine);hash(event.channel);hash((uintptr_t)event.audio);plan->maxDuration=std::max(plan->maxDuration,plan->clock.beat(plan->clock.seconds(event.beat)+event.duration)-event.beat);}plan->contentSignature=signature;return plan;
}
Renderer::Renderer(){for(auto&channel:bend)channel.fill(1);for(int i=0;i<2048;i++){double phase=i/2048.;waves[0][i]=(float)sin(phase*6.283185307179586);waves[1][i]=(float)(4*std::abs(phase-.5)-1);waves[2][i]=(float)(sin(phase*6.283185307179586)*.8+sin(phase*12.566370614359172)*.2);}}
void Renderer::reset(){countIn(0);position=0;resetVoices=true;lastPlan=nullptr;wasPlaying=false;finished=false;chaseRequested=true;lastContent=~uint64_t(0);}
void Renderer::live(const RenderPlan&,const MidiCommand&m,int){if(pendingCount<(int)pendingMidi.size())pendingMidi[pendingCount++]=m;}
void Renderer::activate(const RenderPlan&p,int track){if(track<0||track>=(int)p.tracks.size()||active[track])return;active[track]=true;auto&d=*p.tracks[track].dsp;
    for(auto*buffer:{&d.sourceL,&d.sourceR,&d.left,&d.right,&d.sideL,&d.sideR,&d.postL,&d.postR})std::fill_n(buffer->data(),blockFrames,0.f);}
void Renderer::expression(const RenderPlan&p,int track,uint32_t m){
    auto&t=p.tracks[track];int ch=m&15,status=m&240;float v=((m>>8)&127)/127.f;
    if(midiOut&&t.external)midiOutShortMsg(midiOut,m);
    for(auto&plug:t.plugins)if(plug->acceptsNotes())plug->midiMessage(m);
    double factor=status==224?std::pow(2.,(((m>>8)&127)+128.*((m>>16)&127)-8192)/8192.*4.):1;
    auto previous=bend[track][ch];if(status==224)bend[track][ch]=factor;
    for(int j=0;j<voiceCount;j++){auto&voice=voices[j];
        if(voice.active&&voice.instrumentNote&&voice.track==track&&voice.channel==ch){
            if(status==224)voice.step*=factor/previous;
            if(status==208)voice.pressure=.25f+.75f*v;
            if(status==176&&((m>>8)&127)==74)voice.brightness=.02f+.98f*((m>>16)&127)/127.f;
        }
    }
}
void Renderer::event(const RenderPlan&p,const Event&e,int offset){
    if(e.track<0||e.track>=(int)p.tracks.size())return;auto&t=p.tracks[e.track];if(t.frozen&&!e.audio)return;activate(p,e.track);auto&d=*t.dsp;
    if(e.expression){if(t.audible)expression(p,e.track,e.expression);return;}
    if(!e.audio&&!t.audioInput&&t.external&&midiOut&&(!e.on||t.audible)){DWORD message=(e.on?0x90:0x80)|(t.mpe?e.channel:t.midiChannel-1)|(e.pitch<<8)|(int(clamp(e.velocity,0,1)*127)<<16);midiOutShortMsg(midiOut,message);}
    if(!e.audio&&!t.audioInput&&d.noteCount<(int)d.notes.size())d.notes[d.noteCount++]={offset,e.pitch,e.id,e.velocity,e.on,e.channel};
    if(e.switchOnly)return;
    if(!e.on){if(!e.audio&&t.sampler&&t.zones.empty()&&t.oneShot)return;for(int i=0;i<voiceCount;i++)if(voices[i].active&&voices[i].id==e.id&&voices[i].track==e.track){auto&v=voices[i];if(v.instrumentNote&&sustain[e.track][e.channel])v.sustainPending=true;else v.releasing=true;}return;}
    if(!t.audible||(t.audioInput&&!e.audio)||(e.audio&&e.audio->missing)||(!e.audio&&t.sample&&t.sample->missing))return;Voice*voice=nullptr;if(voiceCount<MaxVoices)voice=&voices[voiceCount++];else voice=&*std::min_element(voices.begin(),voices.end(),[](auto&a,auto&b){return a.env<b.env;});
    *voice={};voice->signature=e.signature;voice->active=true;voice->id=e.id;voice->track=e.track;voice->pitch=e.pitch;voice->channel=e.channel;voice->gain=e.velocity*.3f;if(e.audio)voice->env=1;
    voice->audio=e.audio?e.audio:t.sample.get();if(voice->audio)voice->position=(e.sampleOffset+e.elapsed)*voice->audio->rate;voice->audioAge=e.elapsed;voice->duration=e.duration;voice->fadeIn=e.fadeIn;voice->fadeOut=e.fadeOut;voice->clipGain=e.clipGain;voice->fadeShape=e.fadeShape;
    voice->noteL=e.pan>0?1-e.pan:1;voice->noteR=e.pan<0?1+e.pan:1;
    voice->sampleEnd=voice->audio?voice->audio->left.size():0;
    voice->step=voice->audio?voice->audio->rate/rate*std::pow(2.,(e.pitch-60)/12.):440.*std::pow(2.,(e.pitch-69)/12.)/rate;voice->step*=std::pow(2.,e.fine/1200.);if(!e.audio&&t.sampler&&t.sample&&t.zones.empty()){int pad=t.chromatic?0:e.pitch-t.rootNote;if(pad<0||pad>=(int)t.slices.size()){voice->active=false;return;}auto&slice=t.slices[pad];voice->sampleBegin=clamp(slice.start*t.sample->rate,0,t.sample->left.size());voice->sampleEnd=clamp(slice.end*t.sample->rate,voice->sampleBegin,t.sample->left.size());if(voice->sampleEnd<=voice->sampleBegin+1){voice->active=false;return;}voice->reverse=slice.reverse;voice->step=t.sample->rate/rate*std::pow(2.,(slice.semitones+(t.chromatic?e.pitch-t.rootNote:0)+e.fine/100.)/12);voice->position=voice->reverse?voice->sampleEnd-2:voice->sampleBegin;voice->position+=(voice->reverse?-1:1)*e.elapsed*rate*voice->step;voice->clipGain*=slice.gain;voice->duration=(slice.end-slice.start)/std::pow(2.,(slice.semitones+(t.chromatic?e.pitch-t.rootNote:0)+e.fine/100.)/12.);}
    if(!e.audio&&!t.zones.empty()){
        auto*z=chooseZone(t.zones,e.pitch,std::max(1,(int)std::lround(127*e.velocity)),roundRobin[e.track][e.pitch]++);
        if(!z){voice->active=false;return;}
        voice->layer=true;voice->gain*=z->gain;voice->audio=z->sample.get();voice->sampleBegin=0;voice->sampleEnd=voice->audio->left.size();
        voice->step=voice->audio->rate/rate*std::pow(2.,(e.pitch-z->root+e.fine/100.)/12.);
        voice->position=e.elapsed*rate*voice->step;voice->duration=0;
    }
    voice->instrumentNote=!e.audio;if(t.mpe&&e.id>0)bend[e.track][e.channel]=1;if(voice->instrumentNote)voice->step*=bend[e.track][e.channel];
    voice->noise=(uint32_t)(e.id*2654435761u+1);
}
void Renderer::releaseArp(const RenderPlan&p,int track,int offset){
    auto&a=arps[track];
    if(a.pitch>=0)event(p,{0,track,a.pitch,-2000000-track,0,false,0,0,0,0,1,0,0,0,a.ch},offset);
    a.pitch=-1;
}
void Renderer::playArps(const RenderPlan&p,int offset,double step){
    for(int j=0;j<arpCount;j++){
        int i=arpTracks[j];
        auto&live=p.tracks[i];auto&a=arps[i];a.mode=live.arp;
        if(a.pitch>=0&&a.gate<=1e-10)releaseArp(p,i,offset);
        if(a.next<=1e-10){
            releaseArp(p,i,offset);
            std::array<int,128>which;int n=0;
            for(int k=0;k<heldCount;k++)if(heldKeys[k].track==i)which[n++]=k;
            std::sort(which.begin(),which.begin()+n,[&](int l,int r){return heldKeys[l].note<heldKeys[r].note;});
            auto key=heldKeys[which[arpPosition((unsigned)a.sequence++,n,live.arpOrder)]];
            a.ch=key.channel;a.pitch=(int)clamp(key.note+live.transpose,0,127);
            a.next+=arpPeriod(live.arp);a.gate=live.arpGate*arpPeriod(live.arp);
            event(p,{0,i,a.pitch,-2000000-i,(float)clamp(key.velocity*live.dynamics,0,1),true,0,0,0,0,1,0,0,0,a.ch},offset);
        }
        a.gate-=step;a.next-=step;
    }
}
void Renderer::renderSlice(const RenderPlan&p,float*out,int frames,bool playing,const float*inputL,const float*inputR,const float*const*extraInputs,const float*const*deviceInputs,int deviceInputCount){
    const bool blockPlaying=playing;
    frames=std::min(frames,MaxBlock);blockFrames=frames;active.fill(false);peaks.fill(0);peaksL.fill(0);peaksR.fill(0);masterPeak=masterPeakL=masterPeakR=0;std::fill_n(out,frames*2,0.f);std::fill_n(clicks.data(),frames,0.f);
    for(int i=0;i<(int)p.tracks.size();i++){p.tracks[i].dsp->noteCount=0;if((playing&&p.tracks[i].scheduled)||!p.tracks[i].plugins.empty()||p.tracks[i].monitor||p.tracks[i].pluginSourceTrack>=0)activate(p,i);}
    for(auto&t:p.tracks)if(t.monitor){const float*l=t.inputPair==0?inputL:extraInputs?extraInputs[(t.inputPair-1)*2]:nullptr;const float*r=t.inputPair==0?inputR:extraInputs?extraInputs[(t.inputPair-1)*2+1]:nullptr;if(deviceInputs){l=t.asioInputPair<deviceInputCount?deviceInputs[t.asioInputPair]:nullptr;r=t.asioInputPair+1<deviceInputCount?deviceInputs[t.asioInputPair+1]:l;}auto channels=inputChannels(t.inputMode,l,r);if(channels.first&&channels.second)for(int i=0;i<frames;i++){t.dsp->sourceL[i]+=channels.first[i];t.dsp->sourceR[i]+=channels.second[i];}}
    auto&master=*p.master.dsp;master.noteCount=0;for(auto*buffer:{&master.left,&master.right,&master.sideL,&master.sideR})std::fill_n(buffer->data(),frames,0.f);
    auto allOff=[&](int offset,bool includeLive=true){int previousCount=voiceCount,remaining=0;for(int i=0;i<previousCount;i++)if(voices[i].active){auto&v=voices[i];if(!includeLive&&v.id<0){voices[remaining++]=v;continue;}event(p,{0,v.track,v.pitch,v.id,0,false,0,0,0,0,1,0,0,0,v.channel},offset);v.active=false;}voiceCount=remaining;if(midiOut&&includeLive)for(int c=0;c<16;c++)midiOutShortMsg(midiOut,0xB0|c|(123<<8));};
    bool contentChanged=p.contentSignature!=lastContent;if(contentChanged){lastContent=p.contentSignature;chaseRequested=true;}
    if(lastPlan!=&p&&!resetVoices)for(int i=0;i<voiceCount;i++)if(voices[i].active&&voices[i].layer){
        auto&v=voices[i];bool present=false;
        if(v.track<(int)p.tracks.size())for(auto&z:p.tracks[v.track].zones)if(z.sample.get()==v.audio){present=true;break;}
        if(!present)v.active=false;
    }
    if(contentChanged&&!resetVoices&&!(!playing&&wasPlaying)){for(int i=0;i<voiceCount;i++){auto&v=voices[i];if(!v.active||v.id<0)continue;bool exists=v.track<(int)p.tracks.size()&&v.id>0&&v.id<=(int)p.tracks[v.track].eventSignatures.size()&&p.tracks[v.track].eventSignatures[v.id-1]==v.signature;if(!exists){event(p,{0,v.track,v.pitch,v.id,0,false,0,0,0,0,1,0,0,0,v.channel},0);v.active=false;}}}
    if(resetVoices||(!playing&&wasPlaying)){heldCount=0;arps.fill(LiveArp{});for(auto&rr:roundRobin)rr.fill(0);for(int track=0;track<(int)p.tracks.size();track++){sustain[track].fill(false);bend[track].fill(1);for(auto&plug:p.tracks[track].plugins)if(plug->acceptsNotes())for(int ch=0;ch<16;ch++){plug->midiMessage((0xb0|ch)|(64<<8));plug->midiMessage((0xb0|ch)|(123<<8));plug->midiMessage((0xe0|ch)|(64<<16));}}allOff(0);resetVoices=false;for(auto&t:p.tracks){if(t.sourceDelay)t.sourceDelay->clear();for(auto&e:t.edges)e.delay->clear();}}
    if(!wasPlaying&&playing){finished=false;chaseRequested=true;}
    if(lastPlan!=&p||(!wasPlaying&&playing)||contentChanged){double beat=p.clock.beat(position/rate);eventIndex=std::lower_bound(p.events.begin(),p.events.end(),beat,[](const Event&e,double b){return e.beat<b;})-p.events.begin();lastPlan=&p;
        for(int i=0;i<voiceCount;i++)if(voices[i].track>=(int)p.tracks.size()||!p.tracks[voices[i].track].audible){auto&v=voices[i];event(p,{0,v.track,v.pitch,v.id,0,false,0,0,0,0,1,0,0,0,v.channel},0);v.active=false;}}

    for(int i=0;i<voiceCount;i++)activate(p,voices[i].track);
    for(int i=0;i<pendingCount;i++){auto&m=pendingMidi[i];if(m.track<0||m.track>=(int)p.tracks.size())continue;int status=m.message&0xf0,pitch=(m.message>>8)&127,velocity=(m.message>>16)&127;
        auto& live=p.tracks[m.track];
        if(live.mpe&&(status==224||status==208||(status==176&&pitch==74))){expression(p,m.track,m.message);continue;}
        if(live.arp&&(status==0x90||status==0x80)){
            int ch=m.message&15,j=0;
            for(;j<heldCount;j++)if(heldKeys[j].track==m.track&&heldKeys[j].channel==ch&&heldKeys[j].note==pitch)break;
            if(j<heldCount)heldKeys[j]=heldKeys[--heldCount];
            if(status==0x90&&velocity>0&&heldCount<int(heldKeys.size())){
                heldKeys[heldCount++]={m.track,pitch,ch,velocity/127.f};
            }
            continue;
        }
        if(status==0x90||status==0x80)event(p,{0,m.track,(int)clamp(pitch+live.transpose,0,127),-1-m.track*2048-int(m.message&15)*128-pitch,(float)clamp(velocity/127.f*live.dynamics,0,1),status==0x90&&velocity>0,0,0,0,0,1,0,0,0,(int)(m.message&15)},0);
        else if(status==0xB0&&(pitch==123||pitch==120)){for(int k=heldCount;k-->0;)if(heldKeys[k].track==m.track)heldKeys[k]=heldKeys[--heldCount];releaseArp(p,m.track,0);for(int j=0;j<voiceCount;j++)if(voices[j].active&&voices[j].track==m.track){auto&v=voices[j];event(p,{0,v.track,v.pitch,v.id,0,false,0,0,0,0,1,0,0,0,v.channel},0);v.active=false;}}
        else if(midiOut&&p.tracks[m.track].external)midiOutShortMsg(midiOut,(m.message&~15)|(p.tracks[m.track].midiChannel-1));
        if(status==0xb0&&pitch==64){int channel=m.message&15;bool held=velocity>=64;sustain[m.track][channel]=held;if(!held)for(int j=0;j<voiceCount;j++){auto&v=voices[j];if(v.active&&v.instrumentNote&&v.track==m.track&&v.channel==channel&&v.sustainPending){v.sustainPending=false;v.releasing=true;}}}
        if(status==0xe0){int channel=m.message&15;double factor=std::pow(2.,(((pitch+(velocity<<7))-8192)/8192.)*2/12.),previous=bend[m.track][channel];bend[m.track][channel]=factor;for(int j=0;j<voiceCount;j++){auto&v=voices[j];if(v.active&&v.instrumentNote&&v.track==m.track&&v.channel==channel)v.step*=factor/previous;}}
        if(status!=0x90&&status!=0x80)for(auto&plug:p.tracks[m.track].plugins)if(plug->acceptsNotes())plug->midiMessage(m.message);}pendingCount=0;
    double startBeat=p.loop&&prerollBeats<=1e-9&&position>=p.clock.seconds(p.loopEnd)*rate?p.loopStart:p.clock.beat(position/rate),bpm=p.clock.bpmAt(startBeat),step=bpm/(60.*rate),songFrames=p.clock.seconds(p.length)*rate;
    if(!playing){clickBeat=-1;clickAge=1;}
    if(heldCount)for(int k=heldCount;k-->0;){
        int i=heldKeys[k].track;
        if(i>=(int)p.tracks.size()||!p.tracks[i].arp||!p.tracks[i].audible)heldKeys[k]=heldKeys[--heldCount];
    }
    arpCount=0;for(int k=0;k<heldCount;k++){int i=heldKeys[k].track;if(std::find(arpTracks.begin(),arpTracks.begin()+arpCount,i)==arpTracks.begin()+arpCount)arpTracks[arpCount++]=i;}
    for(int i=0;i<TrackCount;i++)if(arps[i].mode){
        bool held=false;for(int j=0;j<heldCount;j++)if(heldKeys[j].track==i){held=true;break;}
        if(!held){releaseArp(p,i,0);arps[i]={};}
    }
    for(int sample=0;sample<frames&&(playing||voiceCount>0||heldCount);sample++){
        if(heldCount)playArps(p,sample,step);
        bool counting=playing&&prerollBeats>1e-9;double clickPosition=counting?prerollTotal-prerollBeats:p.clock.beat(position/rate);clicks[sample]=0;
        if(playing&&(metronome||counting)){auto meter=p.clock.meterAt(counting?startBeat:clickPosition);double pulseLength=4./meter.denominator;int pulseIndex=(int)std::floor((clickPosition-(counting?0:meter.beat))/pulseLength+1e-9),pulse=pulseIndex+(counting?100000:0);if(pulse!=clickBeat){clickBeat=pulse;clickAge=0;clickAccent=counting?pulseIndex%meter.numerator==0:p.clock.musical(clickPosition).beat==1;clickNoise=0x762439u+(uint32_t)pulse;}if(clickAge<.075)clicks[sample]=metronomeSample(metronomeSound,clickAge,clickAccent,clickNoise);clickAge+=1/rate;}else{clickBeat=-1;clickAge=1;}
        if(playing&&!counting&&position>=(p.loop?p.clock.seconds(p.loopEnd)*rate:songFrames)){allOff(sample);if(p.loop){position=p.clock.seconds(p.loopStart)*rate+std::fmod(position-p.clock.seconds(p.loopEnd)*rate,p.clock.duration(p.loopStart,p.loopEnd)*rate);double loopBeat=p.clock.beat(position/rate);eventIndex=std::lower_bound(p.events.begin(),p.events.end(),loopBeat,[](const Event&e,double b){return e.beat<b;})-p.events.begin();chaseRequested=true;}else{playing=false;finished=true;}}
        if(playing&&!counting&&chaseRequested){double beat=p.clock.beat(position/rate);auto start=std::lower_bound(p.events.begin(),p.events.end(),beat-p.maxDuration,[](const Event&e,double b){return e.beat<b;});for(auto i=start;i!=p.events.end()&&i->beat<beat-1e-9;i++)if(i->on&&i->duration>0&&p.clock.seconds(i->beat)+i->duration>position/rate+1e-9){bool alreadyPlaying=false;for(int v=0;v<voiceCount;v++)if(voices[v].active&&voices[v].track==i->track&&voices[v].id==i->id&&voices[v].signature==i->signature){alreadyPlaying=true;break;}if(alreadyPlaying)continue;Event held=*i;held.elapsed=position/rate-p.clock.seconds(held.beat);event(p,held,sample);}chaseRequested=false;}
        double beat=p.clock.beat(position/rate);if(playing&&!counting)while(eventIndex<p.events.size()&&p.events[eventIndex].beat<=beat+1e-9)event(p,p.events[eventIndex++],sample);
        for(int i=0;i<voiceCount;){auto&voice=voices[i];if(!voice.active){voice=voices[--voiceCount];continue;}auto&track=p.tracks[voice.track];float l=0,r=0;
            if(voice.releasing){voice.env*=.992f;if(voice.env<.0001f){voice=voices[--voiceCount];continue;}}else voice.env=std::min(1.f,voice.env+.004f);
            bool instrument=!track.plugins.empty()&&track.plugins[0]->instrument();
            if(voice.audio||(!track.external&&!instrument&&!track.audioInput)){if(voice.audio){size_t index=(size_t)voice.position;if(voice.position<voice.sampleBegin||voice.position+1>=voice.sampleEnd||(voice.duration>0&&voice.audioAge>=voice.duration)){voice=voices[--voiceCount];continue;}float fraction=(float)(voice.position-index);
                    l=voice.audio->left[index]+(voice.audio->left[index+1]-voice.audio->left[index])*fraction;r=voice.audio->right[index]+(voice.audio->right[index+1]-voice.audio->right[index])*fraction;
                    voice.position+=voice.reverse?-voice.step:voice.step;float fade=voice.clipGain;auto curve=[&](double x){x=clamp(x,0,1);return fadeValue(x,voice.fadeShape);};
                    if(voice.fadeIn>0)fade*=curve(voice.audioAge/voice.fadeIn);
                    if(voice.fadeOut>0&&voice.duration>0)fade*=curve((voice.duration-voice.audioAge)/voice.fadeOut);voice.audioAge+=1/rate;l*=voice.gain*3.333333f*voice.env*fade;r*=voice.gain*3.333333f*voice.env*fade;
                }else if(track.sound>=0){int index=((int)(voice.phase*2048))&2047;float value=waves[track.sound==1?1:track.sound==5?0:2][index];if(track.sound>=2&&track.sound<=4){voice.noise^=voice.noise<<13;voice.noise^=voice.noise>>17;voice.noise^=voice.noise<<5;float noise=(int32_t)voice.noise/2147483648.f;
                        if(track.sound==2){value=waves[0][index];voice.step=(42+100*std::exp(-voice.position/rate*35))/rate;voice.gain*=.99935f;}else{value=noise*(track.sound==4?.45f:.8f)+(track.sound==3?waves[0][index]*.2f:0);voice.gain*=track.sound==4?.9975f:.9992f;}voice.position++;if(voice.gain<.0001f)voice.active=false;}
                    voice.phase+=voice.step;if(voice.phase>=1)voice.phase-=std::floor(voice.phase);l=r=value*voice.gain*voice.env;}}
            if(track.mpe&&voice.instrumentNote){
                voice.filterL+=(l-voice.filterL)*voice.brightness;voice.filterR+=(r-voice.filterR)*voice.brightness;
                l=voice.filterL*voice.pressure;r=voice.filterR*voice.pressure;
            }
            track.dsp->sourceL[sample]+=l*voice.noteL;track.dsp->sourceR[sample]+=r*voice.noteR;i++;
        }if(counting)prerollBeats=std::max(0.,prerollBeats-step);else if(playing)position++;
    }
    auto processPlugins=[&](const RenderTrack&track){auto&d=*track.dsp;if(track.channelEqEnabled&&track.channelEq)track.channelEq->process(d.left.data(),d.right.data(),frames,startBeat,bpm,blockPlaying,nullptr,0,d.sideL.data(),d.sideR.data(),nullptr,p.loop?p.loopEnd:0,p.loopStart);if(track.mono)for(int sample=0;sample<frames;sample++)d.left[sample]=d.right[sample]=(d.left[sample]+d.right[sample])*.5f;for(size_t slot=0;slot<track.plugins.size();slot++)if(slot>=track.bypass.size()||!track.bypass[slot])track.plugins[slot]->process(d.left.data(),d.right.data(),frames,d.notes.data(),d.noteCount,startBeat,bpm,blockPlaying,nullptr,0,d.sideL.data(),d.sideR.data(),&track.pluginEnvelopes[slot],p.loop?p.loopEnd:0,p.loopStart,p.clock.seconds(startBeat));};
    auto fader=[&](const RenderTrack&track,int sample,bool isMaster){if(!track.audible)return std::pair<float,float>{0,0};if(!track.volumeAutomation&&!track.panAutomation)return std::pair<float,float>{track.gainL,track.gainR};double beat=blockPlaying?p.clock.beat(p.clock.seconds(startBeat)+sample/rate):startBeat;if(p.loop&&beat>=p.loopEnd)beat=p.loopStart+std::fmod(beat-p.loopEnd,p.loopEnd-p.loopStart);float automation=track.volumeAutomation?automationAt(track.volumeEnvelope,beat):1;
        if(!track.panAutomation)return std::pair<float,float>{track.gainL*automation,track.gainR*automation};
        float pan=automationAt(track.panEnvelope,beat)*2-1;float volume=track.volume*automation;float center=isMaster?1.41421356237f:1;
        return std::pair<float,float>{volume*center*(float)cos((pan+1)*.7853981633974483),volume*center*(float)sin((pan+1)*.7853981633974483)};};
    auto processTrack=[&](int i){if(!active[i])return;auto&track=p.tracks[i];auto&d=*track.dsp;
        if(track.pluginSourceTrack>=0){auto&source=p.tracks[track.pluginSourceTrack];int slot=track.pluginSourceSlot;if(active[track.pluginSourceTrack]&&slot<int(source.plugins.size())&&(slot>=int(source.bypass.size())||!source.bypass[slot])){std::array<float,MaxBlock>l{},r{};if(source.plugins[slot]->copyAudioOutput(track.pluginSourceBus,l.data(),r.data(),frames,track.pluginSourceChannel))for(int n=0;n<frames;n++){d.left[n]+=l[n];d.right[n]+=r[n];}}}
        for(int sample=0;sample<frames;sample++){float l=d.sourceL[sample],r=d.sourceR[sample];track.sourceDelay->process(l,r);d.left[sample]+=l;d.right[sample]+=r;}
        processPlugins(track);
        for(int sample=0;sample<frames;sample++){auto gain=fader(track,sample,false);float l=d.left[sample]*gain.first,r=d.right[sample]*gain.second;d.postL[sample]=std::isfinite(l)?l:0;d.postR[sample]=std::isfinite(r)?r:0;peaksL[i]=std::max(peaksL[i],std::abs(d.postL[sample]));peaksR[i]=std::max(peaksR[i],std::abs(d.postR[sample]));peaks[i]=std::max(peaksL[i],peaksR[i]);}
    };
    for(auto&level:p.levels){std::array<int,TrackCount>ready{};int readyCount=0;for(int i:level)if(active[i])ready[readyCount++]=i;auto job=[&](int index){processTrack(ready[index]);};if(p.parallelSafe&&readyCount>1)dspWorkers.run(readyCount,&job,[](void*fn,int n){(*static_cast<decltype(job)*>(fn))(n);},frames);else for(int n=0;n<readyCount;n++)processTrack(ready[n]);
      for(int i:level){if(!active[i])continue;auto&track=p.tracks[i];auto&d=*track.dsp;for(auto&edge:track.edges){if(edge.target!=MasterChannel)activate(p,edge.target);auto&destination=edge.target==MasterChannel?master:*p.tracks[edge.target].dsp;
            for(int sample=0;sample<frames;sample++){float l=(edge.preFader?d.left[sample]:d.postL[sample])*edge.gain,r=(edge.preFader?d.right[sample]:d.postR[sample])*edge.gain;edge.delay->process(l,r);if(edge.sidechain){destination.sideL[sample]+=l;destination.sideR[sample]+=r;}else{destination.left[sample]+=l;destination.right[sample]+=r;}}}
    }
    }
    if(p.tapTrack>=0&&p.tapTrack<(int)p.tracks.size()){auto&d=*p.tracks[p.tapTrack].dsp;for(int n=0;n<frames;n++){float l=p.postFader?d.postL[n]:d.left[n],r=p.postFader?d.postR[n]:d.right[n];out[n*2]=active[p.tapTrack]&&std::isfinite(l)?l:0;out[n*2+1]=active[p.tapTrack]&&std::isfinite(r)?r:0;}wasPlaying=playing;return;}
    processPlugins(p.master);for(int sample=0;sample<frames;sample++){auto gain=fader(p.master,sample,true);float l=master.left[sample]*gain.first+clicks[sample],r=master.right[sample]*gain.second+clicks[sample];if(!std::isfinite(l))l=0;if(!std::isfinite(r))r=0;masterPeakL=std::max(masterPeakL,std::abs(l));masterPeakR=std::max(masterPeakR,std::abs(r));masterPeak=std::max(masterPeakL,masterPeakR);out[sample*2]=p.headroom?l:(float)clamp(l,-1,1);out[sample*2+1]=p.headroom?r:(float)clamp(r,-1,1);}wasPlaying=playing;
}
void Renderer::render(const RenderPlan&p,float*out,int frames,bool playing,const float*l,const float*r,const float*const*extra,const float*const*device,int inputCount){
    frames=std::max(0,std::min(frames,MaxBlock));std::array<float,TrackCount>blockPeaks{},blockPeaksL{},blockPeaksR{};float peak=0,peakL=0,peakR=0;for(int offset=0;offset<frames;){double b=p.clock.beat(position/rate),boundary=p.clock.nextChange(b);boundary=std::min(boundary,p.loop?p.loopEnd:p.length);double until=prerollBeats>1e-9?prerollBeats*60/p.clock.bpmAt(b)*rate:p.clock.seconds(boundary)*rate-position;int n=frames-offset;if(playing&&p.clock.rampAt(b))n=std::min(n,64);if(playing&&p.loop&&prerollBeats<=1e-9&&position>=p.clock.seconds(p.loopEnd)*rate)n=1;if(playing&&until>1e-6&&std::isfinite(until))n=std::min(n,std::max(1,(int)std::min<double>(MaxBlock,std::ceil(until-1e-7))));std::array<const float*,6>extras{};std::array<const float*,64>inputs{};if(extra)for(int i=0;i<6;i++)extras[i]=extra[i]?extra[i]+offset:nullptr;if(device)for(int i=0;i<std::min(64,inputCount);i++)inputs[i]=device[i]?device[i]+offset:nullptr;
        renderSlice(p,out+offset*2,n,playing,l?l+offset:nullptr,r?r+offset:nullptr,extra?extras.data():nullptr,device?inputs.data():nullptr,inputCount);for(size_t i=0;i<p.tracks.size();i++){blockPeaks[i]=std::max(blockPeaks[i],peaks[i]);blockPeaksL[i]=std::max(blockPeaksL[i],peaksL[i]);blockPeaksR[i]=std::max(blockPeaksR[i],peaksR[i]);}peak=std::max(peak,masterPeak);peakL=std::max(peakL,masterPeakL);peakR=std::max(peakR,masterPeakR);if(finished)playing=false;offset+=n;}peaks=blockPeaks;peaksL=blockPeaksL;peaksR=blockPeaksR;masterPeak=peak;masterPeakL=peakL;masterPeakR=peakR;
}
#ifdef _WIN32
std::vector<AudioPort> audioPorts(bool input){
    std::vector<AudioPort> out;IMMDeviceEnumerator*enumerator=nullptr;IMMDeviceCollection*collection=nullptr;
    if(SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&enumerator))){
        if(SUCCEEDED(enumerator->EnumAudioEndpoints(input?eCapture:eRender,DEVICE_STATE_ACTIVE,&collection))){UINT count=0;collection->GetCount(&count);
            for(UINT i=0;i<count;i++){IMMDevice*device=nullptr;if(FAILED(collection->Item(i,&device)))continue;LPWSTR id=nullptr;device->GetId(&id);std::wstring name=L"Audio device";
                IPropertyStore*store=nullptr;if(SUCCEEDED(device->OpenPropertyStore(STGM_READ,&store))){PROPVARIANT value;PropVariantInit(&value);if(SUCCEEDED(store->GetValue(PKEY_Device_FriendlyName,&value))&&value.vt==VT_LPWSTR)name=value.pwszVal;PropVariantClear(&value);store->Release();}
                if(id){out.push_back({id,name});CoTaskMemFree(id);}device->Release();}collection->Release();}enumerator->Release();}return out;
}
std::wstring defaultAudioId(bool input){IMMDeviceEnumerator*enumerator=nullptr;IMMDevice*device=nullptr;std::wstring id;if(SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&enumerator))){if(SUCCEEDED(enumerator->GetDefaultAudioEndpoint(input?eCapture:eRender,eConsole,&device))){LPWSTR value=nullptr;if(SUCCEEDED(device->GetId(&value))){id=value;CoTaskMemFree(value);}device->Release();}enumerator->Release();}return id;}
static std::wstring midiUid(UINT id,bool input){ULONG bytes=0;auto message=[&](UINT command,DWORD_PTR first,DWORD_PTR second){return input?midiInMessage((HMIDIIN)(UINT_PTR)id,command,first,second):midiOutMessage((HMIDIOUT)(UINT_PTR)id,command,first,second);};if(message(DRV_QUERYDEVICEINTERFACESIZE,(DWORD_PTR)&bytes,0)==MMSYSERR_NOERROR&&bytes>=2&&bytes<65536){std::vector<wchar_t>name(bytes/2+1);if(message(DRV_QUERYDEVICEINTERFACE,(DWORD_PTR)name.data(),bytes)==MMSYSERR_NOERROR&&name[0])return name.data();}return L"winmm:"+std::to_wstring(id);}
std::vector<MidiPort> midiInputs(){std::vector<MidiPort>out;for(UINT i=0;i<midiInGetNumDevs();i++){MIDIINCAPSW c{};if(!midiInGetDevCapsW(i,&c,sizeof c))out.push_back({i,c.szPname,midiUid(i,true)});}return out;}
std::vector<MidiPort> midiOutputs(){std::vector<MidiPort>out;for(UINT i=0;i<midiOutGetNumDevs();i++){MIDIOUTCAPSW c{};if(!midiOutGetDevCapsW(i,&c,sizeof c))out.push_back({i,c.szPname,midiUid(i,false)});}return out;}
#endif
Engine::Engine(){renderer.configureWorkers(0);stopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);}
Engine::~Engine(){stop();delete previewPlan.exchange(nullptr);auto*p=plan.exchange(nullptr);delete p;for(auto&r:retired)delete r.plan;if(stopEvent)CloseHandle(stopEvent);}
void Engine::publish(std::unique_ptr<RenderPlan>p){if(workerFinished&&worker.joinable())worker.join();auto*old=plan.exchange(p.release(),std::memory_order_seq_cst);if(!worker.joinable()){delete old;for(auto&r:retired)delete r.plan;retired.clear();return;}uint64_t now=epoch.load(std::memory_order_seq_cst);if(old)retired.push_back({old,now});
    for(auto i=retired.begin();i!=retired.end();)if(now>i->epoch+4){delete i->plan;i=retired.erase(i);}else++i;}
void Engine::start(const std::wstring&id){stop();seek=beat.load();deviceId=id;state=0;cpu=cpuPeak=dspBlockMs=0;actualBuffer=callbackFrames=0;processedFrames=callbackCount=0;dspSeconds=0;wasapiResampling=false;dspMeter.reset();for(auto&peak:peaks)peak=0;for(auto&peak:peaksL)peak=0;for(auto&peak:peaksR)peak=0;masterPeak=masterPeakL=masterPeakR=0;ResetEvent(stopEvent);workerFinished=false;worker=std::thread([this]{run();workerFinished=true;});}
void Engine::stop(){playing=false;if(worker.joinable()){SetEvent(stopEvent);worker.join();}for(auto&endpoint:aggregateOutput)endpoint.stop();for(auto&r:retired)delete r.plan;retired.clear();state=0;}
void Engine::measureDsp(int frames,double seconds){double load=dspMeter.update(seconds,frames,rate.load());cpu=dspMeter.average;cpuPeak=dspMeter.peak;dspBlockMs=seconds*1000;callbackFrames=frames;processedFrames.fetch_add(frames,std::memory_order_relaxed);callbackCount.fetch_add(1,std::memory_order_relaxed);dspSeconds=dspSeconds.load(std::memory_order_relaxed)+seconds;if(load>100)underruns++;}
void Engine::panic(){seek=-1;countInRequest=0;countInRemaining=0;rewind=true;}
void Engine::recordAudioBlock(const float*l,const float*r,const float*const*extra,int frames,double bpm,const float*const*device,int inputCount){if(!recordInput.load()||!playing.load())return;int skip=(int)clamp(std::ceil((renderer.prerollBeats-1e-9)*60.*renderer.rate/bpm),0,frames);if(skip>=frames)return;
    if(punchLast>punchFirst&&punchFirst>=0){
        int count=frames-skip;
        double at=renderer.position;
        int left=(int)clamp(std::round(punchFirst*renderer.rate-at),0,count);
        int right=(int)clamp(std::round(punchLast*renderer.rate-at),0,count);
        frames=skip+right;skip+=left;if(skip>=frames)return;
    }
    int pair=recordPair.load();if(pair<0||pair>3)return;auto channels=inputChannels(recordInputMode.load(),pair==0?l:extra?extra[(pair-1)*2]:nullptr,pair==0?r:extra?extra[(pair-1)*2+1]:nullptr);if(multiRecorders.empty())playlistRecorder.ingest(channels.first?channels.first+skip:nullptr,channels.second?channels.second+skip:nullptr,frames-skip);else for(auto&take:multiRecorders){const float*left=take->pair==0?l:extra?extra[(take->pair-1)*2]:nullptr,*right=take->pair==0?r:extra?extra[(take->pair-1)*2+1]:nullptr;if(device){left=take->asio<inputCount?device[take->asio]:nullptr;right=take->asio+1<inputCount?device[take->asio+1]:left;}auto c=inputChannels(take->mode,left,right);take->capture->ingest(c.first?c.first+skip:nullptr,c.second?c.second+skip:nullptr,frames-skip);}}
void Engine::renderBlock(const RenderPlan&p,float*out,int frames,const float*l,const float*r,const float*const*device,int inputCount){double request=countInRequest.exchange(0);if(request){renderer.countIn(std::max(0.,request));if(request>0)playing=true;}if(!playing)renderer.countIn(0);renderer.metronome=metronome.load();renderer.metronomeSound=metronomeSound.load();const float*extra[6]{};if(aggregateEnabled)for(int pair=0;pair<3;pair++)if(!aggregateInputIds[pair].empty()){extraCapture[pair].read(aggregateInputBuffer[pair*2].data(),aggregateInputBuffer[pair*2+1].data(),frames);extra[pair*2]=aggregateInputBuffer[pair*2].data();extra[pair*2+1]=aggregateInputBuffer[pair*2+1].data();}if(recall.enabled&&recall.rate()!=(int)renderer.rate)recall.enabled=false;if(recall.enabled){int pair=recall.pair.load(),a=recall.asioPair.load();const float*rl=pair==0?l:extra[(pair-1)*2],*rr=pair==0?r:extra[(pair-1)*2+1];if(device){rl=a<inputCount?device[a]:nullptr;rr=a+1<inputCount?device[a+1]:rl;}auto channels=inputChannels(recall.mode,rl,rr);recall.push(channels.first,channels.second,frames);}recordAudioBlock(l,r,extra,frames,p.clock.bpmAt(p.clock.beat(renderer.position/renderer.rate)),device,inputCount);renderer.render(p,out,frames,playing.load(),l,r,extra,device,inputCount);countInRemaining=renderer.prerollBeats;if(renderer.finished)playing=false;const auto*preview=previewPlan.load(std::memory_order_seq_cst);if(preview&&previewPlaying){previewRenderer.rate=renderer.rate;if(previewRestart.exchange(false))previewRenderer.reset();previewRenderer.render(*preview,previewBuffer.data(),frames,true);for(int i=0;i<frames*2;i++)out[i]=(float)clamp(out[i]+previewBuffer[i],-1,1);if(previewRenderer.finished)previewPlaying=false;}
    if(reference){
        auto&s=*reference;bool enabled=referenceOn&&playing&&!recordInput;
        double seekSeconds=referenceSeek.exchange(-1);
        if(seekSeconds>=0)referenceFrame=seekSeconds*s.rate;
        if(!playing||recordInput)referenceBlend=0;
        if((enabled||referenceBlend>0)&&!s.left.empty()){
            float level=referenceGain;
            double stride=s.rate/renderer.rate,fadeStep=1./(.008*renderer.rate);
            for(int i=0;i<frames;i++){
                if(referenceFrame>=s.left.size())referenceFrame=std::fmod(referenceFrame,double(s.left.size()));
                size_t n=size_t(referenceFrame),q=(n+1)%s.left.size();float f=float(referenceFrame-n);
                referenceBlend=clamp(referenceBlend+(enabled?fadeStep:-fadeStep),0,1);
                auto blendRef=[&](float v,const std::vector<float>&wave){
                    double ref=(wave[n]+(wave[q]-wave[n])*f)*level;
                    return (float)clamp(v+(ref-v)*referenceBlend,-1,1);
                };
                out[2*i]=blendRef(out[2*i],s.left);out[2*i+1]=blendRef(out[2*i+1],s.right);
                referenceFrame+=stride;
            }
            referenceElapsed=referenceFrame/s.rate;
        }
    }
    if(aggregateEnabled)for(int pair=0;pair<3;pair++)if(!aggregateOutputIds[pair].empty()&&aggregateOutput[pair].state==1){int source=aggregateSources[pair];if(source==MasterChannel)aggregateOutput[pair].buffer.push(out,frames);else if(source>=0&&source<(int)p.tracks.size())aggregateOutput[pair].buffer.push(p.tracks[source].dsp->postL.data(),p.tracks[source].dsp->postR.data(),frames);}}
void Engine::audition(std::unique_ptr<RenderPlan>p){
    auto*old=previewPlan.exchange(p.release(),std::memory_order_seq_cst);
    if(!worker.joinable())delete old;
    else {
        // Browsing can run for hours without publishing a new song. Reclaim
        // old plans here too, on the UI thread, with publish()'s grace period.
        const auto now=epoch.load(std::memory_order_seq_cst);
        if(old)retired.push_back({old,now});
        for(auto i=retired.begin();i!=retired.end();){
            if(now>i->epoch+4){delete i->plan;i=retired.erase(i);}
            else ++i;
        }
    }
    previewRestart=true;previewPlaying=true;
}
#ifdef _WIN32
void Engine::run(){
    if(deviceId.rfind(L"asio:",0)==0){runAsio();return;}
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);_mm_setcsr(_mm_getcsr()|0x8040);DWORD index=0;HANDLE task=AvSetMmThreadCharacteristicsW(L"Pro Audio",&index);
    IMMDeviceEnumerator*enumerator=nullptr;IMMDevice*device=nullptr;IAudioClient*client=nullptr;IAudioRenderClient*render=nullptr;WAVEFORMATEX*format=nullptr;HANDLE ready=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    auto cleanup=[&]{if(client)client->Stop();if(render)render->Release();if(client)client->Release();if(device)device->Release();if(enumerator)enumerator->Release();if(format)CoTaskMemFree(format);if(ready)CloseHandle(ready);if(task)AvRevertMmThreadCharacteristics(task);CoUninitialize();};
    HRESULT hr=CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&enumerator);
    if(SUCCEEDED(hr))hr=deviceId.empty()?enumerator->GetDefaultAudioEndpoint(eRender,eConsole,&device):enumerator->GetDevice(deviceId.c_str(),&device);
    if(SUCCEEDED(hr))hr=device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)&client);
    if(SUCCEEDED(hr))hr=client->GetMixFormat(&format);
    if(FAILED(hr)){state=-1;cleanup();return;}
    deviceRate=format->nSamplesPerSec;if(requestedRate.load()>0&&requestedRate.load()!=format->nSamplesPerSec){format->nSamplesPerSec=(DWORD)requestedRate.load();format->nAvgBytesPerSec=format->nSamplesPerSec*format->nBlockAlign;wasapiResampling=true;}
    bool isFloat=format->wFormatTag==WAVE_FORMAT_IEEE_FLOAT;if(format->wFormatTag==WAVE_FORMAT_EXTENSIBLE)isFloat=IsEqualGUID(((WAVEFORMATEXTENSIBLE*)format)->SubFormat,KSDATAFORMAT_SUBTYPE_IEEE_FLOAT);
    int bits=format->wBitsPerSample;if((!isFloat&&bits!=16&&bits!=24&&bits!=32)||(isFloat&&bits!=32)){state=-2;cleanup();return;}
    IAudioClient3*client3=nullptr;bool initialized=false;UINT32 selectedPeriod=0;
    if(SUCCEEDED(client->QueryInterface(__uuidof(IAudioClient3),(void**)&client3))){UINT32 def=0,fund=0,min=0,max=0;if(SUCCEEDED(client3->GetSharedModeEnginePeriod(format,&def,&fund,&min,&max))){UINT32 period=sharedAudioPeriod((unsigned)requestedBuffer.load(),def,fund,min,max);selectedPeriod=period;
            initialized=SUCCEEDED(client3->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK,period,format,nullptr));}client3->Release();}
    if(!initialized){REFERENCE_TIME duration=requestedBuffer.load()>0?(REFERENCE_TIME)std::ceil(requestedBuffer.load()*10000000./format->nSamplesPerSec):0;DWORD flags=AUDCLNT_STREAMFLAGS_EVENTCALLBACK;if(wasapiResampling)flags|=AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;hr=client->Initialize(AUDCLNT_SHAREMODE_SHARED,flags,duration,0,format,nullptr);}else hr=S_OK;
    UINT32 bufferFrames=0;if(SUCCEEDED(hr))hr=client->GetBufferSize(&bufferFrames);if(SUCCEEDED(hr))hr=client->SetEventHandle(ready);if(SUCCEEDED(hr))hr=client->GetService(__uuidof(IAudioRenderClient),(void**)&render);
    if(FAILED(hr)){state=-3;cleanup();return;}
    renderer.rate=format->nSamplesPerSec;rate=renderer.rate;actualBuffer=initialized?(int)selectedPeriod:(int)bufferFrames;if(aggregateEnabled)for(int i=0;i<3;i++)if(!aggregateOutputIds[i].empty())aggregateOutput[i].start(aggregateOutputIds[i],(int)renderer.rate);latencyMs=bufferFrames*1000./renderer.rate;renderer.reset();
    std::array<float,MaxBlock*2>samples{};std::array<float,MaxBlock>inputL{},inputR{};LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);hr=client->Start();if(FAILED(hr)){state=-3;cleanup();return;}state=1;
    HANDLE waits[]={stopEvent,ready};DWORD waitResult=WAIT_OBJECT_0;while((waitResult=WaitForMultipleObjects(2,waits,FALSE,2000))==WAIT_OBJECT_0+1){
        UINT32 padding=0;hr=client->GetCurrentPadding(&padding);if(FAILED(hr))break;UINT32 available=bufferFrames-padding;if(!available)continue;
        BYTE*buffer=nullptr;hr=render->GetBuffer(available,&buffer);if(FAILED(hr))break;LARGE_INTEGER begin,end;QueryPerformanceCounter(&begin);
        double displayBpm=112;int displayTracks=0;
        for(UINT32 offset=0;offset<available;){int n=std::min((UINT32)MaxBlock,available-offset);epoch.fetch_add(1,std::memory_order_seq_cst);const RenderPlan*p=plan.load(std::memory_order_seq_cst);
            renderer.midiOut=output.load();if(rewind.exchange(false))renderer.reset();MidiCommand m;if(midiPanic.exchange(false)){for(int count=0;count<1024&&midiQueue.pop(m);count++){}renderer.killNotes();}else for(int count=0;count<1024&&midiQueue.pop(m);count++)if(p)renderer.live(*p,m);
            double target=seek.exchange(-1);if(target>=0&&p)renderer.locate(p->clock.seconds(clamp(target,0,p->length))*renderer.rate);
            capture.read(inputL.data(),inputR.data(),n);if(p){displayTracks=(int)p->tracks.size();displayBpm=p->bpm;renderBlock(*p,samples.data(),n,inputL.data(),inputR.data());}else std::fill_n(samples.data(),n*2,0);
            epoch.fetch_add(1,std::memory_order_seq_cst);
            if(isFloat&&format->nChannels==2)memcpy(buffer+offset*format->nBlockAlign,samples.data(),n*2*sizeof(float));else for(int s=0;s<n;s++)for(int c=0;c<format->nChannels;c++){float value=c<2?samples[s*2+c]:0;BYTE*dest=buffer+(offset+s)*format->nBlockAlign+c*(bits/8);
                if(isFloat)memcpy(dest,&value,4);else if(bits==16){int16_t v=(int16_t)(value*32767);memcpy(dest,&v,2);}else{int32_t v=(int32_t)(value*2147483647.);if(bits==24){v>>=8;memcpy(dest,&v,3);}else memcpy(dest,&v,4);}}
            offset+=n;
        }
        if(const auto*shown=plan.load())beat=shown->clock.beat(renderer.position/renderer.rate);for(int t=0;t<displayTracks;t++){peaks[t]=renderer.peaks[t];peaksL[t]=renderer.peaksL[t];peaksR[t]=renderer.peaksR[t];}masterPeak=renderer.masterPeak;masterPeakL=renderer.masterPeakL;masterPeakR=renderer.masterPeakR;
        QueryPerformanceCounter(&end);double elapsed=(end.QuadPart-begin.QuadPart)/double(freq.QuadPart);measureDsp((int)available,elapsed);
        hr=render->ReleaseBuffer(available,0);if(FAILED(hr))break;
    }
    if(FAILED(hr)||waitResult==WAIT_TIMEOUT||waitResult==WAIT_FAILED)state=-4;else state=0;
    renderer.midiOut=output.load();if(renderer.midiOut)for(int c=0;c<16;c++)midiOutShortMsg(renderer.midiOut,0xB0|c|(123<<8));cleanup();
}
void Engine::asioCallback(void*context,const float*inputL,const float*inputR,float*samples,int frames,const float*const*inputs,int inputCount){auto&e=*(Engine*)context;e.epoch.fetch_add(1,std::memory_order_seq_cst);const auto*p=e.plan.load(std::memory_order_seq_cst);e.renderer.midiOut=e.output.load();if(e.rewind.exchange(false))e.renderer.reset();MidiCommand message;if(e.midiPanic.exchange(false)){for(int count=0;count<1024&&e.midiQueue.pop(message);count++){}e.renderer.killNotes();}else for(int count=0;count<1024&&e.midiQueue.pop(message);count++)if(p)e.renderer.live(*p,message);double target=e.seek.exchange(-1);if(target>=0&&p)e.renderer.locate(p->clock.seconds(clamp(target,0,p->length))*e.renderer.rate);e.capture.ingest(inputL,inputR,frames);if(p){e.renderBlock(*p,samples,frames,inputL,inputR,inputs,inputCount);e.beat=p->clock.beat(e.renderer.position/e.renderer.rate);}else std::fill_n(samples,frames*2,0.f);e.epoch.fetch_add(1,std::memory_order_seq_cst);for(int i=0;p&&i<(int)p->tracks.size();i++){e.peaks[i]=e.renderer.peaks[i];e.peaksL[i]=e.renderer.peaksL[i];e.peaksR[i]=e.renderer.peaksR[i];}e.masterPeak=e.renderer.masterPeak;e.masterPeakL=e.renderer.masterPeakL;e.masterPeakR=e.renderer.masterPeakR;}
void Engine::runAsio(){CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);_mm_setcsr(_mm_getcsr()|0x8040);try{uint64_t mask=0;if(auto*p=plan.load())for(auto&t:p->tracks)if(t.monitor||t.armed)mask|=inputChannelMask(t.asioInputPair,t.inputMode);if(recall.enabled)mask|=inputChannelMask(recall.asioPair,recall.mode);AsioStream stream;stream.open(deviceId.substr(5),requestedRate.load(),requestedBuffer.load(),asioInput.load(),asioOutput.load(),hostWindow.load(),asioCallback,this,[](void*context,int frames,double seconds){((Engine*)context)->measureDsp(frames,seconds);},mask);renderer.rate=stream.rate();rate=deviceRate=renderer.rate;actualBuffer=stream.frames();latencyMs=stream.outputLatency()*1000./renderer.rate;inputLatencyMs=stream.inputLatency()*1000./renderer.rate;asioInputs=stream.inputs();asioOutputs=stream.outputs();renderer.reset();stream.start();state=1;HANDLE waits[]={stopEvent};while(true){DWORD result=MsgWaitForMultipleObjects(1,waits,FALSE,100,QS_ALLINPUT);if(result==WAIT_OBJECT_0)break;if(stream.restartNeeded()){requestedRate=0;requestedBuffer=0;asioConfigurationChanged=true;state=-4;break;}if(requestAsioPanel.exchange(false))stream.panel();if(result==WAIT_OBJECT_0+1){MSG message;while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}}}if(state==1)state=0;}catch(const std::exception&e){audioError=wide(e.what());state=-6;}CoUninitialize();}
#endif
}

