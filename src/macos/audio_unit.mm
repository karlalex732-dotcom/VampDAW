#import <Cocoa/Cocoa.h>
#import <AudioToolbox/AudioToolbox.h>
#import <CoreAudioKit/CoreAudioKit.h>
#include "../host_extensions.hpp"
#include "../plugin_state.hpp"
#include <map>
namespace pluto {
namespace {
std::string codeFor(AudioComponentDescription d){
    char id[52];snprintf(id,sizeof id,"%08x-%08x-%08x.plutoau",unsigned(d.componentType),unsigned(d.componentSubType),unsigned(d.componentManufacturer));return id;
}
std::string unitName(AudioComponent item){
    CFStringRef name=nullptr;
    if(AudioComponentCopyName(item,&name)!=noErr||!name)return "Audio Unit";
    std::string text=[(NSString*)name UTF8String] ?: "Audio Unit";CFRelease(name);return text;
}
struct MacUnit final:HostedUnit{
    AudioUnit au=nullptr;
    NSWindow*window=nil;
    bool instrument=false,ready=false;
    double rate=0,position=0;
    int delay=0;
    std::array<float,MaxBlock> left{},right{};
    std::map<uint32_t,std::pair<float,float>>bounds;
    std::vector<PluginParameter>names;
    struct Buffers{UInt32 count;AudioBuffer buffers[2];};
    static OSStatus readInput(void*ref,AudioUnitRenderActionFlags*,const AudioTimeStamp*,UInt32,UInt32 frames,AudioBufferList*data){
        auto&self=*static_cast<MacUnit*>(ref);
        if(!data||frames>MaxBlock||data->mNumberBuffers!=2)return kAudio_ParamError;
        for(int i=0;i<2;i++){
            auto&b=data->mBuffers[i];auto src=i?self.right.data():self.left.data();
            if(b.mData){if(b.mDataByteSize<frames*sizeof(float))return kAudio_ParamError;memcpy(b.mData,src,frames*sizeof(float));}
            else b.mData=src;
            b.mDataByteSize=frames*sizeof(float);b.mNumberChannels=1;
        }
        return noErr;
    }
    bool prepare(double sr)override{
        if(ready&&rate==sr)return true;
        if(ready)AudioUnitUninitialize(au);
        ready=false;rate=sr;position=0;
        AudioStreamBasicDescription fmt{};fmt.mSampleRate=sr;fmt.mFormatID=kAudioFormatLinearPCM;
        fmt.mFormatFlags=kAudioFormatFlagsNativeFloatPacked|kAudioFormatFlagIsNonInterleaved;
        fmt.mChannelsPerFrame=2;fmt.mFramesPerPacket=1;fmt.mBitsPerChannel=32;fmt.mBytesPerPacket=fmt.mBytesPerFrame=4;
        UInt32 limit=MaxBlock;AudioUnitSetProperty(au,kAudioUnitProperty_MaximumFramesPerSlice,kAudioUnitScope_Global,0,&limit,sizeof limit);
        if(AudioUnitSetProperty(au,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Output,0,&fmt,sizeof fmt))return false;
        if(!instrument){
            if(AudioUnitSetProperty(au,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Input,0,&fmt,sizeof fmt))return false;
            AURenderCallbackStruct cb={readInput,this};
            if(AudioUnitSetProperty(au,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&cb,sizeof cb))return false;
        }
        if(AudioUnitInitialize(au))return false;
        ready=true;
        Float64 sec=0;UInt32 size=sizeof sec;
        if(!AudioUnitGetProperty(au,kAudioUnitProperty_Latency,kAudioUnitScope_Global,0,&sec,&size))delay=(int)clamp(sec*rate,0,131071);
        return true;
    }
    void readParams(){
        UInt32 bytes=0;
        if(AudioUnitGetPropertyInfo(au,kAudioUnitProperty_ParameterList,kAudioUnitScope_Global,0,&bytes,nullptr)||!bytes||bytes>65536||bytes%sizeof(UInt32))return;
        std::vector<AudioUnitParameterID>ids(bytes/sizeof(UInt32));
        if(AudioUnitGetProperty(au,kAudioUnitProperty_ParameterList,kAudioUnitScope_Global,0,ids.data(),&bytes))return;
        for(auto id:ids){
            AudioUnitParameterInfo info{};UInt32 size=sizeof info;
            if(AudioUnitGetProperty(au,kAudioUnitProperty_ParameterInfo,kAudioUnitScope_Global,id,&info,&size))continue;
            std::string label(info.name,strnlen(info.name,sizeof info.name));
            if(info.flags&kAudioUnitParameterFlag_HasCFNameString&&info.cfNameString){
                label=[(NSString*)info.cfNameString UTF8String] ?: "";
                if(info.flags&kAudioUnitParameterFlag_CFNameRelease)CFRelease(info.cfNameString);
            }
            if(info.maxValue>info.minValue&&(info.flags&kAudioUnitParameterFlag_IsWritable)){
                bounds[id]={info.minValue,info.maxValue};names.push_back({id,label,""});
            }
        }
    }
    int latency()const override{return delay;}
    std::vector<PluginParameter>parameters()override{return names;}
    double get(uint32_t id)override{
        auto i=bounds.find(id);float v=0;
        if(i==bounds.end()||AudioUnitGetParameter(au,id,kAudioUnitScope_Global,0,&v))return 0;
        return clamp((v-i->second.first)/(i->second.second-i->second.first),0,1);
    }
    bool set(uint32_t id,double value)override{
        auto i=bounds.find(id);if(i==bounds.end())return false;
        return AudioUnitSetParameter(au,id,kAudioUnitScope_Global,0,i->second.first+clamp(value,0,1)*(i->second.second-i->second.first),0)==noErr;
    }
    void midi(uint32_t msg)override{if(instrument)MusicDeviceMIDIEvent(au,msg&255,(msg>>8)&127,(msg>>16)&127,0);}
    void automate(uint32_t id,const std::vector<Point>&points,double beat,double bpm,int frames,double loopEnd,double loopStart)override{
        auto i=bounds.find(id);if(points.empty()||i==bounds.end()||rate<=0)return;
        visitAutomationBlock(points,beat,bpm/(60.*rate),frames,loopEnd,[&](int offset,double value){
            auto [lo,hi]=i->second;
            AudioUnitSetParameter(au,id,kAudioUnitScope_Global,0,lo+(hi-lo)*clamp(value,0,1),(UInt32)offset);
        },loopStart);
    }
    void render(float*l,float*r,int frames,const PluginNote*notes,int count)override{
        if(!ready||frames<=0||frames>MaxBlock)return;
        if(instrument){
            for(int i=0;i<count;i++){auto&n=notes[i];MusicDeviceMIDIEvent(au,(n.on?144:128)|(n.channel&15),n.pitch,(int)(127*n.velocity),n.offset);}
        }else{std::copy_n(l,frames,left.data());std::copy_n(r,frames,right.data());}
        AudioTimeStamp time{};time.mSampleTime=position;time.mFlags=kAudioTimeStampSampleTimeValid;position+=frames;
        Buffers out={2,{{1,UInt32(frames*4),l},{1,UInt32(frames*4),r}}};AudioUnitRenderActionFlags flags=0;
        if(AudioUnitRender(au,&flags,&time,0,frames,reinterpret_cast<AudioBufferList*>(&out))){
            std::fill_n(l,frames,0.f);std::fill_n(r,frames,0.f);
        }
    }
    Json state()override{
        CFPropertyListRef value=nullptr;UInt32 sz=sizeof value;
        if(AudioUnitGetProperty(au,kAudioUnitProperty_ClassInfo,kAudioUnitScope_Global,0,&value,&sz)||!value)return {};
        auto data=CFPropertyListCreateData(nullptr,value,kCFPropertyListBinaryFormat_v1_0,0,nullptr);CFRelease(value);
        if(!data)return {};
        auto bytes=CFDataGetBytePtr(data);
        std::vector<uint8_t>copy(bytes,bytes+CFDataGetLength(data));CFRelease(data);
        return Json{{"au",encodePluginStateBytes(copy)}};
    }
    void restore(const Json&j)override{
        if(!j.contains("au"))return;
        auto buffer=decodePluginStateBytes(j.at("au"));auto data=CFDataCreate(nullptr,buffer.data(),buffer.size());
        if(!data)return;
        auto value=CFPropertyListCreateWithData(nullptr,data,kCFPropertyListImmutable,nullptr,nullptr);CFRelease(data);
        if(!value)throw std::runtime_error("Invalid Audio Unit preset");
        auto status=AudioUnitSetProperty(au,kAudioUnitProperty_ClassInfo,kAudioUnitScope_Global,0,&value,sizeof value);CFRelease(value);
        if(status!=noErr)throw std::runtime_error("This Audio Unit could not restore its preset");
        bounds.clear();names.clear();readParams();
    }
    void editor()override{
        if(!window){
            AUGenericView*view=[[AUGenericView alloc]initWithAudioUnit:au];if(!view)return;
            window=[[NSWindow alloc]initWithContentRect:view.frame styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
            window.releasedWhenClosed=NO;window.title=[NSString stringWithFormat:@"Pluto · %@",[NSString stringWithUTF8String:unitName(AudioComponentInstanceGetComponent(au)).c_str()]];window.contentView=view;[view release];[window center];
        }
        [window makeKeyAndOrderFront:nil];
    }
    void hide()override{[window orderOut:nil];}
    ~MacUnit(){if(window){[window close];[window release];}if(au){if(ready)AudioUnitUninitialize(au);AudioComponentInstanceDispose(au);}}
};
}
std::vector<UnitChoice>audioUnits(){
    std::vector<UnitChoice>list;
    for(OSType type:{OSType(kAudioUnitType_MusicDevice),OSType(kAudioUnitType_Effect),OSType(kAudioUnitType_MusicEffect)}){
        AudioComponentDescription match{};match.componentType=type;AudioComponent comp=nullptr;
        while((comp=AudioComponentFindNext(comp,&match))){
            AudioComponentDescription d{};if(AudioComponentGetDescription(comp,&d))continue;
            list.push_back({codeFor(d),unitName(comp),type==kAudioUnitType_MusicDevice});
        }
    }
    std::sort(list.begin(),list.end(),[](auto&a,auto&b){return a.name<b.name;});return list;
}
std::shared_ptr<HostedUnit>loadAudioUnit(const fs::path&path,double rate,PluginInfo&info,std::string&err){
    auto code=path.filename().string();unsigned type,sub,vendor;
    if(sscanf(code.c_str(),"%08x-%08x-%08x",&type,&sub,&vendor)!=3){err="Invalid Audio Unit identifier";return {};}
    AudioComponentDescription desc{type,sub,vendor,0,0};
    auto comp=AudioComponentFindNext(nullptr,&desc);
    auto u=std::make_shared<MacUnit>();
    if(!comp||AudioComponentInstanceNew(comp,&u->au)){err="Cannot open this Audio Unit";return {};}
    u->instrument=type==kAudioUnitType_MusicDevice;
    if(!u->prepare(rate)){err="Audio Unit needs a different stereo configuration";return {};}
    u->readParams();info={unitName(comp),"Audio Unit","AU",u->instrument};return u;
}
}
