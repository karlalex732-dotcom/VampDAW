#pragma once
#include "plugin.hpp"
namespace pluto {
struct UnitChoice{std::string code,name;bool instrument=false;};
class HostedUnit{
public:
    virtual ~HostedUnit()=default;
    virtual void automate(uint32_t,const std::vector<Point>&,double,double,int,double,double)=0;
    virtual void render(float*,float*,int,const PluginNote*,int)=0;
    virtual Json state()=0;
    virtual void restore(const Json&)=0;
    virtual int latency()const=0;
    virtual bool prepare(double)=0;
    virtual void midi(uint32_t)=0;
    virtual std::vector<PluginParameter>parameters()=0;
    virtual double get(uint32_t)=0;
    virtual bool set(uint32_t,double)=0;
    virtual void editor()=0;
    virtual void hide()=0;
};
#ifdef __APPLE__
std::vector<UnitChoice>audioUnits();
std::shared_ptr<HostedUnit>loadAudioUnit(const fs::path&,double,PluginInfo&,std::string&);
#endif
int runBridge(const fs::path&);
}
