#include "engine.hpp"
#include "overbridge.hpp"
#include "editing.hpp"
#include "mixer_routes.hpp"
#include "midi_stream.hpp"
#include "theme_data.hpp"
#include "native_fx.hpp"
#include <iostream>
#include <stdexcept>
using namespace pluto;
static void check(bool passed,const char*message){if(!passed)throw std::runtime_error(message);}
#include "../queue_batch_tests.hpp"
#include "../media608.hpp"
int main(int argc,char**argv){try{
    queueBatchTests();
    portableMedia608Tests(fs::temp_directory_path());
    check(sizeof(void*)==8,"64-bit host");check(isElektronOverbridge("Elektron","Digitakt"),"Digitakt MKI recognition");check(isElektronOverbridge("Elektron Music Machines","Digitone"),"Digitone MKI recognition");check(!isElektronOverbridge("Other","Digitakt"),"Vendor identity required");
    MidiStreamDecoder midi;std::vector<uint32_t>messages;uint8_t a[]={0x90,60},b[]={100,64,110,0xf8,0x80,60,0};midi.push(a,sizeof a,[&](auto n){messages.push_back(n);});midi.push(b,sizeof b,[&](auto n){messages.push_back(n);});check(messages.size()==4&&messages[0]==0x643c90&&messages[1]==0x6e4090&&messages[2]==0xf8&&messages[3]==0x003c80,"CoreMIDI packet framing and realtime");
    check(nativeSpecs().size()==47&&nativeSpecs()[0].id=="blood-eq"&&nativeSpecs()[0].name=="Orbit EQ","Pluto effects retain old project IDs");
    Project routing;routing.tracks.resize(3);int route=configureMixerSend(routing,0,1,true);check(route==0&&routing.tracks[0].output==MasterChannel&&routing.tracks[0].sends[0].sidechain,"Sidechain preserves audible source output");check(configureMixerSend(routing,0,1,true)==route&&routing.tracks[0].sends.size()==1,"Repeated sidechain routing is idempotent");configureMixerSend(routing,0,2,true,true);check(routing.tracks[0].sends.size()==1&&routing.tracks[0].sends[0].target==2,"Exclusive sidechain destination");configureMixerSend(routing,0,1,false,true);check(routing.tracks[0].output==1&&routing.tracks[0].sends[0].sidechain,"Audio bus routing retains detector edges");bool selfRoute=false;try{configureMixerSend(routing,0,0,true);}catch(...){selfRoute=true;}check(selfRoute,"Reject self-sidechain");
    auto temp=fs::temp_directory_path()/("pluto-core-"+std::to_string(GetCurrentProcessId()));fs::create_directories(temp);Project p;p.name="Pluto compatibility";p.bpm=152;p.bars=4;p.loop=false;p.tracks.resize(1);p.tracks[0].notes={{0,.5,60,.8f},{1,.5,64,.7f}};p.tracks[0].clips={{0,4}};
    auto file=temp/"roundtrip.pluto";saveProject(p,file);auto copy=loadProject(file);check(copy.bpm==152&&copy.tracks[0].notes.size()==2,"Legacy project roundtrip");auto plan=compile(copy);auto renderer=std::make_unique<Renderer>();std::array<float,512>buffer{};double energy=0;for(int n=0;n<40;n++){renderer->render(*plan,buffer.data(),256,true);for(float v:buffer){check(std::isfinite(v),"Finite DSP");energy+=v*v;}}check(energy>1e-5,"Portable renderer produces audio");
    ExportOptions options;options.rate=48000;options.endBeat=1;auto wav=temp/"render.wav";renderWav(*plan,wav,options);auto audio=readWav(wav);check(audio->rate==48000&&!audio->left.empty(),"WAV export and import");
    if(argc>1){auto plugin=std::make_shared<Plugin>();std::string error;check(plugin->load(fs::u8path(argv[1]),48000,error),error.c_str());check(plugin->enableAudioOutputs(true),"Activate multi-output plugin");auto layout=plugin->audioBusLayout();check(layout["outputs"]==Json::array({2,1,2}),"Preserve native bus topology");p.tracks[0].pluginPaths={argv[1]};auto created=addPluginOutputReturns(p,0,0,layout);check(created.size()==2,"Create separate output tracks");check(addPluginOutputReturns(p,0,0,layout).empty(),"No duplicate returns");PluginRack rack;rack[0]={plugin};auto routed=compile(p,rack);renderer->reset();renderer->render(*routed,buffer.data(),256,true);check(renderer->peaks[1]>.1&&renderer->peaks[2]>.1,"Additional plugin buses reach mixer channels");saveProject(p,file);copy=loadProject(file);check(copy.tracks[1].pluginSourceTrack==0&&copy.tracks[2].pluginSourceBus==2,"Output routing persists");auto reordered=p;reorderTrack(reordered,0,2);check(reordered.tracks[0].pluginSourceTrack==2&&reordered.tracks[1].pluginSourceTrack==2,"Returns follow reordered source");removeTrack(reordered,2);check(reordered.tracks[0].pluginSourceTrack==-1&&reordered.tracks[1].pluginSourceTrack==-1,"Deleting source clears return references");p.tracks[1].output=0;bool rejected=false;try{compile(p,rack);}catch(...){rejected=true;}check(rejected,"Reject return feedback cycle");}
    std::error_code ec;for(auto name:{"roundtrip.pluto","render.wav"})fs::remove(temp/name,ec);fs::remove(temp,ec);std::cout<<"Pluto native core tests passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
