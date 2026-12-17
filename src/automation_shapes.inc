    // Automation uses project beats. Shape operations keep the two boundary
    // values so that linear interpolation outside a selected passage is intact.
    enum class EnvelopeShape { Linear=1, Ease, Dip, Swell, Pump, Smooth, Invert, Reverse };
    bool automationHistorySaved=false;
    float automationDownX=0,automationDownY=0;
    std::vector<TempoPoint> automationTempoBefore;
    static void sortTempoEdits(std::vector<TempoPoint>&map){
        auto byBeat=[](auto&a,auto&b){return a.beat<b.beat;};
        if(!std::is_sorted(map.begin(),map.end(),byBeat))std::sort(map.begin(),map.end(),byBeat);
    }
    // TempoMap accepts unordered input. Match its sorted clock without
    // modifying the imported project simply by viewing a lane.
    std::vector<pluto::Point> editorEnvelope()const{
        auto points=automationPoints();
        if(tempoAutomation&&!std::is_sorted(points.begin(),points.end(),[](auto&a,auto&b){return a.beat<b.beat;})){
            if(project.tempoMap.front().beat>0&&std::any_of(project.tempoMap.begin(),project.tempoMap.end(),[](auto&v){return v.beat==0;}))
                points.erase(points.begin());
            std::sort(points.begin(),points.end(),[](auto&a,auto&b){return a.beat<b.beat;});
        }
        return points;
    }
    bool automationCanEdit(){
        if(tempoAutomation)for(auto&t:project.tracks)if(t.frozen){
            notify(d(L"Unfreeze tracks before editing tempo",L"Разморозь дорожки перед изменением темпа"));
            return false;
        }
        return true;
    }
    bool automationHasRange()const{
        return project.rangeEnabled&&project.loopEnd>project.loopStart;
    }
    std::pair<double,double> automationBounds()const{
        double lo=mode==0?viewStart:automationStart,hi=lo+(mode==0?visibleBars*4:automationSpan);
        if(automationHasRange()){lo=project.loopStart;hi=project.loopEnd;}
        return {clamp(lo,0,project.bars*4.),clamp(hi,0,project.bars*4.)};
    }
    std::wstring automationPosition(double beat){
        auto pos=displayClock().musical(beat);
        return number(pos.bar)+L"."+number(pos.beat)+L"."+(pos.tick<100?L"0":L"")+number(pos.tick/10);
    }
    std::wstring automationUnits(float value,bool compact=false)const{
        if(tempoAutomation)return number(tempoViewMin+value*(tempoViewMax-tempoViewMin),compact?0:2)+(compact?L"":L" BPM");
        auto&t=channelConst(selected);
        if(t.automationTarget==1){
            if(std::abs(value-.5f)<.00025f)return compact?L"C":d(L"Center",L"Центр");
            return number(std::abs(2*value-1)*100,compact?0:1)+(value<.5f?d(L" L",L" Л"):d(L" R",L" П"));
        }
        if(t.automationTarget==0&&!compact)
            return value>0?number(20*std::log10(value),2)+d(L" dB",L" дБ"):d(L"−∞ dB",L"−∞ дБ");
        return number(value*100,compact?0:1)+L"%";
    }
    float automationLevel(const std::vector<pluto::Point>&points,double beat){
        if(!tempoAutomation)return points.empty()?automationBaseline():automationAt(points,beat);
        return (float)clamp((displayClock().bpmAt(beat)-tempoViewMin)/(tempoViewMax-tempoViewMin),0,1);
    }
    static bool sameEnvelope(const std::vector<pluto::Point>&a,const std::vector<pluto::Point>&b){
        return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),[](auto&v,auto&w){
            return std::abs(v.beat-w.beat)<1e-9&&v.value==w.value;
        });
    }
    bool commitEnvelope(std::vector<pluto::Point> points,bool gesture=false,double shapeA=-1,double shapeB=-1){
        if(points.size()>(tempoAutomation?2048u:100000u)){
            notify(d(L"Point limit reached. Zoom in or reduce the range.",L"Лимит точек. Увеличь масштаб или сократи диапазон."));
            return false;
        }
        auto remember=[&]{if(!gesture||!automationHistorySaved){history();if(gesture)automationHistorySaved=true;}};
        if(!tempoAutomation){
            if(sameEnvelope(channel(selected).automation,points))return false;
            remember();storeAutomation(std::move(points));return true;
        }
        if(shapeA<0&&sameEnvelope(editorEnvelope(),points)&&!(gesture&&automationTool==2&&drag.extra==9))return false;

        // Imported tempo maps can mix steps and ramps. Only written segments
        // become ramps. Keep untouched BPM values at full double precision.
        auto source=gesture?automationTempoBefore:project.tempoMap;
        sortTempoEdits(source);
        std::vector<TempoPoint> result;result.reserve(points.size());
        for(auto&pt:points){
            auto next=std::lower_bound(source.begin(),source.end(),pt.beat,[](auto&change,double beat){return change.beat<beat;});
            bool existing=next!=source.end()&&std::abs(next->beat-pt.beat)<1e-9;
            double bpm=clamp(tempoViewMin+pt.value*(tempoViewMax-tempoViewMin),10,999);
            bool ramp=true;
            if(existing){
                if(float(clamp((next->bpm-tempoViewMin)/(tempoViewMax-tempoViewMin),0,1))==pt.value)bpm=next->bpm;
                ramp=next->ramp;
            }else if(pt.beat==0&&float(clamp((project.bpm-tempoViewMin)/(tempoViewMax-tempoViewMin),0,1))==pt.value){
                bpm=project.bpm;
                if(!source.empty())ramp=false;
            }
            if(shapeA>=0){
                if(pt.beat==shapeA||pt.beat==shapeB)bpm=displayClock().bpmAt(pt.beat);
                if(pt.beat>=shapeA&&pt.beat<shapeB)ramp=true;
                if(pt.beat==shapeB&&!existing)ramp=next!=source.begin()&&(next-1)->ramp;
            }else if(gesture&&drag.extra!=10&&automationTool==2){
                double a=automationAnchorBeat,b=automationLastBeat;
                if(!(GetKeyState(VK_MENU)&0x8000)){
                    a=std::round(a/automationGrid)*automationGrid;b=std::round(b/automationGrid)*automationGrid;
                }
                if(pt.beat>=std::min(a,b)&&pt.beat<std::max(a,b))ramp=true;
            }
            result.push_back({pt.beat,bpm,ramp});
        }
        if(result.size()==project.tempoMap.size()&&std::equal(result.begin(),result.end(),project.tempoMap.begin(),
            [](auto&a,auto&b){return a.bpm==b.bpm&&a.ramp==b.ramp&&a.beat==b.beat;}))return false;
        remember();project.tempoMap=std::move(result);
        if(!project.tempoMap.empty()&&project.tempoMap.front().beat==0)project.bpm=project.tempoMap.front().bpm;
        changed();return true;
    }
    void applyAutomationShape(EnvelopeShape shape){
        if(!automationCanEdit())return;
        const auto bounds=automationBounds();
        const double a=bounds.first,b=bounds.second,span=b-a;if(span<.001)return;
        auto src=editorEnvelope();
        const float left=automationLevel(src,a),right=automationLevel(src,b);
        std::vector<pluto::Point> dst;dst.reserve(src.size()+64);
        for(auto&pt:src)if(pt.beat<a)dst.push_back(pt);
        dst.push_back({a,left});
        auto add=[&](double beat,double value){
            if(beat>dst.back().beat+1e-9&&beat<b-1e-9)dst.push_back({beat,(float)clamp(value,0,1)});
        };
        if(shape==EnvelopeShape::Reverse||shape==EnvelopeShape::Invert||shape==EnvelopeShape::Smooth){
            if(shape==EnvelopeShape::Reverse){
                for(auto it=src.rbegin();it!=src.rend();++it)if(it->beat>a&&it->beat<b)add(a+(b-it->beat),it->value);
            }else for(size_t i=0;i<src.size();++i){
                auto&pt=src[i];if(pt.beat<=a||pt.beat>=b)continue;
                double v=pt.value;
                if(shape==EnvelopeShape::Smooth){
                    // Evaluate the neighbouring line at the point's actual
                    // time, rather than assuming equally spaced automation.
                    auto prev=i&&src[i-1].beat>a?src[i-1]:pluto::Point{a,left};
                    auto next=i+1<src.size()&&src[i+1].beat<b?src[i+1]:pluto::Point{b,right};
                    double t=(pt.beat-prev.beat)/std::max(1e-9,next.beat-prev.beat);
                    v=.5*(pt.value+prev.value+(next.value-prev.value)*t);
                }else v=1-v;
                add(pt.beat,v);
            }
            if(dst.back().beat==a){notify(d(L"No interior points in this range",L"Внутри диапазона нет точек"));return;}
        }else if(shape==EnvelopeShape::Pump){
            // One dip per quarter note. Cap the count before allocating.
            if(span>1024||tempoAutomation){notify(d(L"Select up to 256 bars of channel automation",L"Выдели до 256 тактов автоматизации канала"));return;}
            for(double beat=a;beat<b-1e-9;beat+=1){
                const double width=std::min(1.,b-beat);
                for(double phase:{.025,.10,.25,.5,.75,1.}){
                    double x=beat+phase*width;
                    double v=left+(right-left)*((x-a)/span);
                    add(x,v*(1-.83*std::pow((1-phase)/.975,3)));
                }
            }
        }else if(shape!=EnvelopeShape::Linear){
            for(int i=1;i<32;++i){
                double t=i/32.,s=t*t*(3-2*t);
                double v=left+(right-left)*s;
                if(shape!=EnvelopeShape::Ease){
                    double amount=std::sin(3.141592653589793*t);
                    double aim=shape==EnvelopeShape::Swell?1:0;
                    if(tempoAutomation)aim=v+(aim>0?6.:-6.)/(tempoViewMax-tempoViewMin);
                    v+=(aim-v)*amount*amount;
                }
                add(a+t*span,v);
            }
        }
        dst.push_back({b,right});
        for(auto&pt:src)if(pt.beat>b)dst.push_back(pt);
        if(commitEnvelope(std::move(dst),false,a,b)){
            automationPoint=-1;
            notify(d(L"Automation updated   ",L"Автоматизация изменена   ")+automationPosition(a)+L"  —  "+automationPosition(b));
        }
    }
    void automationShapeMenu(){
        if(!automationCanEdit())return;
        if(mode==7)normalizeAutomationView();
        auto [a,b]=automationBounds();
        HMENU menu=CreatePopupMenu();
        auto heading=(automationHasRange()?d(L"Playlist range",L"Диапазон плейлиста"):d(L"Visible range",L"Видимая область"))+L"    "+automationPosition(a)+L"  —  "+automationPosition(b);
        AppendMenuW(menu,MF_STRING|MF_GRAYED,0,heading.c_str());
        auto option=[&](EnvelopeShape shape,const wchar_t*en,const wchar_t*ru){
            AppendMenuW(menu,MF_STRING,int(shape),ui::language?ru:en);
        };
        option(EnvelopeShape::Linear,L"Straight line",L"Прямая");
        option(EnvelopeShape::Ease,L"Smooth S-curve",L"Плавная S-кривая");
        option(EnvelopeShape::Dip,tempoAutomation?L"Slow down 6 BPM":L"Dip",tempoAutomation?L"Замедление на 6 BPM":L"Спад");
        option(EnvelopeShape::Swell,tempoAutomation?L"Speed up 6 BPM":L"Swell",tempoAutomation?L"Ускорение на 6 BPM":L"Подъём");
        if(!tempoAutomation&&channel(selected).automationTarget==0)option(EnvelopeShape::Pump,L"Duck every beat",L"Приглушить на каждой доле");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        option(EnvelopeShape::Smooth,L"Smooth interior points",L"Сгладить внутренние точки");
        option(EnvelopeShape::Invert,L"Invert interior values",L"Инвертировать значения внутри");
        option(EnvelopeShape::Reverse,L"Reverse interior points",L"Развернуть точки внутри");
        POINT pt{};GetCursorPos(&pt);
        int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);
        DestroyMenu(menu);
        if(id>=1&&id<=int(EnvelopeShape::Reverse))applyAutomationShape(EnvelopeShape(id));
    }
    bool automationAction(Hit h){
        if(h.action==AutoShapes){automationShapeMenu();return true;}
        if(h.action==AutoQuantize){
            if(!automationCanEdit()||automationStrength<=0)return true;
            auto pts=quantizeAutomation(editorEnvelope(),automationGrid,automationStrength,project.bars*4.);
            if(commitEnvelope(std::move(pts))){
                automationPoint=-1;notify(d(L"Quantized",L"Квантизация")+L"   "+number(automationStrength*100)+L"%");
            }
            return true;
        }
        if(h.action==ClearAuto){
            if(!automationCanEdit())return true;
            if(tempoAutomation?project.tempoMap.empty():channel(selected).automation.empty())return true;
        }
        return false;
    }
