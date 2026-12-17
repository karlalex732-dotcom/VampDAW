#define INIT_CLASS_IID
#define PLUTO_FACTORY_FIXTURE
#include "engine.hpp"
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "../plugin_bus_tests.hpp"
#include <cstring>
using namespace pluto;namespace SB=Steinberg;namespace V=Steinberg::Vst;
namespace {
class Fixture:public BusTestPlugin{
    SB::uint32 refs=1;
public:Fixture(){layouts({bus(2)},{bus(2),bus(1,V::kAux),bus(2,V::kAux)});const char16_t*names[]={u"Main",u"Mono voice",u"Stereo voice"};for(int b=0;b<3;b++)for(int i=0;names[b][i];i++)outs[b].name[i]=names[b][i];}
    SB::tresult PLUGIN_API queryInterface(const SB::TUID id,void**out)override{*out=nullptr;if(!memcmp(id,V::IComponent_iid,16)||!memcmp(id,SB::FUnknown_iid,16))*out=static_cast<V::IComponent*>(this);else if(!memcmp(id,V::IAudioProcessor_iid,16))*out=static_cast<V::IAudioProcessor*>(this);if(!*out)return SB::kNoInterface;addRef();return 0;}
    SB::uint32 PLUGIN_API addRef()override{return++refs;}SB::uint32 PLUGIN_API release()override{auto n=--refs;if(!n)delete this;return n;}
    SB::tresult PLUGIN_API process(V::ProcessData&data)override{for(int b=0;b<data.numOutputs;b++)for(int c=0;c<data.outputs[b].numChannels;c++)for(int i=0;i<data.numSamples;i++)data.outputs[b].channelBuffers32[c][i]=outActive[b]?float(.1*(b+1)+.01*c):0;return 0;}
};
class Factory:public SB::IPluginFactory{
public:SB::tresult PLUGIN_API queryInterface(const SB::TUID id,void**out)override{*out=nullptr;if(memcmp(id,SB::IPluginFactory_iid,16)&&memcmp(id,SB::FUnknown_iid,16))return SB::kNoInterface;*out=this;return 0;}SB::uint32 PLUGIN_API addRef()override{return 1;}SB::uint32 PLUGIN_API release()override{return 1;}
    SB::tresult PLUGIN_API getFactoryInfo(SB::PFactoryInfo*out)override{*out={};strcpy(out->vendor,"Karsei Test");return 0;}SB::int32 PLUGIN_API countClasses()override{return 1;}SB::tresult PLUGIN_API getClassInfo(SB::int32 n,SB::PClassInfo*out)override{if(n)return SB::kInvalidArgument;*out={};memcpy(out->cid,"PlutoMultiOut001",16);strcpy(out->category,kVstAudioEffectClass);strcpy(out->name,"Native Multitrack Fixture");return 0;}SB::tresult PLUGIN_API createInstance(SB::FIDString,SB::FIDString id,void**out)override{auto*p=new Fixture;auto result=p->queryInterface(id,out);p->release();return result;}
}factory;
}
extern "C" __attribute__((visibility("default"))) SB::IPluginFactory*GetPluginFactory(){return&factory;}
extern "C" __attribute__((visibility("default"))) bool bundleEntry(void*){return true;}
extern "C" __attribute__((visibility("default"))) bool bundleExit(){return true;}
