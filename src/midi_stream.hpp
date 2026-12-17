#pragma once
#include <cstdint>
#include <cstddef>
namespace pluto {
// CoreMIDI packets may contain many messages and may split running-status data.
class MidiStreamDecoder {
    uint8_t status=0,data[2]{};int used=0;bool sysex=false;
public:
    template<class Receive>void push(const uint8_t*bytes,size_t size,Receive receive){for(size_t i=0;i<size;i++){auto b=bytes[i];if(b>=0xf8){receive(uint32_t(b));continue;}if(b&0x80){used=0;if(b==0xf0){sysex=true;status=0;continue;}if(b==0xf7){sysex=false;status=0;continue;}sysex=false;status=b;if(b==0xf6){receive(uint32_t(b));status=0;}continue;}if(sysex||!status)continue;int expected=(status&0xf0)==0xc0||(status&0xf0)==0xd0||status==0xf1||status==0xf3?1:2;data[used++]=b;if(used==expected){receive(uint32_t(status)|(uint32_t(data[0])<<8)|(expected==2?uint32_t(data[1])<<16:0));used=0;if(status>=0xf0)status=0;}}}
};
}
