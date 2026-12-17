#pragma once
#include <memory>
namespace pluto {
class LinkSync {
    struct Session;
    std::shared_ptr<Session> session;
public:
    bool enabled() const {return bool(session);}
    void enable(double bpm);
    void disable(){session.reset();}
    int peers() const;
    double tempo() const;
    void setTempo(double bpm);
    double phase(double quantum,double leadSeconds=0) const;
};
}
