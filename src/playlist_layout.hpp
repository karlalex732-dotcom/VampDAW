#pragma once
#include <algorithm>
#include <vector>
#include <cmath>
namespace vamp {
struct PlaylistLayout {
    std::vector<float>edges{0};float viewport=1;
    void reset(const std::vector<float>&heights,float height){viewport=std::max(1.f,height);edges.assign(1,0);for(float h:heights)edges.push_back(edges.back()+std::max(24.f,h));}
    int count()const{return (int)edges.size()-1;}
    float height(int row)const{return row>=0&&row<count()?edges[row+1]-edges[row]:24;}
    float position(double row)const{int i=std::clamp((int)std::floor(row),0,count());return i==count()?edges.back()+(float)(row-count())*height(count()-1):edges[i]+(float)(row-i)*height(i);}
    double rowAt(float pixel)const{if(!count())return 0;pixel=std::clamp(pixel,0.f,edges.back());int i=std::clamp((int)(std::upper_bound(edges.begin(),edges.end(),pixel)-edges.begin())-1,0,count()-1);return i+std::clamp((pixel-edges[i])/height(i),0.f,1.f);}
    double maxOffset()const{return rowAt(std::max(0.f,edges.back()-viewport));}
    float y(double row,double offset)const{return position(row)-position(offset);}
    double row(float y,double offset)const{float at=std::max(0.f,y)+position(offset);return count()&&at>edges.back()?count()+(at-edges.back())/height(count()-1):rowAt(at);}
    int end(double offset)const{return count()?std::min(count(),1+(int)std::floor(row(viewport-.001f,offset))):0;}
    int hit(float y,double offset)const{return y<0||y>=viewport||count()==0||y+position(offset)>=edges.back()?-1:(int)std::floor(row(y,offset));}
};
}
