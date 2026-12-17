#include "audio_file.hpp"
#include "../model.hpp"
#include <AudioToolbox/AudioToolbox.h>
#include <stdexcept>
namespace pluto {
std::shared_ptr<Sample>readMacAudio(const fs::path&path){
    auto text=path.u8string();auto url=CFURLCreateFromFileSystemRepresentation(nullptr,reinterpret_cast<const UInt8*>(text.data()),text.size(),false);if(!url)throw std::runtime_error("Invalid audio path");
    ExtAudioFileRef file=nullptr;auto status=ExtAudioFileOpenURL(url,&file);CFRelease(url);if(status)throw std::runtime_error("Cannot open audio file (Core Audio "+std::to_string(status)+")");
    struct Close{ExtAudioFileRef f;~Close(){ExtAudioFileDispose(f);}}close{file};
    AudioStreamBasicDescription source{};UInt32 size=sizeof source;if(ExtAudioFileGetProperty(file,kExtAudioFileProperty_FileDataFormat,&size,&source)||source.mSampleRate<8000||source.mSampleRate>384000)throw std::runtime_error("Unsupported audio sample rate");
    AudioStreamBasicDescription client{};client.mSampleRate=source.mSampleRate;client.mFormatID=kAudioFormatLinearPCM;client.mFormatFlags=kAudioFormatFlagsNativeFloatPacked;client.mChannelsPerFrame=2;client.mBitsPerChannel=32;client.mBytesPerFrame=client.mBytesPerPacket=8;client.mFramesPerPacket=1;
    if(ExtAudioFileSetProperty(file,kExtAudioFileProperty_ClientDataFormat,sizeof client,&client))throw std::runtime_error("Cannot configure Core Audio decoder");
    auto result=std::make_shared<Sample>();result->rate=int(source.mSampleRate);result->path=path;std::array<float,8192>block{};
    for(;;){UInt32 frames=4096;AudioBufferList buffers{};buffers.mNumberBuffers=1;buffers.mBuffers[0]={2,UInt32(sizeof block),block.data()};if(ExtAudioFileRead(file,&frames,&buffers))throw std::runtime_error("Core Audio decoding failed");if(!frames)break;
        if(result->left.size()+frames>64ull*1024*1024)throw std::runtime_error("Decoded audio exceeds the sample memory limit");
        for(UInt32 i=0;i<frames;i++){float l=block[i*2],r=block[i*2+1];result->left.push_back(std::isfinite(l)?l:0);result->right.push_back(std::isfinite(r)?r:0);}
    }return result;
}
}
