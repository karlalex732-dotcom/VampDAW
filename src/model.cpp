#include "editing.hpp"
#ifdef __APPLE__
#include "macos/compat/windows.h"
#include <cerrno>
#include <stdio.h>
#endif
#include "project_reader.hpp"
#include "project_media.hpp"
#include "native_fx_identity.hpp"
#include "sample_edit.hpp"
#include <cstring>
#include <map>
#include <stdexcept>

namespace pluto {
static thread_local std::map<fs::path,std::shared_ptr<Sample>>*projectSamples=nullptr;
std::shared_ptr<Sample> readWav(const fs::path& path) {if(projectSamples){auto i=projectSamples->find(path.lexically_normal());if(i!=projectSamples->end())return i->second;}
    std::ifstream f(path,std::ios::binary); if(!f)throw std::runtime_error("Cannot open WAV: "+utf8(path.wstring()));
    char header[12];f.read(header,12);
    if(!f||memcmp(header,"RIFF",4)||memcmp(header+8,"WAVE",4))throw std::runtime_error("Expected a RIFF WAV file");
    uint16_t format=0,channels=0,bits=0,align=0;uint32_t rate=0;std::vector<char> data;
    while(f){char id[4];uint32_t size=0;f.read(id,4);f.read((char*)&size,4);if(!f)break;
        if(size>512u*1024*1024)throw std::runtime_error("WAV chunk exceeds 512 MB limit");
        if(!memcmp(id,"fmt ",4)) {if(size<16)throw std::runtime_error("Invalid WAV format");std::vector<char>b(size);f.read(b.data(),size);
            memcpy(&format,b.data(),2);memcpy(&channels,b.data()+2,2);memcpy(&rate,b.data()+4,4);memcpy(&align,b.data()+12,2);memcpy(&bits,b.data()+14,2);
            if(format==0xfffe&&size>=40)memcpy(&format,b.data()+24,2);
        }else if(!memcmp(id,"data",4)){data.resize(size);f.read(data.data(),size);}else f.seekg(size,std::ios::cur);
        if(size&1)f.seekg(1,std::ios::cur);
    }
    if(channels<1||channels>2||rate<8000||rate>384000||!align||data.empty()||!((format==1&&(bits==16||bits==24||bits==32))||(format==3&&bits==32)))
        throw std::runtime_error("Supported WAV: mono/stereo PCM 16/24/32 bit or float32, 8–384 kHz");
    if(align!=channels*(bits/8)||data.size()%align)throw std::runtime_error("Malformed WAV alignment");
    auto sample=std::make_shared<Sample>();sample->rate=rate;sample->path=path;
    size_t frames=data.size()/align;sample->left.resize(frames);sample->right.resize(frames);
    auto value=[&](const char*b){float v=0;if(format==3)memcpy(&v,b,4);else if(bits==16){int16_t n;memcpy(&n,b,2);v=n/32768.f;}
        else if(bits==24){int32_t n=(unsigned char)b[0]|((unsigned char)b[1]<<8)|((int32_t)(int8_t)b[2]<<16);v=n/8388608.f;}
        else{int32_t n;memcpy(&n,b,4);v=n/2147483648.f;}return std::isfinite(v)?(float)clamp(v,-8,8):0.f;};
    for(size_t i=0;i<frames;i++){sample->left[i]=value(data.data()+i*align);sample->right[i]=channels==2?value(data.data()+i*align+bits/8):sample->left[i];}
    if(projectSamples)(*projectSamples)[path.lexically_normal()]=sample;return sample;
}
static std::shared_ptr<Sample>readProjectAudio(const fs::path&file,const fs::path&source){
    fs::path path=resolveProjectMediaPath(file,source);
    if(projectSamples&&!path.empty()){auto i=projectSamples->find(path);if(i!=projectSamples->end())return i->second;}
    try{if(path.empty())throw std::runtime_error("The previous version saved an empty audio path");return readAudio(path);}catch(const std::runtime_error&e){auto missing=std::make_shared<Sample>();missing->path=path;missing->missing=true;missing->loadError=e.what();if(projectSamples&&!path.empty())(*projectSamples)[path]=missing;return missing;}
}
static Json notesJson(const std::vector<Note>&notes){Json a=Json::array();for(auto&n:notes){
    a.push_back({n.beat,n.length,n.pitch,n.velocity,n.pan,n.fine,n.channel,n.muted});
    if(n.articulation>=0||n.fixedPitch||!n.expression.empty()){
        auto& row=a.back();row.push_back(n.articulation);row.push_back(n.fixedPitch);row.push_back(Json::array());
        for(auto&pt:n.expression)row.back().push_back({pt.beat,pt.message});
    }
}return a;}
static std::vector<Note>readNotes(const Json&a,double length){std::vector<Note>notes;if(!a.is_array()||a.size()>100000)throw std::runtime_error("Invalid note list");for(auto&n:a)if(n.is_array()&&n.size()>=4){Note note{clamp(n[0].get<double>(),0,length),clamp(n[1].get<double>(),.00001,256),(int)clamp(n[2].get<int>(),0,127),(float)clamp(n[3].get<double>(),0,1)};if(n.size()>4)note.pan=(float)clamp(n[4].get<double>(),-1,1);if(n.size()>5)note.fine=(float)clamp(n[5].get<double>(),-200,200);if(n.size()>6)note.channel=(int)clamp(n[6].get<int>(),0,15);if(n.size()>7)note.muted=n[7].get<bool>();if(n.size()>8)note.articulation=(int)clamp(n[8].get<int>(),-1,127);
    if(n.size()>9)note.fixedPitch=n[9].get<bool>();
    if(n.size()>10){
        if(!n[10].is_array()||n[10].size()>4096)throw std::runtime_error("Invalid note expression");
        for(auto&pt:n[10]){
            uint32_t m=pt.at(1).get<uint32_t>()&0x7f7fff;
            if((m&0xf0)==0xe0||(m&0xf0)==0xd0||(m&0xfff0)==0x4ab0)
                note.expression.push_back({clamp(pt.at(0).get<double>(),0,note.length),m});
        }
    }
    notes.push_back(std::move(note));}return notes;}

static Json trackJson(const Track&t,const fs::path&destination){
    Json a={{"bus",t.bus},{"channelMode",t.channelMode},{"fxCollapsed",t.fxCollapsed},{"automationRead",t.automationRead},{"channelEqEnabled",t.channelEqEnabled},{"channelEqState",t.channelEqState},{"playlistHeight",t.playlistHeight},{"name",t.name},{"color",t.color},{"sound",t.sound},{"volume",t.volume},{"pan",t.pan},{"mute",t.mute},{"solo",t.solo},{"external",t.external},{"midiChannel",t.midiChannel},{"patternLength",t.patternLength},
        {"folder",t.folder},{"automationEnabled",t.automationEnabled},{"automationTarget",t.automationTarget},{"automationSlot",t.automationSlot},{"automationParam",t.automationParam},{"automationName",t.automationName},
        {"pluginSourceTrack",t.pluginSourceTrack},{"pluginSourceSlot",t.pluginSourceSlot},{"pluginSourceBus",t.pluginSourceBus},{"pluginSourceChannel",t.pluginSourceChannel},{"plugins",t.pluginPaths},{"pluginStates",t.pluginStates},{"pluginBypass",t.pluginBypass},{"activePattern",t.activePattern},{"patternName",t.patternName},{"output",t.output},{"monitor",t.monitor},{"armed",t.armed},{"inputPair",t.inputPair},{"audioInput",t.audioInput},{"inputMode",t.inputMode},{"asioInputPair",t.asioInputPair},{"inputDevice",t.inputDevice},{"notes",notesJson(t.notes)},{"sampler",t.sampler},{"chromatic",t.chromatic},{"oneShot",t.oneShot},{"rootNote",t.rootNote},{"sampleBpm",t.sampleBpm},{"sampleKey",t.sampleKey}};
    a["vca"]=t.vca;a["transpose"]=t.transpose;a["arp"]=t.arp;a["dynamics"]=t.dynamics;
    a["arpOrder"]=t.arpOrder;a["arpGate"]=t.arpGate;a["chordRoot"]=t.chordRoot;a["followChords"]=t.followChords;a["mpe"]=t.mpe;a["articulations"]=t.articulations;
    a["scenes"]=t.scenes;a["isolated"]=t.isolated;
    for(auto&z:t.zones)if(z.sample)a["zones"].push_back({z.root,z.low,z.high,projectMediaPath(z.sample->path,destination),z.first,z.last,z.gain});
    for(auto&state:a["pluginStates"])compactPluginState(state);
    if(t.frozen&&t.freezeAudio){a["freeze"]={{"audio",projectMediaPath(t.freezeAudio->path,destination)},{"bpm",t.freezeBpm}};}
    a["slices"]=Json::array();for(auto&slice:t.slices)a["slices"].push_back({slice.start,slice.end,slice.semitones,slice.gain,slice.reverse});
    a["patterns"]=Json::array();for(auto&p:t.patterns)a["patterns"].push_back({{"name",p.name},{"length",p.length},{"notes",notesJson(p.notes)}});
    a["clips"]=Json::array();for(auto&c:t.clips){std::string path;if(c.audio){path=projectMediaPath(c.audio->path,destination);}a["clips"].push_back({c.beat,c.length,c.pattern,c.offset,c.gain,c.fadeIn,c.fadeOut,c.patternOffset,c.name,c.color,c.muted,path,c.warp,c.warpBpm,Json::array(),"",c.warpReferenceOffset,c.araId,c.take,c.fadeShape});}
    for(size_t i=0;i<t.clips.size();i++){for(auto&w:t.clips[i].warpPoints)a["clips"][i][14].push_back({w.beat,w.second});if(auto ref=t.clips[i].warpReference){a["clips"][i][15]=projectMediaPath(ref->path,destination);}}
    a["automation"]=Json::array();for(auto&v:t.automation)a["automation"].push_back({v.beat,v.value});
    a["automationLanes"]=Json::array();for(auto&lane:t.automationLanes){Json points=Json::array();for(auto&point:lane.points)points.push_back({point.beat,point.value});a["automationLanes"].push_back({{"target",lane.target},{"slot",lane.slot},{"parameter",lane.parameter},{"name",lane.name},{"enabled",lane.enabled},{"points",points}});}
    a["sends"]=Json::array();for(auto&s:t.sends)a["sends"].push_back({{"target",s.target},{"gain",s.gain},{"sidechain",s.sidechain},{"preFader",s.preFader}});
    if(t.sample){a["sample"]=projectMediaPath(t.sample->path,destination);}return a;
}
static Track readTrack(const Json&a,const fs::path&source,int bars){
    if(!a.is_object())throw std::runtime_error("Invalid project track data");
    if(a.contains("clips")){if(!a["clips"].is_array())throw std::runtime_error("Invalid project clip data");for(auto&c:a["clips"])if(!c.is_array())throw std::runtime_error("Invalid project clip data");}
    if(a.contains("automation")){if(!a["automation"].is_array())throw std::runtime_error("Invalid project automation data");for(auto&v:a["automation"])if(!v.is_array())throw std::runtime_error("Invalid project automation data");}
    Track t;t.bus=a.value("bus",false);t.channelMode=(int)clamp(a.value("channelMode",0),0,2);t.fxCollapsed=a.value("fxCollapsed",false);t.automationRead=a.value("automationRead",true);t.channelEqEnabled=a.value("channelEqEnabled",false);t.channelEqState=a.value("channelEqState",Json::object());t.playlistHeight=(float)clamp(a.value("playlistHeight",0.),0,600);if(t.playlistHeight>0)t.playlistHeight=std::max(24.f,t.playlistHeight);t.folder=a.value("folder",-1);t.name=a.value("name","Track");t.color=(int)clamp(a.value("color",0),0,0x1ffffff);t.sound=(int)clamp(a.value("sound",0),-1,7);t.volume=(float)clamp(a.value("volume",.65),0,1.5);t.pan=(float)clamp(a.value("pan",0.),-1,1);t.mute=a.value("mute",false);t.solo=a.value("solo",false);
    t.external=a.value("external",false);t.midiChannel=(int)clamp(a.value("midiChannel",1),1,16);t.patternLength=clamp(a.value("patternLength",4.),.25,256);t.automationEnabled=a.value("automationEnabled",false);
    t.automationTarget=(int)clamp(a.value("automationTarget",0),0,2);t.automationSlot=(int)clamp(a.value("automationSlot",-1),-1,2147483646);t.automationParam=a.value("automationParam",uint32_t(0));t.automationName=a.value("automationName","Volume");
    t.vca=(int)clamp(a.value("vca",0),0,8);t.transpose=(int)clamp(a.value("transpose",0),-48,48);
    t.arp=(int)clamp(a.value("arp",0),0,4);t.dynamics=(float)clamp(a.value("dynamics",1.),.01,3);
    t.arpOrder=(int)clamp(a.value("arpOrder",0),0,2);t.arpGate=(float)clamp(a.value("arpGate",.88),.05,1);t.chordRoot=a.value("chordRoot",false);t.mpe=a.value("mpe",false);t.followChords=a.value("followChords",false);
    if(a.contains("articulations"))for(auto&k:a.at("articulations")){
        if(t.articulations.size()>=128)break;
        t.articulations.emplace_back(k.at(0).get<std::string>().substr(0,512),(int)clamp(k.at(1).get<int>(),0,127));
    }
    if(a.contains("isolated")&&a["isolated"].is_array())t.isolated=a["isolated"].get<std::vector<bool>>();
    if(a.contains("zones"))for(auto&z:a.at("zones")){
        if(t.zones.size()>=128)throw std::runtime_error("Too many velocity layers");
        t.zones.push_back({(int)clamp(z.at(0).get<int>(),0,127),(int)clamp(z.at(1).get<int>(),1,127),
            (int)clamp(z.at(2).get<int>(),1,127),readProjectAudio(fs::path(wide(z.at(3).get<std::string>())),source)});
        auto&layer=t.zones.back();if(layer.low>layer.high)std::swap(layer.low,layer.high);
        if(z.size()>5){layer.first=(int)clamp(z[4].get<int>(),0,127);layer.last=(int)clamp(z[5].get<int>(),layer.first,127);}
        if(z.size()>6)layer.gain=(float)clamp(z[6].get<double>(),0,4);
    }
    if(a.contains("notes"))t.notes=readNotes(a["notes"],t.patternLength);
    if(a.contains("patterns")){if(a["patterns"].size()>255)throw std::runtime_error("Maximum 256 patterns per track");for(auto&item:a["patterns"]){Pattern p;p.name=item.value("name","Pattern");p.length=clamp(item.value("length",4.),.25,256);p.notes=readNotes(item.value("notes",Json::array()),p.length);t.patterns.push_back(std::move(p));}}
    if(a.contains("scenes")&&a["scenes"].is_array())for(size_t i=0;i<std::min(t.scenes.size(),a["scenes"].size());i++)t.scenes[i]=(int)clamp(a["scenes"][i].get<int>(),0,t.patterns.size()+1);
    t.activePattern=(int)clamp(a.value("activePattern",0),0,t.patterns.size());t.patternName=a.value("patternName","Pattern 1");
    if(a.contains("clips")){if(a["clips"].size()>10000)throw std::runtime_error("Too many clips");for(auto&c:a["clips"])if(c.size()>=2)t.clips.push_back({clamp(c[0].get<double>(),0,16384.),clamp(c[1].get<double>(),.001,16384.),c.size()>2?(int)clamp(c[2].get<int>(),0,t.patterns.size()):0,c.size()>3?clamp(c[3].get<double>(),0,86400):0,c.size()>4?(float)clamp(c[4].get<double>(),0,4):1,c.size()>5?clamp(c[5].get<double>(),0,86400):0,c.size()>6?clamp(c[6].get<double>(),0,86400):0,c.size()>7?clamp(c[7].get<double>(),0,256):0,c.size()>8?c[8].get<std::string>():"",c.size()>9?(int)clamp(c[9].get<int>(),-1,0x1ffffff):-1,c.size()>10?c[10].get<bool>():false});if(a.contains("clips"))for(size_t i=0,n=0;i<a["clips"].size();i++){auto&c=a["clips"][i];if(c.size()<2)continue;if(c.size()>11&&!c[11].get<std::string>().empty()){t.clips[n].audio=readProjectAudio(fs::path(wide(c[11].get<std::string>())),source);}n++;}}
    if(a.contains("clips")){for(size_t i=0,n=0;i<a["clips"].size();i++){auto&c=a["clips"][i];if(c.size()<2)continue;auto&clip=t.clips[n++];if(c.size()>19)clip.fadeShape=(int)clamp(c[19].get<int>(),-1,2);if(c.size()>18)clip.take=(int)clamp(c[18].get<int>(),0,1000000);if(c.size()>15&&!c[15].get<std::string>().empty()){clip.warpReference=readProjectAudio(fs::path(wide(c[15].get<std::string>())),source);}if(c.size()>16)clip.warpReferenceOffset=c[16].get<double>();if(c.size()>17){clip.araId=c[17].get<std::string>();if(clip.araId.size()>80)throw std::runtime_error("Invalid ARA clip ID");}if(c.size()>12)clip.warp=c[12].get<bool>();if(c.size()>13)clip.warpBpm=clamp(c[13].get<double>(),10,999);if(c.size()>14){auto&points=c[14];if(!points.is_array()||points.size()>256)throw std::runtime_error("Invalid Warp marker list");for(auto&w:points){if(!w.is_array()||w.size()!=2)throw std::runtime_error("Invalid Warp marker");clip.warpPoints.push_back({w[0].get<double>(),w[1].get<double>()});}}}}
    if(a.contains("automation")){if(a["automation"].size()>100000)throw std::runtime_error("Too many automation points");for(auto&v:a["automation"])if(v.size()==2)t.automation.push_back({clamp(v[0].get<double>(),0,16384.),(float)clamp(v[1].get<double>(),0,1)});}
    std::stable_sort(t.automation.begin(),t.automation.end(),[](auto&a,auto&b){return a.beat<b.beat;});
    if(a.contains("automationLanes")){if(a["automationLanes"].size()>63)throw std::runtime_error("Maximum 64 automation lanes per channel");for(auto&item:a["automationLanes"]){AutomationLane lane;lane.target=(int)clamp(item.value("target",0),0,2);lane.slot=(int)clamp(item.value("slot",-1),-1,2147483646);lane.parameter=item.value("parameter",uint32_t(0));lane.name=item.value("name","Volume");lane.enabled=item.value("enabled",true);auto&points=item.at("points");if(!points.is_array()||points.size()>100000)throw std::runtime_error("Invalid automation lane");for(auto&point:points)if(point.size()==2)lane.points.push_back({clamp(point[0].get<double>(),0,16384.),(float)clamp(point[1].get<double>(),0,1)});std::stable_sort(lane.points.begin(),lane.points.end(),[](auto&a,auto&b){return a.beat<b.beat;});t.automationLanes.push_back(std::move(lane));}}
    if(a.contains("sample"))t.sample=readProjectAudio(fs::path(wide(a["sample"].get<std::string>())),source);
    t.sampler=a.value("sampler",false);t.chromatic=a.value("chromatic",false);t.oneShot=a.value("oneShot",true);t.rootNote=(int)clamp(a.value("rootNote",36),0,96);t.sampleBpm=clamp(a.value("sampleBpm",0.),0,400);t.sampleKey=a.value("sampleKey","");
    if(a.contains("slices")){
        if(!a["slices"].is_array()||a["slices"].size()>32)throw std::runtime_error("Maximum 32 sampler pads");
        const double duration=projectSliceLimit(t.sample);
        for(const auto&slice:a["slices"])if(slice.size()==5){
            double start=clamp(slice[0].get<double>(),0,duration);
            double end=clamp(slice[1].get<double>(),start,duration);
            if(t.sample)t.slices.push_back({start,end,(float)clamp(slice[2].get<double>(),-48,48),
                                           (float)clamp(slice[3].get<double>(),0,4),slice[4].get<bool>()});
        }
    }
    t.pluginSourceTrack=a.value("pluginSourceTrack",-1);t.pluginSourceSlot=a.value("pluginSourceSlot",0);t.pluginSourceBus=a.value("pluginSourceBus",0);t.pluginSourceChannel=a.value("pluginSourceChannel",0);
    if(a.contains("plugins"))t.pluginPaths=a["plugins"].get<std::vector<std::string>>();
    if(a.contains("pluginStates"))t.pluginStates=a["pluginStates"].get<std::vector<Json>>();for(auto&path:t.pluginPaths)path=canonicalNativePath(path);
    for(auto&state:t.pluginStates){normalizeNativeState(state);compactPluginState(state);}
    normalizeNativeState(t.channelEqState);
    if(a.contains("pluginBypass"))t.pluginBypass=a["pluginBypass"].get<std::vector<bool>>();t.pluginBypass.resize(t.pluginPaths.size(),false);
    t.output=(int)clamp(a.value("output",MasterChannel),0,MasterChannel);t.monitor=a.value("monitor",false);t.armed=a.value("armed",false);t.inputPair=(int)clamp(a.value("inputPair",0),0,3);t.audioInput=a.value("audioInput",false);t.inputMode=(int)clamp(a.value("inputMode",0),0,2);t.asioInputPair=(int)clamp(a.value("asioInputPair",0),0,254);t.inputDevice=a.value("inputDevice","");
    if(a.contains("freeze")){auto&cache=a["freeze"];auto file=resolveProjectMediaPath(fs::path(wide(cache.value("audio",""))),source);t.freezeBpm=cache.value("bpm",0.);if(std::abs(t.freezeBpm)>1e-6)try{t.freezeAudio=readWav(file);t.frozen=true;}catch(const std::exception&){t.frozen=false;}}
    if(a.contains("sends")){if(a["sends"].size()>TrackCount)throw std::runtime_error("Too many sends");for(auto&s:a["sends"])t.sends.push_back({(int)clamp(s.value("target",MasterChannel),0,MasterChannel),(float)clamp(s.value("gain",.25),0,1.5),s.value("sidechain",false),s.value("preFader",false)});}return t;
}
Json projectJson(const Project&p,const fs::path&destination){bool ara=false;for(auto&t:p.tracks)for(auto&state:t.pluginStates)ara|=state.is_object()&&state.contains("ara");Json j={{"format","Pluto"},{"version",10},{"name",p.name},{"bpm",p.bpm},{"bars",p.bars},{"loop",p.loop},{"rangeEnabled",p.rangeEnabled},{"loopStart",p.loopStart},{"loopEnd",p.loopEnd},{"master",trackJson(p.master,destination)},{"tracks",Json::array()}};
    j["crossfadeShape"]=p.crossfadeShape;j["crossfadeLimit"]=p.crossfadeLimit;j["sceneNames"]=p.sceneNames;j["vcaNames"]=p.vcaNames;j["crossfades"]=p.crossfades;j["vcaDb"]=p.vcaDb;
    for(auto&ch:p.chords)j["chords"].push_back({ch.beat,ch.root,ch.quality});
    j["folders"]=Json::array();for(auto&f:p.folders)j["folders"].push_back({{"id",f.id},{"parent",f.parent},{"name",f.name},{"collapsed",f.collapsed},{"playlistHeight",f.playlistHeight}});j["markers"]=Json::array();for(auto&m:p.markers)j["markers"].push_back({m.beat,m.name,m.color});for(auto&t:p.tracks)j["tracks"].push_back(trackJson(t,destination));
    j["tempoMap"]=Json::array();for(auto&t:p.tempoMap)j["tempoMap"].push_back({t.beat,t.bpm,t.ramp});j["meterMap"]=Json::array();for(auto&m:p.meterMap)j["meterMap"].push_back({m.beat,m.numerator,m.denominator});
    j["grooves"]=Json::array();for(auto&g:p.grooves){Json hits=Json::array();for(auto&h:g.hits)hits.push_back({h.beat,h.offset,h.velocity});j["grooves"].push_back({{"name",g.name},{"length",g.length},{"grid",g.grid},{"hits",hits}});}
    if(p.versions.size()>16)throw std::runtime_error("Maximum 16 project versions");j["versions"]=Json::array();for(auto&v:p.versions)if(v.snapshot){if(!v.snapshot->versions.empty()||v.snapshot->abWorking)throw std::runtime_error("Nested project versions are not supported");j["versions"].push_back({{"name",v.name},{"snapshot",projectJson(*v.snapshot,destination)}});}if(p.abWorking){if(!p.abWorking->versions.empty()||p.abWorking->abWorking)throw std::runtime_error("Nested A/B working snapshots are not supported");j["abWorking"]=projectJson(*p.abWorking,destination);}return j;}
Project projectFromJson(const Json&j,const fs::path&source){
    struct SamplesScope{std::map<fs::path,std::shared_ptr<Sample>>samples;bool owner;SamplesScope():owner(projectSamples==nullptr){if(owner)projectSamples=&samples;}~SamplesScope(){if(owner)projectSamples=nullptr;}}scope;
    int version=j.value("version",0);if((j.value("format","")!="Pluto"&&j.value("format","")!=legacyProjectFormat)||(version<1||version>10))throw std::runtime_error("Unsupported Pluto project version");
    Project p;p.rangeEnabled=j.value("rangeEnabled",true);
    p.crossfades=j.value("crossfades",false);p.crossfadeShape=(int)clamp(j.value("crossfadeShape",1),0,2);p.crossfadeLimit=clamp(j.value("crossfadeLimit",0.),0,30);
    for(auto key:{"sceneNames","vcaNames"})if(j.contains(key)&&j.at(key).is_array())
        for(size_t i=0;i<std::min<size_t>(8,j.at(key).size());i++)if(j.at(key)[i].is_string()){
            auto name=j.at(key)[i].get<std::string>();if(name.size()<=256)(key[0]=='s'?p.sceneNames:p.vcaNames)[i]=name;
        }
    if(j.contains("vcaDb")&&j["vcaDb"].is_array())for(size_t i=0;i<std::min(p.vcaDb.size(),j["vcaDb"].size());i++)
        p.vcaDb[i]=(float)clamp(j["vcaDb"][i].get<double>(),-96,12);
    if(j.contains("chords")){
        for(auto&ch:j["chords"]){
            if(p.chords.size()>=4096)throw std::runtime_error("Too many chord changes");
            p.chords.push_back({clamp(ch.at(0).get<double>(),0,16384),(int)clamp(ch.at(1).get<int>(),0,11),(int)clamp(ch.at(2).get<int>(),0,4)});
        }
        std::stable_sort(p.chords.begin(),p.chords.end(),[](auto&a,auto&b){return a.beat<b.beat;});
    }
    auto readMap=[&](const char*key,int max){if(j.contains(key)&&(!j[key].is_array()||j[key].size()>(size_t)max))throw std::runtime_error("Invalid song data list");};readMap("tempoMap",2048);readMap("meterMap",1024);readMap("grooves",64);readMap("versions",16);
    if(j.contains("tempoMap"))for(auto&t:j["tempoMap"]){if(!t.is_array()||(t.size()!=2&&t.size()!=3))throw std::runtime_error("Invalid tempo point");p.tempoMap.push_back({t[0].get<double>(),t[1].get<double>(),t.size()>2?t[2].get<bool>():false});}
    if(j.contains("meterMap"))for(auto&m:j["meterMap"]){if(!m.is_array()||m.size()!=3)throw std::runtime_error("Invalid meter point");p.meterMap.push_back({m[0].get<double>(),m[1].get<int>(),m[2].get<int>()});}
    if(j.contains("grooves"))for(auto&g:j["grooves"]){Groove groove;groove.name=g.value("name","Groove");groove.length=g.value("length",4.);groove.grid=g.value("grid",.25);if(!std::isfinite(groove.length)||groove.length<.25||groove.length>64||!std::isfinite(groove.grid)||groove.grid<1./32||groove.grid>4)throw std::runtime_error("Invalid groove timing");auto&hits=g.at("hits");if(!hits.is_array()||hits.size()>4096)throw std::runtime_error("Invalid groove hits");for(auto&h:hits){if(!h.is_array()||h.size()!=3)throw std::runtime_error("Invalid groove hit");groove.hits.push_back({clamp(h[0].get<double>(),0,groove.length),clamp(h[1].get<double>(),-groove.grid*.49,groove.grid*.49),(float)clamp(h[2].get<double>(),0,1)});}p.grooves.push_back(std::move(groove));}
    if(j.contains("versions"))for(auto&v:j["versions"]){auto&snapshot=v.at("snapshot");if(snapshot.contains("abWorking")||(snapshot.contains("versions")&&(!snapshot["versions"].is_array()||!snapshot["versions"].empty())))throw std::runtime_error("Nested project versions are not supported");p.versions.push_back({v.value("name","Version"),std::make_shared<Project>(projectFromJson(snapshot,source))});}
    if(j.contains("abWorking")){auto&work=j["abWorking"];if(!work.is_object()||work.contains("abWorking")||(work.contains("versions")&&(!work["versions"].is_array()||!work["versions"].empty())))throw std::runtime_error("Invalid A/B working snapshot");p.abWorking=std::make_shared<Project>(projectFromJson(work,source));}
    p.name=j.value("name","Untitled");p.bpm=clamp(j.value("bpm",112.),MinTempo,MaxTempo);songClock(p);p.bars=(int)clamp(j.value("bars",8),1,4096);p.loop=j.value("loop",true);p.loopStart=clamp(j.value("loopStart",0.),0,p.bars*4.);p.loopEnd=clamp(j.value("loopEnd",0.),0,p.bars*4.);if(p.loopEnd<=p.loopStart)p.loopStart=p.loopEnd=0;if(j.contains("markers")){if(!j["markers"].is_array()||j["markers"].size()>256)throw std::runtime_error("Too many song markers");for(auto&m:j["markers"])if(m.size()==3)p.markers.push_back({clamp(m[0].get<double>(),0,16384.),m[1].get<std::string>(),(int)clamp(m[2].get<int>(),0,4)});}
    auto&tracks=j.at("tracks");if(!tracks.is_array()||tracks.empty()||tracks.size()>TrackCount)throw std::runtime_error("Expected 1–512 tracks");p.tracks.clear();for(auto&a:tracks)p.tracks.push_back(readTrack(a,source,p.bars));
    if(j.contains("master"))p.master=readTrack(j["master"],source,p.bars);else p.master.volume=(float)clamp(j.value("masterVolume",.8),0,1.5);p.master.name="Master";p.master.external=false;
    if(version<=5){auto migrate=[](Track&t){if(t.output==256)t.output=MasterChannel;for(auto&s:t.sends)if(s.target==256)s.target=MasterChannel;};for(auto&t:p.tracks)migrate(t);migrate(p.master);}if(j.contains("folders")){auto&folders=j.at("folders");if(!folders.is_array()||folders.size()>1024)throw std::runtime_error("Invalid folder list");for(auto&f:folders)p.folders.push_back({f.at("id").get<int>(),f.value("parent",-1),f.value("name","Folder"),f.value("collapsed",false),(float)clamp(f.value("playlistHeight",0.),0,600)});}validateTrackFolders(p);for(auto&t:p.tracks){if(t.output!=(int)MasterChannel&&t.output>=(int)p.tracks.size())throw std::runtime_error("Invalid track routing target");for(auto&s:t.sends)if(s.target!=MasterChannel&&s.target>=(int)p.tracks.size())throw std::runtime_error("Invalid send target");}return p;
}
// An existing .tmp can be another instance's save or a previous recovery
// copy. Reserve a new sibling exclusively and only ever clean up our own file.
namespace {
class ProjectOutput {
    fs::path temporary;
    bool keep=false;
#ifdef _WIN32
    HANDLE file=INVALID_HANDLE_VALUE;
    bool closeFile(){
        if(file==INVALID_HANDLE_VALUE)return true;
        HANDLE f=file;file=INVALID_HANDLE_VALUE;
        return CloseHandle(f)!=0;
    }
#else
    int file=-1;
    bool closeFile(){
        if(file<0)return true;
        int fd=file;file=-1;
        return ::close(fd)==0;
    }
#endif
public:
    explicit ProjectOutput(const fs::path&target){
        static std::atomic<unsigned>serial{0};
        for(int attempt=0;attempt<32;attempt++){
            temporary=target.parent_path()/("Pluto-save-"+std::to_string(GetCurrentProcessId())+"-"+
                std::to_string(GetTickCount64())+"-"+std::to_string(serial++)+".tmp");
            if(temporary==target)continue;
#ifdef _WIN32
            file=CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file!=INVALID_HANDLE_VALUE)return;
            if(GetLastError()!=ERROR_FILE_EXISTS)break;
#else
            file=::open(temporary.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0666);
            if(file>=0)return;
            if(errno!=EEXIST)break;
#endif
        }
        throw std::runtime_error("Cannot create a temporary file in the project folder");
    }
    ProjectOutput(const ProjectOutput&)=delete;
    ProjectOutput&operator=(const ProjectOutput&)=delete;
    ~ProjectOutput(){
        closeFile();
        if(!keep)DeleteFileW(temporary.c_str());
    }
    void write(const char*data,size_t bytes){
        while(bytes){
            const auto part=std::min<size_t>(bytes,16*1024*1024);
#ifdef _WIN32
            DWORD n=0;
            if(!WriteFile(file,data,static_cast<DWORD>(part),&n,nullptr)||!n)
                throw std::runtime_error("Cannot write project data. Check free disk space.");
#else
            auto n=::write(file,data,part);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)throw std::runtime_error("Cannot write project data. Check free disk space.");
#endif
            data+=n;bytes-=n;
        }
    }
    void finish(const fs::path&target,bool replaceProject){
        // Errors can be deferred until the kernel flushes or closes the file.
#ifdef _WIN32
        bool flushed=FlushFileBuffers(file)!=0;
#else
        int result;
        do{result=::fsync(file);}while(result<0&&errno==EINTR);
        bool flushed=result==0;
#endif
        bool closed=closeFile();
        if(!flushed||!closed)throw std::runtime_error("Cannot finish writing project data. Check free disk space.");
        if(replaceProject){
            keep=true;
            if(!MoveFileExW(temporary.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
                throw std::runtime_error("Cannot replace project file. Recovery copy: "+utf8(temporary.wstring()));
        }else{
#ifdef _WIN32
            if(!MoveFileExW(temporary.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH))
#else
            if(::renamex_np(temporary.c_str(),target.c_str(),RENAME_EXCL)!=0)
#endif
                throw std::runtime_error("Cannot finish project audio asset");
            keep=true;
        }
    }
};
}
static bool persistMemoryAudio(const Project&p,const fs::path&project){
    static std::atomic<unsigned>serial{0};std::set<Sample*>seen;bool saved=false;
    auto save=[&](const std::shared_ptr<Sample>&s){
        if(!s||s->missing||!s->path.empty()||!seen.insert(s.get()).second)return;
        if(s->left.empty()||s->left.size()!=s->right.size()||s->left.size()>64ull*1024*1024||s->rate<8000||s->rate>384000)
            throw std::runtime_error("Cannot save invalid in-memory audio");
        auto folder=project.parent_path()/L"assets";fs::create_directories(folder);
        auto file=folder/(L"Audio-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(serial++)+L".wav");
        ProjectOutput out(file);
        auto u16=[&](uint16_t v){out.write((char*)&v,2);};
        auto u32=[&](uint32_t v){out.write((char*)&v,4);};
        uint32_t bytes=(uint32_t)(s->left.size()*8);
        out.write("RIFF",4);u32(bytes+36);out.write("WAVEfmt ",8);u32(16);u16(3);u16(2);
        u32(s->rate);u32(s->rate*8);u16(8);u16(32);out.write("data",4);u32(bytes);
        std::array<float,MaxBlock*2>buffer{};
        for(size_t at=0;at<s->left.size();at+=MaxBlock){
            size_t n=std::min<size_t>(MaxBlock,s->left.size()-at);
            for(size_t i=0;i<n;i++){buffer[i*2]=s->left[at+i];buffer[i*2+1]=s->right[at+i];}
            out.write((char*)buffer.data(),n*8);
        }
        out.finish(file,false);s->path=fs::absolute(file);saved=true;
    };
    auto track=[&](const Track&t){save(t.sample);save(t.freezeAudio);for(auto&z:t.zones)save(z.sample);for(auto&c:t.clips){save(c.audio);save(c.warpReference);}};auto snapshot=[&](const Project&v){for(auto&t:v.tracks)track(t);track(v.master);};snapshot(p);for(auto&v:p.versions)if(v.snapshot)snapshot(*v.snapshot);if(p.abWorking)snapshot(*p.abWorking);return saved;
}
void saveProject(const Project&p,const fs::path&path){
    // Refuse an unreadable project before touching an existing session or any sidecars.
    if(p.markers.size()>256)throw std::runtime_error("Too many song markers");
    for(const auto&t:p.tracks){
        if(t.clips.size()>10000)throw std::runtime_error("Too many clips on track "+t.name);
        if(t.notes.size()>100000)throw std::runtime_error("Too many notes on track "+t.name);
        for(const auto&pattern:t.patterns)if(pattern.notes.size()>100000)throw std::runtime_error("Too many notes in pattern "+pattern.name);
        if(t.automation.size()>100000||t.automationLanes.size()>63)throw std::runtime_error("Too much automation on track "+t.name);
        for(const auto&lane:t.automationLanes)if(lane.points.size()>100000)throw std::runtime_error("Too many automation points on track "+t.name);
    }
    auto document=projectJson(p,path);if(persistMemoryAudio(p,path))document=projectJson(p,path);
    auto text=document.dump();
    ProjectOutput out(path);
    out.write(text.data(),text.size());
    out.finish(path,true);
}
Project loadProject(const fs::path&path){std::ifstream f(path,std::ios::binary);if(!f)throw std::runtime_error("Cannot open project");try{ProjectReader reader;if(!Json::sax_parse(f,&reader))throw std::runtime_error(reader.error.empty()?"Invalid project data. Open a backup or recovery copy.":reader.error);return projectFromJson(reader.result,path);}catch(const Json::exception&){throw std::runtime_error("Invalid project data. Open a backup or recovery copy.");}}
}
