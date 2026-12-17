#pragma once
#include "model.hpp"
namespace pluto {
// Stable ordering and collision handling are shared by every automation surface.
inline std::vector<Point> quantizeAutomation(const std::vector<Point>&source,double grid,double strength,double end){
    if(!std::isfinite(grid)||grid<=0||!std::isfinite(strength))return source;
    strength=clamp(strength,0,1);if(strength==0)return source;
    std::vector<Point> result;result.reserve(source.size());
    for(auto p:source){if(!std::isfinite(p.beat)||!std::isfinite(p.value))continue;p.beat=clamp(p.beat+(std::round(p.beat/grid)*grid-p.beat)*strength,0,end);p.value=(float)clamp(p.value,0,1);result.push_back(p);}
    std::stable_sort(result.begin(),result.end(),[](const Point&a,const Point&b){return a.beat<b.beat;});
    size_t count=0;for(auto p:result){if(count&&std::abs(result[count-1].beat-p.beat)<1e-8)result[count-1]=p;else result[count++]=p;}result.resize(count);return result;
}
inline void insertAutomationPoint(std::vector<Point>&points,double beat,float value,double tolerance=1e-8){
    auto i=std::lower_bound(points.begin(),points.end(),beat,[](const Point&p,double b){return p.beat<b;});
    if(i!=points.end()&&std::abs(i->beat-beat)<=tolerance){i->value=value;return;}
    if(i!=points.begin()&&std::abs((i-1)->beat-beat)<=tolerance){(i-1)->value=value;return;}
    points.insert(i,{beat,value});
}
}
