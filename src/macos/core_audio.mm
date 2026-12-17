#include "../engine.hpp"
#include <CoreAudio/CoreAudio.h>
#include <CoreMIDI/CoreMIDI.h>
#include <AudioToolbox/AudioToolbox.h>
#include <AVFoundation/AVFoundation.h>
#include <algorithm>
#include <stdexcept>
#include <chrono>
#include <cstring>

namespace pluto::mac {
static AudioObjectPropertyAddress address(AudioObjectPropertySelector key,bool input=false){bool global=key==kAudioObjectPropertyName||key==kAudioDevicePropertyDeviceUID||key==kAudioDevicePropertyNominalSampleRate||key==kAudioDevicePropertyBufferFrameSize||key==kAudioDevicePropertyDeviceIsAlive;return{key,global?kAudioObjectPropertyScopeGlobal:input?kAudioObjectPropertyScopeInput:kAudioObjectPropertyScopeOutput,kAudioObjectPropertyElementMain};}
template<class T>static T property(AudioObjectID device,AudioObjectPropertySelector key,bool input=false,T fallback={}){T value=fallback;UInt32 size=sizeof value;auto a=address(key,input);if(AudioObjectGetPropertyData(device,&a,0,nullptr,&size,&value))return fallback;return value;}
static std::wstring stringProperty(AudioObjectID device,AudioObjectPropertySelector key){CFStringRef value=property<CFStringRef>(device,key);if(!value)return{};char text[4096]{};CFStringGetCString(value,text,sizeof text,kCFStringEncodingUTF8);CFRelease(value);return wide(text);}
static std::vector<AudioDeviceID>devices(){auto a=address(kAudioHardwarePropertyDevices);a.mScope=kAudioObjectPropertyScopeGlobal;UInt32 bytes=0;if(AudioObjectGetPropertyDataSize(kAudioObjectSystemObject,&a,0,nullptr,&bytes))return{};std::vector<AudioDeviceID>out(bytes/sizeof(AudioDeviceID));if(AudioObjectGetPropertyData(kAudioObjectSystemObject,&a,0,nullptr,&bytes,out.data()))return{};return out;}
static int channels(AudioDeviceID device,bool input){auto a=address(kAudioDevicePropertyStreamConfiguration,input);UInt32 bytes=0;if(AudioObjectGetPropertyDataSize(device,&a,0,nullptr,&bytes))return 0;std::vector<uint8_t>storage(bytes);auto*list=reinterpret_cast<AudioBufferList*>(storage.data());if(AudioObjectGetPropertyData(device,&a,0,nullptr,&bytes,list))return 0;int total=0;for(UInt32 i=0;i<list->mNumberBuffers;i++)total+=list->mBuffers[i].mNumberChannels;return total;}
static AudioDeviceID defaultDevice(bool input){auto a=address(input?kAudioHardwarePropertyDefaultInputDevice:kAudioHardwarePropertyDefaultOutputDevice);a.mScope=kAudioObjectPropertyScopeGlobal;AudioDeviceID value=0;UInt32 size=sizeof value;AudioObjectGetPropertyData(kAudioObjectSystemObject,&a,0,nullptr,&size,&value);return value;}
static AudioDeviceID resolve(const std::wstring&uid,bool input){if(uid.empty())return defaultDevice(input);for(auto d:devices())if(stringProperty(d,kAudioDevicePropertyDeviceUID)==uid&&channels(d,input)>0)return d;return 0;}
static bool inputPermission(HANDLE stopEvent){auto state=[AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];if(state==AVAuthorizationStatusAuthorized)return true;if(state!=AVAuthorizationStatusNotDetermined)return false;auto answer=std::make_shared<std::atomic<int>>(-1);[AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL granted){answer->store(granted?1:0);}];while(answer->load()<0)if(WaitForSingleObject(stopEvent,20)==WAIT_OBJECT_0)return false;return answer->load()==1;}
static void check(OSStatus status,const char*operation){if(status)throw std::runtime_error(std::string(operation)+" (Core Audio "+std::to_string(status)+")");}
static void configure(AudioDeviceID device,double requestedRate,int requestedFrames){if(requestedRate>0){auto a=address(kAudioDevicePropertyNominalSampleRate);a.mScope=kAudioObjectPropertyScopeGlobal;auto current=property<Float64>(device,kAudioDevicePropertyNominalSampleRate);if(std::abs(current-requestedRate)>.1)check(AudioObjectSetPropertyData(device,&a,0,nullptr,sizeof requestedRate,&requestedRate),"Cannot set sample rate");}
    if(requestedFrames>0){UInt32 n=requestedFrames;auto a=address(kAudioDevicePropertyBufferFrameSize);a.mScope=kAudioObjectPropertyScopeGlobal;check(AudioObjectSetPropertyData(device,&a,0,nullptr,sizeof n,&n),"Cannot set audio buffer");}}
static int frames(const AudioBufferList*buffers){if(!buffers)return 0;for(UInt32 b=0;b<buffers->mNumberBuffers;b++){const auto&a=buffers->mBuffers[b];if(a.mData&&a.mNumberChannels)return int(a.mDataByteSize/(sizeof(float)*a.mNumberChannels));}return 0;}
static float read(const AudioBufferList*list,int channel,int frame){if(!list||channel<0)return 0;for(UInt32 b=0;b<list->mNumberBuffers;b++){const auto&a=list->mBuffers[b];if(channel<int(a.mNumberChannels)){size_t index=size_t(frame)*a.mNumberChannels+channel;if(!a.mData||index*sizeof(float)>=a.mDataByteSize)return 0;float value=static_cast<const float*>(a.mData)[index];return std::isfinite(value)?value:0;}channel-=a.mNumberChannels;}return 0;}
static void write(AudioBufferList*list,int channel,int frame,float value){if(!list||channel<0)return;for(UInt32 b=0;b<list->mNumberBuffers;b++){auto&a=list->mBuffers[b];if(channel<int(a.mNumberChannels)){size_t index=size_t(frame)*a.mNumberChannels+channel;if(a.mData&&index*sizeof(float)<a.mDataByteSize)static_cast<float*>(a.mData)[index]=value;return;}channel-=a.mNumberChannels;}}
static void validateFormat(AudioDeviceID device,bool input){auto format=property<AudioStreamBasicDescription>(device,kAudioDevicePropertyStreamFormat,input);if(format.mFormatID!=kAudioFormatLinearPCM||!(format.mFormatFlags&kAudioFormatFlagIsFloat)||format.mBitsPerChannel!=32)throw std::runtime_error("The Core Audio device must provide float32 PCM streams");}
struct Session{AudioDeviceID device=0;AudioDeviceIOProcID proc=nullptr;bool started=false;~Session(){if(started)AudioDeviceStop(device,proc);if(proc)AudioDeviceDestroyIOProcID(device,proc);}};
static double latency(AudioDeviceID device,bool input,double rate){return 1000.*(property<UInt32>(device,kAudioDevicePropertyLatency,input)+property<UInt32>(device,kAudioDevicePropertySafetyOffset,input)+property<UInt32>(device,kAudioDevicePropertyBufferFrameSize,input))/rate;}
}

namespace pluto {
std::vector<AudioPort>audioPorts(bool input){std::vector<AudioPort>ports;for(auto id:mac::devices())if(mac::channels(id,input)>0)ports.push_back({mac::stringProperty(id,kAudioDevicePropertyDeviceUID),mac::stringProperty(id,kAudioObjectPropertyName)});return ports;}
std::wstring defaultAudioId(bool input){return mac::stringProperty(mac::defaultDevice(input),kAudioDevicePropertyDeviceUID);}
std::vector<AsioPort>asioPorts(){return{};}
void Engine::runAsio(){audioError=L"Choose a Core Audio device on macOS";state=-6;}
void Engine::run(){@autoreleasepool{
    enableDenormalFlush();try{
        struct Context{Engine*self;std::array<float,MaxBlock*2>out{};std::array<std::array<float,MaxBlock>,64>input{};std::array<const float*,64>pointers{};std::array<float,MaxBlock>captureL{},captureR{};};auto context=std::make_unique<Context>();context->self=this;
        mac::Session session;session.device=mac::resolve(deviceId,false);if(!session.device)throw std::runtime_error("Core Audio output device is unavailable");
        auto*p=plan.load();bool needInput=recall.enabled;if(p)for(auto&t:p->tracks)needInput|=t.audioInput&&(t.monitor||t.armed);if(needInput&&!mac::inputPermission(stopEvent))throw std::runtime_error("Allow microphone access for Pluto in macOS Privacy & Security");
        mac::configure(session.device,requestedRate,requestedBuffer);mac::validateFormat(session.device,false);if(needInput)mac::validateFormat(session.device,true);
        rate=deviceRate=mac::property<Float64>(session.device,kAudioDevicePropertyNominalSampleRate);if(rate<8000||rate>384000)throw std::runtime_error("Invalid Core Audio sample rate");
        actualBuffer=mac::property<UInt32>(session.device,kAudioDevicePropertyBufferFrameSize);asioInputs=mac::channels(session.device,true);asioOutputs=mac::channels(session.device,false);latencyMs=mac::latency(session.device,false,rate);inputLatencyMs=mac::latency(session.device,true,rate);renderer.rate=previewRenderer.rate=rate;
        
        mac::check(AudioDeviceCreateIOProcID(session.device,[](AudioDeviceID,const AudioTimeStamp*,const AudioBufferList*input,const AudioTimeStamp*,AudioBufferList*output,const AudioTimeStamp*,void*opaque)->OSStatus{
            auto&c=*static_cast<Context*>(opaque);auto&e=*c.self;for(UInt32 b=0;b<output->mNumberBuffers;b++)if(output->mBuffers[b].mData)memset(output->mBuffers[b].mData,0,output->mBuffers[b].mDataByteSize);
            int total=mac::frames(output);if(total<=0)return noErr;int inputCount=std::min(64,e.asioInputs.load());const auto*plan=e.plan.load(std::memory_order_seq_cst);if(!plan)return noErr;
            auto begin=std::chrono::steady_clock::now();
            e.renderer.midiOut=e.output.load();
            const bool reset=e.rewind.exchange(false);
            if(reset)e.renderer.reset();
            double target=e.seek.exchange(-1);
            if(target>=0)e.renderer.locate(plan->clock.seconds(target)*e.renderer.rate);
            const bool panic=e.midiPanic.exchange(false);
            if(panic)e.renderer.killNotes();
            // Both transport panic and queue overflow invalidate pending Note On.
            e.midiQueue.consumeBatch(reset||panic,[&](const MidiCommand&midi){e.renderer.live(*plan,midi);});
            for(int offset=0;offset<total;offset+=MaxBlock){int n=std::min(MaxBlock,total-offset);for(int ch=0;ch<inputCount;ch++){for(int i=0;i<n;i++)c.input[ch][i]=mac::read(input,ch,offset+i);c.pointers[ch]=c.input[ch].data();}int pair=std::max(0,e.asioInput.load());const float*l=pair<inputCount?c.pointers[pair]:nullptr,*r=pair+1<inputCount?c.pointers[pair+1]:l;
                e.capture.ingest(l,r,n);
                e.renderBlock(*plan,c.out.data(),n,l,r,c.pointers.data(),inputCount);int destination=std::max(0,e.asioOutput.load());for(int i=0;i<n;i++){mac::write(output,destination,offset+i,c.out[i*2]);mac::write(output,destination+1,offset+i,c.out[i*2+1]);}}
            e.beat=plan->clock.beat(e.renderer.position/e.renderer.rate);for(size_t i=0;i<plan->tracks.size();i++){e.peaks[i]=e.renderer.peaks[i];e.peaksL[i]=e.renderer.peaksL[i];e.peaksR[i]=e.renderer.peaksR[i];}e.masterPeak=e.renderer.masterPeak;e.masterPeakL=e.renderer.masterPeakL;e.masterPeakR=e.renderer.masterPeakR;e.epoch.fetch_add(1,std::memory_order_seq_cst);e.measureDsp(total,std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count());return noErr;
        },context.get(),&session.proc),"Cannot create Core Audio callback");
        mac::check(AudioDeviceStart(session.device,session.proc),"Cannot start Core Audio");session.started=true;state=1;while(WaitForSingleObject(stopEvent,100)==WAIT_TIMEOUT){if(!mac::property<UInt32>(session.device,kAudioDevicePropertyDeviceIsAlive))throw std::runtime_error("Core Audio device disconnected");}
    }catch(const std::exception&e){audioError=wide(e.what());state=-6;}
}}
void AudioCapture::run(){@autoreleasepool{try{if(!mac::inputPermission(stopEvent))throw std::runtime_error("Allow microphone access for Pluto in macOS Privacy & Security");
    struct Context{AudioCapture*self;std::array<float,MaxBlock>l{},r{};};auto context=std::make_unique<Context>();context->self=this;mac::Session session;session.device=mac::resolve(device,true);if(!session.device)throw std::runtime_error("Core Audio input device is unavailable");mac::validateFormat(session.device,true);double actual=mac::property<Float64>(session.device,kAudioDevicePropertyNominalSampleRate);if(std::abs(actual-sampleRate)>.1)throw std::runtime_error("Input and project sample rates differ. Choose a macOS Aggregate Device or matching rates.");
    mac::check(AudioDeviceCreateIOProcID(session.device,[](AudioDeviceID,const AudioTimeStamp*,const AudioBufferList*in,const AudioTimeStamp*,AudioBufferList*out,const AudioTimeStamp*,void*opaque)->OSStatus{if(out)for(UInt32 b=0;b<out->mNumberBuffers;b++)if(out->mBuffers[b].mData)memset(out->mBuffers[b].mData,0,out->mBuffers[b].mDataByteSize);auto&c=*static_cast<Context*>(opaque);int total=mac::frames(in);for(int offset=0;offset<total;offset+=MaxBlock){int n=std::min(MaxBlock,total-offset);for(int i=0;i<n;i++){c.l[i]=mac::read(in,0,offset+i);c.r[i]=mac::read(in,1,offset+i);}c.self->monitor.push(c.l.data(),c.r.data(),n);c.self->ingest(c.l.data(),c.r.data(),n);}return noErr;},context.get(),&session.proc),"Cannot create input callback");latencyMs=mac::latency(session.device,true,sampleRate);state=1;mac::check(AudioDeviceStart(session.device,session.proc),"Cannot start Core Audio input");session.started=true;WaitForSingleObject(stopEvent,INFINITE);
}catch(const std::exception&){state=-1;}}}
void AggregateOutput::run(std::wstring uid,int rate){@autoreleasepool{try{struct Context{AggregateOutput*self;std::array<float,MaxBlock*2>samples{};};auto context=std::make_unique<Context>();context->self=this;mac::Session session;session.device=mac::resolve(uid,false);if(!session.device)throw std::runtime_error("Output disconnected");mac::validateFormat(session.device,false);auto actual=mac::property<Float64>(session.device,kAudioDevicePropertyNominalSampleRate);if(std::abs(actual-rate)>.1)throw std::runtime_error("Use a Core Audio Aggregate Device to combine different clock rates");
    mac::check(AudioDeviceCreateIOProcID(session.device,[](AudioDeviceID,const AudioTimeStamp*,const AudioBufferList*,const AudioTimeStamp*,AudioBufferList*out,const AudioTimeStamp*,void*opaque)->OSStatus{auto&c=*static_cast<Context*>(opaque);for(UInt32 b=0;b<out->mNumberBuffers;b++)if(out->mBuffers[b].mData)memset(out->mBuffers[b].mData,0,out->mBuffers[b].mDataByteSize);for(int offset=0,total=mac::frames(out);offset<total;offset+=MaxBlock){int n=std::min(MaxBlock,total-offset);c.self->buffer.read(c.samples.data(),n);for(int i=0;i<n;i++){mac::write(out,0,offset+i,c.samples[i*2]);mac::write(out,1,offset+i,c.samples[i*2+1]);}}return noErr;},context.get(),&session.proc),"Cannot create aggregate output callback");latencyMs=mac::latency(session.device,false,rate);mac::check(AudioDeviceStart(session.device,session.proc),"Cannot start aggregate output");session.started=true;state=1;WaitForSingleObject(stopEvent,INFINITE);
}catch(...){state=-1;}}}
}
