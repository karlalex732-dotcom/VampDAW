#include "../engine.hpp"
#include "../midi_stream.hpp"
#include "compat/mmsystem.h"
#include <CoreMIDI/CoreMIDI.h>
#include <cstring>
namespace {
using MidiCallback=void(*)(HMIDIIN,UINT,DWORD_PTR,DWORD_PTR,DWORD_PTR);
struct Input {MIDIClientRef client=0;MIDIPortRef port=0;MIDIEndpointRef endpoint=0;MidiCallback callback=nullptr;DWORD_PTR user=0;std::atomic<bool>started{false};pluto::MidiStreamDecoder decoder;};
struct Output{MIDIClientRef client=0;MIDIPortRef port=0;MIDIEndpointRef endpoint=0;};
std::wstring midiName(MIDIObjectRef object){CFStringRef name=nullptr;if(MIDIObjectGetStringProperty(object,kMIDIPropertyDisplayName,&name))return L"MIDI device";char text[4096]{};CFStringGetCString(name,text,sizeof text,kCFStringEncodingUTF8);CFRelease(name);return pluto::wide(text);}
std::wstring midiUid(MIDIObjectRef object){SInt32 id=0;MIDIObjectGetIntegerProperty(object,kMIDIPropertyUniqueID,&id);return L"coremidi:"+std::to_wstring(id);}
}
namespace pluto {
std::vector<MidiPort>midiInputs(){std::vector<MidiPort>out;for(ItemCount i=0;i<MIDIGetNumberOfSources();i++){auto e=MIDIGetSource(i);out.push_back({e,midiName(e),midiUid(e)});}return out;}
std::vector<MidiPort>midiOutputs(){std::vector<MidiPort>out;for(ItemCount i=0;i<MIDIGetNumberOfDestinations();i++){auto e=MIDIGetDestination(i);out.push_back({e,midiName(e),midiUid(e)});}return out;}
}
unsigned midiInOpen(HMIDIIN*out,UINT endpoint,DWORD_PTR callback,DWORD_PTR user,DWORD){auto p=std::make_unique<Input>();p->endpoint=endpoint;p->callback=reinterpret_cast<MidiCallback>(callback);p->user=user;if(MIDIClientCreate(CFSTR("Pluto MIDI input"),nullptr,nullptr,&p->client))return 1;
    auto status=MIDIInputPortCreate(p->client,CFSTR("Pluto input"),[](const MIDIPacketList*list,void*context,void*){auto&p=*static_cast<Input*>(context);if(!p.started)return;auto*packet=&list->packet[0];for(UInt32 i=0;i<list->numPackets;i++){p.decoder.push(packet->data,packet->length,[&](uint32_t message){p.callback(&p,MIM_DATA,p.user,message,GetTickCount64());});packet=MIDIPacketNext(packet);}},p.get(),&p->port);
    if(status||MIDIPortConnectSource(p->port,p->endpoint,nullptr)){if(p->port)MIDIPortDispose(p->port);MIDIClientDispose(p->client);return 1;}*out=p.release();return 0;
}
unsigned midiInStart(HMIDIIN p){if(p)static_cast<Input*>(p)->started=true;return 0;}unsigned midiInStop(HMIDIIN p){if(p)static_cast<Input*>(p)->started=false;return 0;}unsigned midiInReset(HMIDIIN p){return midiInStop(p);}unsigned midiInClose(HMIDIIN value){auto*p=static_cast<Input*>(value);if(p){p->started=false;MIDIPortDisconnectSource(p->port,p->endpoint);MIDIPortDispose(p->port);MIDIClientDispose(p->client);delete p;}return 0;}
unsigned midiOutOpen(HMIDIOUT*out,UINT endpoint,DWORD_PTR,DWORD_PTR,DWORD){auto p=std::make_unique<Output>();p->endpoint=endpoint;if(MIDIClientCreate(CFSTR("Pluto MIDI output"),nullptr,nullptr,&p->client))return 1;if(MIDIOutputPortCreate(p->client,CFSTR("Pluto output"),&p->port)){MIDIClientDispose(p->client);return 1;}*out=p.release();return 0;}
void plutoMidiShortMessage(HMIDIOUT handle,uint32_t message){auto*p=static_cast<Output*>(handle);if(!p)return;Byte bytes[]={Byte(message),Byte(message>>8),Byte(message>>16)};int size=bytes[0]>=0xf8||bytes[0]==0xf6?1:((bytes[0]&0xf0)==0xc0||(bytes[0]&0xf0)==0xd0?2:3);MIDIPacketList list{};auto*packet=MIDIPacketListInit(&list);if(MIDIPacketListAdd(&list,sizeof list,packet,0,size,bytes))MIDISend(p->port,p->endpoint,&list);}
unsigned midiOutReset(HMIDIOUT p){for(int ch=0;ch<16;ch++){plutoMidiShortMessage(p,uint32_t(0xb0|ch)|(123u<<8));plutoMidiShortMessage(p,uint32_t(0xb0|ch)|(120u<<8));}return 0;}unsigned midiOutClose(HMIDIOUT value){auto*p=static_cast<Output*>(value);if(p){midiOutReset(p);MIDIPortDispose(p->port);MIDIClientDispose(p->client);delete p;}return 0;}
