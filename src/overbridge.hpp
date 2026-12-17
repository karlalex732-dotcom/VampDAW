#pragma once
#include "model.hpp"
#include <algorithm>
#include <cctype>
#include <stdexcept>
namespace pluto {
inline bool isElektronOverbridge(const std::string&vendor,const std::string&name){auto lower=[](std::string s){for(auto&c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;};auto v=lower(vendor),n=lower(name);return v.find("elektron")!=v.npos&&(n.find("digitakt")!=n.npos||n.find("digitone")!=n.npos||n.find("syntakt")!=n.npos||n.find("analog four")!=n.npos||n.find("analog rytm")!=n.npos||n.find("analog heat")!=n.npos||n.find("analog keys")!=n.npos);}
struct PluginOutputRoute {int bus=0,channel=0;std::string name;};
// Use the plugin's reported topology: firmware/Overbridge versions can differ.
inline std::vector<PluginOutputRoute>pluginOutputRoutes(const Json&layout){std::vector<PluginOutputRoute>out;if(!layout.contains("outputs")||!layout["outputs"].is_array())return out;auto names=layout.value("output_names",Json::array());for(int b=0;b<int(layout["outputs"].size());b++){int channels=layout["outputs"][b].get<int>();if(channels<0||channels>64)throw std::runtime_error("Invalid plugin output topology");std::string label=b<int(names.size())&&names[b].is_string()?names[b].get<std::string>():"Output "+std::to_string(b+1);for(int c=0;c<channels;c+=2)out.push_back({b,c,label+(channels>2?" "+std::to_string(c+1)+"/"+std::to_string(std::min(c+2,channels)):"")});}return out;}
inline std::vector<int>addPluginOutputReturns(Project&p,int source,int slot,const Json&layout,bool includeMain=false){
    if(source<0||source>=int(p.tracks.size())||slot<0||slot>=int(p.tracks[source].pluginPaths.size()))throw std::runtime_error("Select a loaded source plugin");
    auto routes=pluginOutputRoutes(layout);int main=layout.value("main_output",0);std::vector<PluginOutputRoute>pending;
    for(auto&r:routes){if(!includeMain&&r.bus==main&&r.channel==0)continue;bool found=false;for(auto&t:p.tracks)found|=t.pluginSourceTrack==source&&t.pluginSourceSlot==slot&&t.pluginSourceBus==r.bus&&t.pluginSourceChannel==r.channel;if(!found)pending.push_back(r);}
    if(p.tracks.size()+pending.size()>TrackCount)throw std::runtime_error("Not enough free tracks for the plugin outputs");
    auto next=p;std::vector<int>created;std::string prefix=next.tracks[source].name;int folder=next.tracks[source].folder;
    for(auto&r:pending){Track t;t.name=prefix+" / "+r.name;t.bus=true;t.volume=1;t.sound=-1;t.folder=folder;t.pluginSourceTrack=source;t.pluginSourceSlot=slot;t.pluginSourceBus=r.bus;t.pluginSourceChannel=r.channel;t.color=int(next.tracks.size())%5;created.push_back(int(next.tracks.size()));next.tracks.push_back(std::move(t));}p=std::move(next);return created;
}
}
