#include "link_sync.hpp"
#define ASIO_STANDALONE 1
#define ASIO_NO_TYPEID 1
#define ASIO_VERSION_NAMESPACE PlutoAsio
#ifdef _WIN32
#define LINK_PLATFORM_WINDOWS 1
#define INCL_EXTRA_HTON_FUNCTIONS 1
#include <winsock2.h>
#else
#define LINK_PLATFORM_MACOSX 1
#define LINK_PLATFORM_UNIX 1
#endif
#include <ableton/Link.hpp>
namespace pluto {
struct LinkSync::Session {
    ableton::Link link;
    explicit Session(double bpm):link(bpm){link.enable(true);}
    ~Session(){link.enable(false);}
};
void LinkSync::enable(double bpm){session=std::make_shared<Session>(bpm);}
int LinkSync::peers()const{return session?(int)session->link.numPeers():0;}
double LinkSync::tempo()const{return session?session->link.captureAppSessionState().tempo():0;}
void LinkSync::setTempo(double bpm){
    if(!session)return;
    auto& link=session->link;
    auto state=link.captureAppSessionState();
    state.setTempo(bpm,link.clock().micros());
    link.commitAppSessionState(state);
}
double LinkSync::phase(double quantum,double lead)const{
    if(!session||quantum<=0)return 0;
    auto& link=session->link;
    return link.captureAppSessionState().phaseAtTime(link.clock().micros()+std::chrono::microseconds((long long)(lead*1e6)),quantum);
}
}
