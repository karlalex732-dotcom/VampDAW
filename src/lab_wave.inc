    // The playlist combines channels. Sample Lab keeps both sides and their
    // extrema separate, including single-frame transients between draw pixels.
    struct LabPeaks {
        static constexpr size_t block=128;
        std::array<std::vector<WaveformRange>,2> levels;
        static LabPeaks build(const Sample& s){
            LabPeaks result;
            for(int c=0;c<2;++c){
                auto& v=c?s.right:s.left;
                auto& blocks=result.levels[c];
                blocks.resize((v.size()+block-1)/block);
                for(size_t i=0;i<v.size();i++)blocks[i/block].add(v[i]);
            }
            return result;
        }
        WaveformRange query(const Sample& s,int ch,size_t first,size_t end)const{
            auto& data=ch?s.right:s.left;auto& blocks=levels[ch];WaveformRange out;
            end=std::min(end,data.size());
            if(first>=end)return out;
            if(blocks.empty()&&end-first>512){
                // Bounded first paint only. The completion tick replaces this
                // temporary preview with the exact envelope on the UI thread.
                for(size_t i=0;i<64;i++)out.add(data[first+(end-first-1)*i/63]);
                return out;
            }
            if(!blocks.empty()){
                while(first<end&&first%block)out.add(data[first++]);
                for(;first+block<=end;first+=block)out.add(blocks[first/block]);
            }
            while(first<end)out.add(data[first++]);
            return out;
        }
    };
    LabPeaks labPeaks;
    std::future<LabPeaks> labPending;
    std::weak_ptr<Sample> labLoaded,labBuilding,labSource;
    std::array<std::vector<WaveformRange>,2> labPixels;
    double labPixelStart=-1,labPixelSpan=-1;
    int labTrackId=-1;
    bool labZero=false;
    void tickLabWave(){
        if(!labPending.valid()||labPending.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return;
        try{
            auto peaks=labPending.get();
            if(auto sample=labBuilding.lock();sample&&labSource.lock()==sample){
                labLoaded=sample;labPeaks=std::move(peaks);labPixelStart=-1;
            }
        }catch(...){labLoaded=labBuilding;} // retain the bounded preview on allocation failure
        if(mode==4&&window)InvalidateRect(window,nullptr,FALSE);
    }
    void labRefresh(const std::shared_ptr<Sample>& s){
        if(labSource.lock()!=s||labTrackId!=selected){
            if(labTrackId>=0){
                audioSelectA=audioSelectB=audioStart=audioSpan=0;
                activePad=-1;audioAnalysisText.clear();
            }
            labSource=s;labTrackId=selected;labPixelStart=-1;
            if(labLoaded.lock()!=s){labPeaks={};labLoaded.reset();}
        }
        if(!labPending.valid()&&labLoaded.lock()!=s){
            labBuilding=s;
            if(s->left.size()<=128*1024){labPeaks=LabPeaks::build(*s);labLoaded=s;labPixelStart=-1;}
            else try{labPending=std::async(std::launch::async,[s]{return LabPeaks::build(*s);});}
                 catch(...){labLoaded=s;}
        }
    }
    static size_t labSampleFrame(const Sample&s,double time){
        return size_t(std::llround(clamp(time*s.rate,0,double(s.left.size()))));
    }
    static size_t labZeroFrame(const Sample&s,size_t frame,size_t radius){
        if(!frame||frame>=s.left.size()||!radius)return std::min(frame,s.left.size());
        size_t best=frame,first=frame>radius?frame-radius:1,last=std::min(s.left.size()-1,frame+radius);
        double cost=1e20;
        // Score both channels together. A stereo selection must never shift
        // just one channel, even if the two signals have opposite polarity.
        for(size_t i=first;i<=last;i++){
            double left=s.left[i],right=i<s.right.size()?s.right[i]:left;
            double priorL=s.left[i-1],priorR=i<s.right.size()?s.right[i-1]:priorL;
            bool crossingL=priorL*left<=0&&(priorL!=0||left!=0);
            bool crossingR=priorR*right<=0&&(priorR!=0||right!=0);
            if(!crossingL&&!crossingR)continue;
            double value=std::max(std::abs(left),std::abs(right))
                +.18*std::max(std::abs(priorL),std::abs(priorR))
                +.04*std::abs(double(i)-double(frame))/radius;
            if(value<cost){best=i;cost=value;}
        }
        return best;
    }
    double labTimeAt(const Sample&s,float x)const{
        double fraction=clamp((x-audioWave.x)/std::max(1.f,audioWave.w),0,1);
        auto frame=labSampleFrame(s,audioStart+fraction*audioSpan);
        if(labZero){
            size_t radius=(size_t)std::min(.005*s.rate,8.*audioSpan*s.rate/std::max(1.f,audioWave.w));
            frame=labZeroFrame(s,frame,radius);
        }
        return double(frame)/s.rate;
    }
    void dragLabSelection(float x){
        auto sample=editingSample();
        if(!sample||!sample->rate||audioWave.w<=0||selected!=drag.index||labSource.lock()!=sample)return;
        audioSelectB=labTimeAt(*sample,x);InvalidateRect(window,nullptr,FALSE);
    }
    void labEnvelope(Painter&p,const Sample&s){
        int columns=std::max(1,(int)std::ceil(audioWave.w));
        const auto first=labSampleFrame(s,audioStart);
        const auto last=labSampleFrame(s,audioStart+audioSpan);
        const bool detail=last-first<size_t(columns);
        const bool rebuild=labPixelSpan!=audioSpan||labPixelStart!=audioStart||labPixels[0].size()!=size_t(columns);
        auto state=p.g.Save();p.g.SetClip(audioWave.f(),CombineModeIntersect);
        for(int ch=0;ch<2;ch++){
            Color tint=ch?colors[1]:crimson;
            float top=audioWave.y+audioWave.h*ch*.5f,mid=top+audioWave.h*.25f,amp=audioWave.h*.217f;
            p.line(audioWave.x,mid,audioWave.x+audioWave.w,mid,alpha(tint,78));
            auto y=[&](float v){return mid-amp*std::clamp(std::isfinite(v)?v:0.f,-1.f,1.f);};
            auto&data=ch?s.right:s.left;
            if(detail){
                std::vector<PointF> path;
                const double step=audioWave.w/(s.rate*audioSpan);
                for(size_t i=first?first-1:0;i<std::min(last+2,data.size());i++)
                    path.emplace_back(audioWave.x+float((i-audioStart*s.rate)*step),y(data[i]));
                if(path.size()>1){Pen pen(tint,1.35f);p.g.DrawLines(&pen,path.data(),(int)path.size());}
                if(step>=6)for(auto pt:path)p.circle(pt.X,pt.Y,2.1f,textColor);
            }else{
                auto& pixels=labPixels[ch];
                if(rebuild){
                    pixels.resize(columns);
                    size_t from=first;
                    for(int i=0;i<columns;i++){
                        size_t to=first+(last-first)*(i+1)/columns;
                        pixels[i]=labPeaks.query(s,ch,from,to);from=to;
                    }
                }
                std::vector<PointF> shape(columns*2);
                for(int i=0;i<columns;i++){
                    const float x=audioWave.x+i+.5f;
                    shape[i]={x,y(pixels[i].high)-.5f};
                    shape[2*columns-i-1]={x,y(pixels[i].low)+.5f};
                }
                LinearGradientBrush brush(PointF(0,top),PointF(0,top+audioWave.h*.5f),blend(tint,textColor,.26f),blend(tint,panel,.29f));
                p.g.FillPolygon(&brush,shape.data(),(int)shape.size());
            }
        }
        labPixelSpan=audioSpan;labPixelStart=detail?-1:audioStart;
        p.g.Restore(state);
    }
    void labWaveform(Painter&p,const Sample&s,const Track&t){
        const float left=audioWave.x,top=audioWave.y,bottom=top+audioWave.h,right=left+audioWave.w;
        p.fill({left,top-23,audioWave.w,audioWave.h+23},blend(bg,panel,.25f),7);
        p.fill({left,top,audioWave.w,audioWave.h*.5f},alpha(crimson,9));
        p.fill({left,top+audioWave.h*.5f,audioWave.w,audioWave.h*.5f},alpha(colors[1],11));
        auto toX=[&](double time){return left+float((time-audioStart)/audioSpan)*audioWave.w;};
        double target=audioSpan*90/audioWave.w,base=std::pow(10.,std::floor(std::log10(target)));
        double tick=base*(target/base>5?10:target/base>2?5:target/base>1?2:1);
        for(double at=std::ceil(audioStart/tick)*tick;at<audioStart+audioSpan;at+=tick){
            float x=toX(at);p.line(x,top,x,bottom,alpha(lineColor,145));p.line(x,top-5,x,top,muted);
            if(x<right-75)p.text(number(at,std::max(0,int(-std::floor(std::log10(tick)+.0001))))+d(L" s",L" с"),{x+4,top-22,72,17},10,muted,false,0,false);
        }
        p.line(left,top+audioWave.h*.5f,right,top+audioWave.h*.5f,lineColor);
        const bool selection=audioSelectA!=audioSelectB;
        float a=toX(std::min(audioSelectA,audioSelectB)),b=toX(std::max(audioSelectA,audioSelectB));
        float a1=std::max(left,a),b1=std::min(right,b);
        if(selection&&b1>a1)p.fill({a1,top,b1-a1,audioWave.h},alpha(crimson,36));
        labEnvelope(p,s);
        if(selection){
            if(a1>left)p.fill({left,top,std::min(right,a1)-left,audioWave.h},alpha(bg,96));
            if(b1<right)p.fill({std::max(b1,left),top,right-std::max(b1,left),audioWave.h},alpha(bg,96));
        }
        float nextLabel=left+24;
        for(int i=0;i<int(t.slices.size());i++){
            float x=toX(t.slices[i].start);
            if(x<left||x>=right)continue;
            auto tone=activePad==i?textColor:colors[i%5];
            p.line(x,top,x,bottom,alpha(tone,160));
            if(x>=nextLabel&&x+23<right){
                p.fill({x,top+2,22,17},blend(panel,tone,.14f),4);
                p.text(number(i+1),{x,top+2,22,17},10,tone,true,1,false);nextLabel=x+25;
            }
        }
        for(int ch=0;ch<2;ch++){
            float y=top+4+audioWave.h*.5f*ch;
            p.fill({left+5,y,18,16},alpha(bg,214),4);
            p.text(ch?L"R":L"L",{left+5,y,18,16},10,ch?colors[1]:crimson,true,1,false);
        }
        auto edge=[&](float x,float yy){
            if(x<left||x>right)return;
            p.line(x,top,x,bottom,selection?crimson:textColor,1.5f);
            if(selection)p.fill({std::clamp(x-3.5f,left,right-7),yy,7,17},crimson,3);
        };
        edge(a,top+1);if(selection)edge(b,bottom-18);
    }
