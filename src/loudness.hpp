#pragma once
#include "model.hpp"
namespace pluto {
// BS.1770 K weighting, overlapping 400 ms windows, absolute and relative gates.
// True peak is estimated at 4x using a windowed-sinc polyphase interpolator.
class ProgramMeter {
    struct Filter {
        double a=0,b=0,c=0,d=0,e=0,z=0,w=0;
        double run(double x){double y=a*x+z;z=b*x-d*y+w;w=c*x-e*y;return y;}
    };
    struct Channel { Filter shelf,hp;double hist[24]{}; };
    Channel side[2];double coeff[3][24]{},maximum=0,total=0;
    std::vector<double>blocks;
    double pieces[4]{};int part=0,frames=0,step,channels;
    void peak(Channel&ch,double value){
        maximum=std::max(maximum,std::abs(value));
        for(int i=23;i>0;i--)ch.hist[i]=ch.hist[i-1];ch.hist[0]=value;
        for(auto&phase:coeff){double y=0;for(int i=0;i<24;i++)y+=phase[i]*ch.hist[i];maximum=std::max(maximum,std::abs(y));}
    }
public:
    explicit ProgramMeter(int rate,int n=2):step(std::max(1,rate/10)),channels(n){
        constexpr double pi=3.141592653589793;
        for(auto&x:side){
            double k=std::tan(pi*1681.974450955533/rate),q=.7071752369554196,v=std::pow(10.,3.999843853973347/20),m=std::pow(v,.4996667741545416),den=1+k/q+k*k;
            x.shelf={(v+m*k/q+k*k)/den,2*(k*k-v)/den,(v-m*k/q+k*k)/den,2*(k*k-1)/den,(1-k/q+k*k)/den};
            k=std::tan(pi*38.13547087602444/rate);q=.5003270373238773;den=1+k/q+k*k;
            x.hp={1,-2,1,2*(k*k-1)/den,(1-k/q+k*k)/den};
        }
        for(int p=0;p<3;p++){
            double sum=0;
            for(int j=0;j<24;j++){double x=j-11-(p+1)*.25;sum+=(coeff[p][j]=std::sin(pi*x)/(pi*x)*(.5+.5*std::cos(pi*x/12)));}
            for(double&v:coeff[p])v/=sum;
        }
    }
    void add(double l,double r){
        double power=0;
        for(int i=0;i<channels;i++){
            auto&x=side[i];double sample=channels==1?.5*(l+r):i?r:l;
            peak(x,sample);double y=x.hp.run(x.shelf.run(sample));power+=y*y;
        }
        total+=power;
        if(++frames==step){
            pieces[part%4]=total/step;part++;frames=0;total=0;
            if(part>=4)blocks.push_back((pieces[0]+pieces[1]+pieces[2]+pieces[3])*.25);
        }
    }
    std::pair<double,double>finish(){
        for(auto&x:side)for(int i=0;i<24;i++)peak(x,0);
        if(blocks.empty()){for(double e:pieces)total+=e*step;blocks.push_back(total/std::max(1,part*step+frames));}
        auto gated=[&](double floor){double sum=0;size_t n=0;for(double v:blocks)if(v>floor){sum+=v;n++;}return n?sum/n:0.;};
        double gate=std::pow(10.,(-70+.691)/10),power=gated(std::max(gate,.1*gated(gate)));
        return {power>0?-.691+10*std::log10(power):-120.,maximum>0?20*std::log10(maximum):-120.};
    }
};
}
