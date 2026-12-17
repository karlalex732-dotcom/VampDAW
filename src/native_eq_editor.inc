namespace {
constexpr COLORREF eqColors[]={RGB(251,156,111),RGB(255,157,173),RGB(205,176,255),RGB(122,193,253),RGB(111,237,222),RGB(181,227,144),RGB(255,206,123)};
constexpr COLORREF eqPhosphor=RGB(110,255,225),eqLegend=RGB(186,222,214),eqBrass=RGB(243,182,104),eqIvory=RGB(249,243,227);
const wchar_t*eqTypes[]={L"Bell",L"Low shelf",L"High shelf",L"High-pass",L"Low-pass",L"Band-pass",L"Notch",L"Off"};
const wchar_t*eqNamesRu[]={L"Колокол",L"НЧ-полка",L"ВЧ-полка",L"Срез НЧ",L"Срез ВЧ",L"Полосовой",L"Режектор",L"Выкл."};
struct EqLayout {
    int w,h;RECT graph;int bandY,detailY,outputY,diameter,buttonHeight;
    EqLayout(int width,int height):w(width),h(height){
        diameter=(int)clamp(std::min((height-310)/4.,(width-44)/6.-53.),42,85);
        buttonHeight=h<560?27:33;
        detailY=outputY=h-41-(diameter+48);
        bandY=detailY-buttonHeight-6;
        // Keep the full circle selectable even at 20 Hz / 20 kHz and ±18 dB.
        graph={68,172,w-68,bandY-43};
    }
    double frequency(int x)const{return 20*std::pow(1000.,clamp((x-graph.left)/double(std::max<LONG>(1,graph.right-graph.left)),0,1));}
    int x(double hz)const{return graph.left+(int)std::lround(std::log(clamp(hz,20,20000)/20)/std::log(1000.)*(graph.right-graph.left));}
    float curveY(double db)const{return graph.top+float((18-clamp(db,-18,18))/36*(graph.bottom-graph.top));}
    int y(double db)const{return (int)std::lround(curveY(db));}
    RECT cell(int i)const{return{23+(w-46)*i/6+2,detailY,23+(w-46)*(i+1)/6-2,h-41};}
    RECT detail(int column)const{return cell(column);}
    RECT output(int column)const{return cell(column+4);}
    RECT tab(int band)const{return{23+band*(w-46)/7+3,bandY,23+(band+1)*(w-46)/7-3,bandY+buttonHeight};}
    RECT spectrum()const{return {w-319,134,w-185,157};}
    RECT source()const{return {w-178,134,w-39,157};}
    RECT targets()const{return{graph.left-12,graph.top-12,graph.right+13,graph.bottom+13};}
};
bool inEqRect(RECT r,int x,int y){return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;}
double eqValue(const NativeEffect&fx,int id){return fx.spec().parameters[id].value(fx.values[id].load(std::memory_order_relaxed));}
int eqMode(const NativeEffect&fx,int band){return (int)eqValue(fx,23+band);}
struct EqHandle {int x,y,anchorX,anchorY;};
std::array<EqHandle,7> eqHandles(const NativeEffect&fx,const EqLayout&z){
    // Keep x exact whenever possible. A short leader identifies the actual
    // value. Selection does not reorder the stack, and hit-testing shares
    // the same layout as painting.
    std::array<EqHandle,7> result{};
    for(int band=0;band<7;band++){
        int base=eqBandBase(band);
        auto&handle=result[band];handle.x=handle.anchorX=z.x(eqValue(fx,base));
        handle.y=handle.anchorY=z.y(eqMode(fx,band)>=3?0:eqValue(fx,base+1));
        auto place=[&](int x,int y){
            if(x<z.graph.left||x>z.graph.right||y<z.graph.top||y>z.graph.bottom)return false;
            for(int i=0;i<band;i++){
                double dx=x-result[i].x,dy=y-result[i].y;
                if(dx*dx+dy*dy<21*21)return false;
            }
            handle.x=x;handle.y=y;return true;
        };
        if(place(handle.x,handle.y))continue;
        const int x=handle.anchorX,y=handle.anchorY;
        for(int d=1;d<=252;d++){
            if(place(x,y-d)||place(x,y+d))break;
            // A compact window may not fit seven labels in one column.
            if(d>=42&&(place(x-d/2,y)||place(x+d/2,y)))break;
        }
    }
    return result;
}
int eqPointBand(const NativeEffect&fx,const EqLayout&z,int x,int y,bool nearOnly=false){
    double best=nearOnly?24*24:1e20;int result=-1;
    const auto handles=eqHandles(fx,z);
    for(int n=0;n<7;n++){
        int band=(fx.eqSelected+n)%7;
        double dx=x-handles[band].x,dy=y-handles[band].y,distance=dx*dx+dy*dy;
        if(distance<best){best=distance;result=band;}
    }
    return result;
}
int eqParameterAt(const NativeEffect&fx,const EqLayout&z,int x,int y){
    int base=eqBandBase(fx.eqSelected);for(int i=0;i<3;i++)if(inEqRect(z.detail(i),x,y))return base+i;
    if(inEqRect(z.output(0),x,y))return 18;if(inEqRect(z.output(1),x,y))return 19;return -1;
}

Gdiplus::Color eqColor(int a,COLORREF c){
    return Gdiplus::Color((BYTE)a,GetRValue(c),GetGValue(c),GetBValue(c));
}
void eqBezel(Gdiplus::Graphics&g,RECT r,float radius,COLORREF top,COLORREF bottom,COLORREF edge){
    using namespace Gdiplus;
    if(r.right<=r.left+1||r.bottom<=r.top+1)return;
    GraphicsPath path;
    ui::buttonPath(path,RectF(r.left+.5f,r.top+.5f,float(r.right-r.left)-1,float(r.bottom-r.top)-1),radius);
    LinearGradientBrush body(PointF(float(r.left),float(r.top)),PointF(float(r.left),float(r.bottom)),eqColor(255,top),eqColor(255,bottom));
    Pen rim(eqColor(255,edge),1.f);g.FillPath(&body,&path);g.DrawPath(&rim,&path);
}
void eqBolt(Gdiplus::Graphics&g,float x,float y){
    using namespace Gdiplus;
    SolidBrush hole(eqColor(255,RGB(3,8,11)));g.FillEllipse(&hole,x-5,y-4,10.f,10.f);
    LinearGradientBrush brass(PointF(x-2,y-4),PointF(x+1,y+4),eqColor(255,RGB(243,208,166)),eqColor(255,RGB(64,43,32)));
    g.FillEllipse(&brass,x-3.5f,y-3.5f,7.f,7.f);
    Pen slit(eqColor(255,RGB(16,19,21)),1.5f);g.DrawLine(&slit,x-2,y+1,x+2,y-1);
}
void eqLabel(HDC dc,const std::wstring&text,RECT r,COLORREF c,UINT align=DT_CENTER){
    if(r.right<=r.left||r.bottom<=r.top)return;
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);DrawTextW(dc,text.c_str(),(int)text.size(),&r,align|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
}
struct EqFont {
    HDC dc;HFONT face;HGDIOBJ old;
    EqFont(HDC context,int px,bool bold=false):dc(context){
        face=CreateFontW(-px,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,ui::InterfaceFont);
        old=SelectObject(dc,face?face:ui::nativeFont());
    }
    ~EqFont(){SelectObject(dc,old);if(face)DeleteObject(face);}
};
std::wstring eqHz(double hz,bool compact=false){
    return hz>=1000&&compact?numberFx(hz/1000.,hz>=10000?1:2)+L" kHz":numberFx(hz,compact||hz>=1000?0:1)+L" Hz";
}
std::wstring eqDb(double db,int places=1){
    return (db>.0001?L"+":L"")+numberFx(db,places)+L" dB";
}
void eqScope(NativeEffect&fx,HDC dc,const EqLayout&z){
    using namespace Gdiplus;
    const auto tone=eqColors[fx.eqSelected];
    const int left=z.graph.left,right=z.graph.right,top=z.graph.top,bottom=z.graph.bottom;
    const float span=float(right-left),height=float(bottom-top);
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    eqBezel(g,{16,125,z.w-16,z.bandY-5},17,RGB(49,62,77),RGB(25,33,45),RGB(145,111,85));
    eqBezel(g,{21,129,z.w-21,z.bandY-9},14,RGB(3,9,13),RGB(7,18,24),RGB(7,14,21));
    eqBezel(g,{27,132,z.w-27,z.bandY-12},11,RGB(5,16,19),RGB(8,24,27),RGB(32,55,61));
    for(int x:{25,z.w-25})for(int y:{136,z.bandY-16})eqBolt(g,(float)x,(float)y);
    RectF graph((float)left,(float)top,span,height);
    LinearGradientBrush screen(PointF(0.f,(float)top),PointF(0.f,(float)bottom),eqColor(255,RGB(8,29,33)),eqColor(255,RGB(7,23,29)));
    g.FillRectangle(&screen,graph);
    auto saved=g.Save();g.SetClip(graph,CombineModeIntersect);
    Pen scan(eqColor(12,eqPhosphor),.7f);
    for(int y=top+1;y<bottom;y+=4)g.DrawLine(&scan,left,y,right,y);
    Pen minorGrid(eqColor(27,eqPhosphor)),majorGrid(eqColor(62,eqPhosphor)),zero(eqColor(107,eqPhosphor),1.25f);
    for(int decade:{10,100,1000,10000})for(int i=1;i<=9;i++){
        int hz=i*decade;if(hz<20||hz>20000)continue;
        int x=z.x(hz);g.DrawLine(i==1||i==2||i==5?&majorGrid:&minorGrid,x,top,x,bottom);
    }
    for(int db=-18;db<=18;db+=3){
        int y=z.y(db);g.DrawLine(!db?&zero:db%6?&minorGrid:&majorGrid,left,y,right,y);
    }
    if(fx.analyzerEnabled&&fx.eqAnalysis){
        auto head=fx.eqAnalysis->head.load(std::memory_order_acquire);
        if(head!=fx.eqSpectrumHead&&GetTickCount64()-fx.eqSpectrumTime>=30){fx.eqSpectrumTime=GetTickCount64();
            std::array<std::complex<double>,4096>signal,signalR;
            auto&ring=fx.analyzerPre?fx.eqAnalysis->input:fx.eqAnalysis->output;
            auto&rightRing=fx.analyzerPre?fx.eqAnalysis->inputR:fx.eqAnalysis->outputR;
            static const auto window=[](){
                std::array<double,4096> factors{};
                for(size_t n=0;n<factors.size();n++)factors[n]=.5-.5*std::cos(6.283185307179586*n/4095);
                return factors;
            }();
            for(size_t n=0;n<signal.size();n++){
                signal[n]=ring[(head+n)%4096].load(std::memory_order_relaxed)*window[n];
                signalR[n]=rightRing[(head+n)%4096].load(std::memory_order_relaxed)*window[n];
            }
            fftFx(signal);fftFx(signalR);
            for(int i=0;i<512;i++){
                double hz=20*std::pow(1000.,i/511.);double bin=clamp(hz/fx.rate*4096,1,2047);int a=(int)bin,b=std::min(2047,a+1);double fraction=bin-a;
                double magnitude=(std::sqrt((std::norm(signal[a])+std::norm(signalR[a]))*.5)*(1-fraction)+std::sqrt((std::norm(signal[b])+std::norm(signalR[b]))*.5)*fraction)/1024.;
                float value=(float)clamp(20*std::log10(std::max(1e-8,magnitude)),-96,0);
                fx.eqSpectrum[i]=fx.eqSpectrumHead==~uint64_t(0)?value:std::max(value,fx.eqSpectrum[i]*.7f+value*.3f);
            }fx.eqSpectrumHead=head;
        }

        if(fx.eqSpectrumHead!=~uint64_t(0)){
            std::array<PointF,512> trace;
            for(int i=0;i<512;i++)trace[i]=PointF(left+i/511.f*span,bottom-(fx.eqSpectrum[i]+96)/96*height);
            GraphicsPath shape;shape.AddLines(trace.data(),512);
            shape.AddLine(trace.back(),PointF(float(right),float(bottom)));
            shape.AddLine(PointF(float(right),float(bottom)),PointF(float(left),float(bottom)));shape.CloseFigure();
            LinearGradientBrush spectrum(PointF(0.f,float(top)),PointF(0.f,float(bottom)),eqColor(120,eqPhosphor),eqColor(12,eqPhosphor));
            g.FillPath(&spectrum,&shape);Pen outline(eqColor(172,eqPhosphor),1.1f);g.DrawLines(&outline,trace.data(),512);
        }
    }
    bool curveDirty=fx.eqCurveRate!=fx.rate||fx.eqCurveSelected!=fx.eqSelected;
    for(size_t i=0;i<fx.eqCurveParameters.size();i++){
        const auto n=fx.values[i].load(std::memory_order_relaxed);
        curveDirty|=fx.eqCurveParameters[i]!=n;
        fx.eqCurveParameters[i]=n;
    }
    if(curveDirty){
        fx.eqCurveRate=fx.rate;fx.eqCurveSelected=fx.eqSelected;
        const auto&params=fx.spec().parameters;
        auto value=[&](int i){return params[i].value(fx.eqCurveParameters[i]);};
        std::array<NativeBiquad,7>filters;
        for(int band=0;band<7;band++){
            int base=eqBandBase(band);
            filters[band].set(eqFilterType(int(value(23+band))),value(base),value(base+2),value(base+1),fx.rate);
        }
        double wet=value(18)*.01,output=std::pow(10.,value(19)/20.);
        auto db=[](const std::complex<double>&v){return float(20*std::log10(std::max(1e-12,std::abs(v))));};
        for(int i=0;i<800;i++){
            const double hz=20*std::pow(1000.,i/799.);
            std::complex<double>response=1.;
            for(int j=0;j<7;j++){
                const auto band=filters[j].response(hz,fx.rate);
                if(j==fx.eqSelected)fx.eqBandDb[i]=db(band);
                response*=band;
            }
            fx.eqTotalDb[i]=db(((1-wet)+wet*response)*output);
        }
    }
    std::array<PointF,800> total,selected;
    for(int i=0;i<800;i++){
        float x=left+i/799.f*span;
        total[i]=PointF(x,z.curveY(fx.eqTotalDb[i]));
        selected[i]=PointF(x,z.curveY(fx.eqBandDb[i]));
    }
    GraphicsPath fill;fill.AddLines(selected.data(),800);
    fill.AddLine(selected.back(),PointF(float(right),z.curveY(0)));
    fill.AddLine(PointF(float(right),z.curveY(0)),PointF(float(left),z.curveY(0)));fill.CloseFigure();
    SolidBrush wash(eqColor(42,tone));g.FillPath(&wash,&fill);
    Pen bandPen(eqColor(190,tone),1.25f),halo(eqColor(24,eqPhosphor),10.f),glow(eqColor(50,eqPhosphor),5.f),curve(eqColor(255,eqPhosphor),2.15f);
    g.DrawLines(&bandPen,selected.data(),800);
    g.DrawLines(&halo,total.data(),800);g.DrawLines(&glow,total.data(),800);g.DrawLines(&curve,total.data(),800);
    Pen guide(eqColor(135,tone),1.f);guide.SetDashStyle(DashStyleDot);
    int sx=z.x(eqValue(fx,eqBandBase(fx.eqSelected)));g.DrawLine(&guide,sx,top,sx,bottom);
    g.Restore(saved);
    Pen scale(eqColor(180,eqLegend));for(int db=-18;db<=18;db+=3){
        int y=z.y(db);g.DrawLine(&scale,left-(db%6?3:6),y,left-1,y);
    }
    for(int hz:{20,50,100,200,500,1000,2000,5000,10000,20000}){
        int x=z.x(hz);g.DrawLine(&scale,x,bottom,x,bottom+4);
    }
}
void eqPoint(NativeEffect&fx,HDC dc,const EqHandle&handle,int band){
    using namespace Gdiplus;
    const int mode=eqMode(fx,band),x=handle.x,y=handle.y;
    const auto c=eqColors[band];const bool chosen=band==fx.eqSelected;
    {
        Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
        if(chosen){
            SolidBrush glow(eqColor(55,c));g.FillEllipse(&glow,x-15.f,y-15.f,30.f,30.f);
            Pen ring(eqColor(235,c),1.3f);g.DrawEllipse(&ring,x-13.f,y-13.f,26.f,26.f);
        }
        SolidBrush face(eqColor(255,mode==7?RGB(25,41,46):chosen?c:ui::buttonMix(c,RGB(14,24,29),.72f)));
        Pen border(eqColor(255,mode==7?RGB(98,119,124):c),1.25f);
        g.FillEllipse(&face,x-9.f,y-9.f,18.f,18.f);g.DrawEllipse(&border,x-9.f,y-9.f,18.f,18.f);
    }
    eqLabel(dc,std::to_wstring(band+1),{x-8,y-9,x+9,y+9},mode==7?eqLegend:chosen?RGB(12,21,26):c);
}
void eqKey(HDC dc,RECT r,bool active,bool hot,COLORREF tint){
    using namespace Gdiplus;
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    eqBezel(g,{r.left-1,r.top-1,r.right+1,r.bottom+2},6,RGB(2,7,10),RGB(4,8,11),RGB(3,8,13));
    COLORREF top=RGB(42,54,67),base=RGB(16,24,33);
    if(active||hot){
        top=ui::buttonMix(top,tint,active?.37f:.15f);
        base=ui::buttonMix(base,tint,active?.13f:.06f);
    }
    eqBezel(g,r,5,top,base,active||hot?tint:RGB(92,105,114));
    Pen rim(eqColor(active?175:55,eqIvory));g.DrawLine(&rim,int(r.left+5),int(r.top+1),int(r.right-5),int(r.top+1));
}
void eqFilterIcon(HDC dc,RECT r,int mode,COLORREF tone){
    using namespace Gdiplus;
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    float x=(r.left+r.right)*.5f,y=(r.top+r.bottom)*.5f;
    float w=std::min(35.f,float(r.right-r.left)*.32f),h=std::min(16.f,float(r.bottom-r.top)*.26f);
    Pen baseline(eqColor(58,eqLegend));g.DrawLine(&baseline,x-w,y,x+w,y);
    std::array<PointF,49> pts;
    for(int i=0;i<49;i++){
        float t=(i-24)/24.f,bell=std::exp(-7.f*t*t),s=std::tanh(t*4);
        const float levels[]={bell,(1-s)*.5f,(1+s)*.5f,(s-1)*.5f,(-s-1)*.5f,bell-1,-bell,0};
        pts[i]=PointF(x+t*w,y-levels[mode]*h);
    }
    Pen trace(eqColor(255,tone),2.f),glow(eqColor(32,tone),6.f);
    g.DrawLines(&glow,pts.data(),49);g.DrawLines(&trace,pts.data(),49);
    Pen menu(eqColor(215,eqIvory),1.25f);
    const PointF arrow[]={{r.right-16.f,r.top+8.f},{r.right-12.f,r.top+11.5f},{r.right-8.f,r.top+8.f}};
    g.DrawLines(&menu,arrow,3);
}
void eqControls(NativeEffect&fx,HDC dc,const EqLayout&z){
    using namespace Gdiplus;
    const auto tone=eqColors[fx.eqSelected];
    const int base=eqBandBase(fx.eqSelected),mode=eqMode(fx,fx.eqSelected);
    const bool ru=ui::language!=0;
    auto hot=[&](RECT r){return EqualRect(&r,&fx.hoverRect)&&fx.hoverGlow.value>.01f;};
    {
        EqFont font(dc,z.w<815?12:13,true);
        const auto analyzer=z.spectrum(),source=z.source();
        eqKey(dc,analyzer,fx.analyzerEnabled,hot(analyzer),eqPhosphor);
        eqKey(dc,source,fx.analyzerPre,hot(source),eqBrass);
        eqLabel(dc,ru?(fx.analyzerEnabled?L"СПЕКТР   ВКЛ":L"СПЕКТР   ВЫКЛ"):(fx.analyzerEnabled?L"SPECTRUM   ON":L"SPECTRUM   OFF"),
            analyzer,fx.analyzerEnabled?eqPhosphor:eqLegend);
        eqLabel(dc,ru?(fx.analyzerPre?L"ДО  /  ВХОД":L"ПОСЛЕ  /  ВЫХОД"):(fx.analyzerPre?L"PRE  /  INPUT":L"POST  /  OUTPUT"),source,fx.analyzerPre?eqBrass:eqIvory);
        std::wstring summary=std::wstring(ru?L"ПОЛОСА  ":L"BAND  ")+std::to_wstring(fx.eqSelected+1)+L"    /    "+eqHz(eqValue(fx,base),true);
        if(mode<3)summary+=L"    /    "+eqDb(eqValue(fx,base+1));
        if(z.w>=850)summary+=L"    /    Q "+numberFx(eqValue(fx,base+2),2);
        eqLabel(dc,summary,{z.graph.left,134,analyzer.left-8,157},tone,DT_LEFT);
        for(int band=0;band<7;band++){
            const int id=eqBandBase(band),type=eqMode(fx,band);
            auto r=z.tab(band);bool chosen=fx.eqSelected==band;
            COLORREF c=type==7?RGB(144,155,158):eqColors[band];
            eqKey(dc,r,chosen,hot(r),c);
            const int cy=(r.top+r.bottom)/2;
            {
                Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
                SolidBrush light(eqColor(255,c)),halo(eqColor(chosen?64:24,c));
                g.FillEllipse(&halo,r.left+5.f,cy-6.f,12.f,12.f);g.FillEllipse(&light,r.left+8.f,cy-3.f,6.f,6.f);
            }
            eqLabel(dc,std::to_wstring(band+1),{r.left+16,r.top,r.left+31,r.bottom},c);
            std::wstring value=type==7?(ru?L"ВЫКЛ":L"OFF"):type>=3?eqHz(eqValue(fx,id),true):eqDb(eqValue(fx,id+1));
            if(r.right-r.left<114&&type>=3&&type!=7){
                double hz=eqValue(fx,id);value=hz>=1000?numberFx(hz/1000.,1)+L"k":numberFx(hz,0)+L" Hz";
            }
            if(r.right-r.left<100&&type<3)value=numberFx(eqValue(fx,id+1),1);
            eqLabel(dc,value,{r.left+29,r.top,r.right-2,r.bottom},chosen?eqIvory:type==7?c:eqLegend);
        }
    }
    {
        Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
        eqBezel(g,{16,z.detailY-1,z.w-16,z.h-36},10,ui::buttonMix(background,RGB(59,73,90),.50f),ui::buttonMix(background,RGB(19,29,39),.72f),RGB(75,90,104));
        for(int i=1;i<6;i++){
            int x=int(z.cell(i).left-2);
            Pen edge(eqColor(140,eqBrass)),shadow(eqColor(175,RGB(5,9,13)));
            g.DrawLine(&shadow,x+1,z.detailY+12,x+1,z.h-48);
            g.DrawLine(&edge,x,z.detailY+12,x,z.h-48);
        }
        for(int x:{25,z.w-25})for(int y:{z.detailY+9,z.h-45})eqBolt(g,float(x),float(y));
    }
    const wchar_t*en[]={L"FREQUENCY",L"GAIN",L"Q",L"FILTER",L"MIX",L"OUTPUT"};
    const wchar_t*ruLabels[]={L"ЧАСТОТА",L"УСИЛЕНИЕ",L"Q",L"ФИЛЬТР",L"СМЕСЬ",L"ВЫХОД"};
    const wchar_t*scale[][2]={{L"20",L"20k"},{L"-18",L"+18"},{L"0.2",L"12"},{L"",L""},{L"0",L"100"},{L"-24",L"+12"}};
    const wchar_t*marks[][2]={{L"80",L"5k"},{L"-11",L"+11"},{L".45",L"5.3"},{L"",L""},{L"20",L"80"},{L"-17",L"+5"}};
    for(int i=0;i<6;i++){
        RECT r=z.cell(i);
        int x=(r.left+r.right)/2,cy=r.top+z.diameter/2+3;
        int id=i<3?base+i:i==4?18:19;
        bool active=hot(r)||(i!=3&&fx.drag==id)||(fx.eqDragging&&i<2);
        int half=std::min(60,int(r.right-r.left)/2-8);
        RECT label{x-half,r.bottom-42,x+half,r.bottom-23};
        RECT readout{x-half+2,r.bottom-22,x+half-2,r.bottom+1};
        const auto led=i==3?tone:i==1&&mode>=3?eqLegend:eqPhosphor;
        if(i!=3){
            RECT dial{x-z.diameter/2,r.top+3,x-z.diameter/2+z.diameter,r.top+3+z.diameter};
            orbitDial(dc,dial,fx.values[id].load(),i<3?tone:eqBrass,i==1,active);
            EqFont font(dc,z.w<800?10:11);
            int lowY=cy+z.diameter*31/100;
            eqLabel(dc,scale[i][0],{r.left,lowY-8,dial.left+6,lowY+7},eqIvory);
            eqLabel(dc,scale[i][1],{dial.right-6,lowY-8,r.right,lowY+7},eqIvory);
            if(z.diameter>=66){
                int highY=cy-z.diameter/12;
                eqLabel(dc,marks[i][0],{r.left,highY-8,dial.left+1,highY+7},eqIvory);
                eqLabel(dc,marks[i][1],{dial.right-1,highY-8,r.right,highY+7},eqIvory);
            }
        }else{
            int inset=std::max(5,int(r.right-r.left-112)/2);
            RECT key{r.left+inset,r.top+8,r.right-inset,label.top-5};
            eqKey(dc,key,true,active,tone);eqFilterIcon(dc,key,mode,tone);
        }
        {
            Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
            eqBezel(g,label,4,RGB(38,43,48),RGB(8,11,15),RGB(73,80,87));
            eqBezel(g,readout,5,RGB(2,10,14),RGB(5,24,27),active?tone:RGB(63,84,93));
        }
        {EqFont font(dc,11,true);eqLabel(dc,ru?ruLabels[i]:en[i],label,eqIvory);}
        std::wstring value;
        if(i==3)value=ru?eqNamesRu[mode]:eqTypes[mode];
        else{
            double v=eqValue(fx,id);
            if(i==0)value=eqHz(v,z.w<850);
            else if(i==1||i==5)value=eqDb(v,2);
            else if(i==2)value=numberFx(v,3);
            else value=numberFx(v,1)+L" %";
        }
        {EqFont font(dc,z.w<825?12:14,true);eqLabel(dc,value,readout,led);}
    }
}
void paintEqualizer(NativeEffect&fx,HDC dc,int width,int height){
    EqLayout z(width,height);
    if(z.graph.right-z.graph.left<180||z.graph.bottom-z.graph.top<40)return;
    eqScope(fx,dc,z);
    {
        EqFont font(dc,11);
        int step=z.graph.bottom-z.graph.top<115?12:6;
        for(int db=-18;db<=18;db+=6){
            if(step==12&&db!=0&&std::abs(db)!=12)continue;
            int y=z.y(db);
            eqLabel(dc,(db>0?L"+":L"")+std::to_wstring(db),{30,y-8,z.graph.left-8,y+8},eqLegend,DT_RIGHT);
        }
        if(fx.analyzerEnabled)for(int db=-12;db>=-84;db-=24){
            int y=z.graph.bottom-(db+96)*(z.graph.bottom-z.graph.top)/96;
            eqLabel(dc,std::to_wstring(db),{z.graph.right+8,y-8,width-29,y+8},eqLegend,DT_LEFT);
        }
        for(int hz:{20,50,100,200,500,1000,2000,5000,10000,20000}){
            int x=z.x(hz);
            eqLabel(dc,hz>=1000?std::to_wstring(hz/1000)+L"k":std::to_wstring(hz),{x-21,z.graph.bottom+13,x+21,z.graph.bottom+29},eqLegend);
        }
    }
    const auto handles=eqHandles(fx,z);
    {
        Gdiplus::Graphics g(dc);
        for(int i=0;i<7;i++){
            auto h=handles[i];if(h.anchorX==h.x&&h.anchorY==h.y)continue;
            Gdiplus::Pen leader(eqColor(195,eqColors[i]),1.2f);
            Gdiplus::SolidBrush dot(eqColor(235,eqColors[i]));
            g.DrawLine(&leader,h.anchorX,h.anchorY,h.x,h.y);
            g.FillEllipse(&dot,h.anchorX-2.f,h.anchorY-2.f,4.f,4.f);
        }
    }
    {
        EqFont font(dc,12,true);
        for(int i=1;i<=7;i++){int band=(fx.eqSelected+i)%7;eqPoint(fx,dc,handles[band],band);}
    }
    eqControls(fx,dc,z);
}
void eqBandMenu(NativeEffect&fx,HWND window){
    HMENU menu=CreatePopupMenu();int mode=eqMode(fx,fx.eqSelected);
    for(int i=0;i<8;i++)AppendMenuW(menu,MF_STRING|(mode==i?MF_CHECKED:0),100+i,ui::translate(eqTypes[i]).c_str());
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);const wchar_t*exact[]={L"Frequency…",L"Gain…",L"Bandwidth / Q…",L"Reset band"};for(int i=0;i<4;i++)AppendMenuW(menu,MF_STRING,200+i,ui::translate(exact[i]).c_str());
    POINT point;GetCursorPos(&point);int command=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);
    if(command>=100&&command<108)fx.set(23+fx.eqSelected,fx.spec().parameters[23+fx.eqSelected].normalized(command-100),true);
    int base=eqBandBase(fx.eqSelected);if(command==203){for(int i=0;i<3;i++){auto&p=fx.spec().parameters[base+i];fx.set(base+i,p.normalized(p.initial),true);}fx.set(23+fx.eqSelected,0,true);}
    if(command>=200&&command<203){int id=base+command-200;auto&p=fx.spec().parameters[id];auto value=TextPrompt::show(window,ui::translate(pluto::wide(p.name))+L" / "+pluto::wide(p.unit),numberFx(eqValue(fx,id),4));if(value)try{std::replace(value->begin(),value->end(),L',',L'.');std::wistringstream input(*value);input.imbue(std::locale::classic());double n;if(!(input>>n)||!std::isfinite(n))throw std::runtime_error("Invalid number");input>>std::ws;if(!input.eof())throw std::runtime_error("Invalid number");fx.set(id,p.normalized(n),true);}catch(...){MessageBoxW(window,ui::translate(L"Enter a valid number").c_str(),L"Orbit EQ",MB_OK);}}
}
bool equalizerInput(NativeEffect&fx,HWND window,UINT message,WPARAM w,LPARAM l){
    RECT client;GetClientRect(window,&client);EqLayout z(client.right,client.bottom);int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
    if(message==WM_SHOWWINDOW){fx.analyzerRunning=w&&fx.analyzerEnabled;return false;}
    if(message==WM_CLOSE||message==WM_DESTROY){fx.analyzerRunning=false;fx.eqDragging=false;fx.drag=-1;return false;}
    if(message==WM_CAPTURECHANGED){fx.eqDragging=false;return false;}
    if(message==WM_LBUTTONUP&&fx.eqDragging){fx.eqDragging=false;ReleaseCapture();return true;}
    if(message==WM_MOUSEMOVE&&fx.eqDragging&&GetCapture()==window){
        double fine=GetKeyState(VK_CONTROL)&0x8000?.15:1.;int base=eqBandBase(fx.eqSelected);
        if(x!=fx.dragX){fx.set(base,fx.dragValue+(x-fx.dragX)/double(std::max<LONG>(1,z.graph.right-z.graph.left))*fine,true);fx.dragValue=fx.values[base].load();}
        if(y!=fx.eqDragY&&eqMode(fx,fx.eqSelected)<3){fx.set(base+1,fx.eqDragGain-(y-fx.eqDragY)/double(std::max<LONG>(1,z.graph.bottom-z.graph.top))*fine,true);fx.eqDragGain=fx.values[base+1].load();}
        fx.dragX=(float)x;fx.eqDragY=(float)y;return true;
    }
    if(message==WM_LBUTTONDOWN){
        if(inEqRect(z.spectrum(),x,y)){
            fx.analyzerEnabled=!fx.analyzerEnabled;fx.analyzerRunning=fx.analyzerEnabled;
            fx.eqSpectrumHead=~uint64_t(0);fx.eqSpectrumTime=0;return true;
        }
        if(inEqRect(z.source(),x,y)){
            fx.analyzerPre=!fx.analyzerPre;fx.eqSpectrumHead=~uint64_t(0);fx.eqSpectrumTime=0;return true;
        }
        for(int band=0;band<7;band++)if(inEqRect(z.tab(band),x,y)){fx.eqSelected=band;SetFocus(window);return true;}
        if(inEqRect(z.detail(3),x,y)){eqBandMenu(fx,window);return true;}
        // The five dials share the editor's vertical / horizontal drag,
        // fine movement, exact input, wheel and double-click reset handlers.
        if(eqParameterAt(fx,z,x,y)>=0){fx.eqDragging=false;SetFocus(window);return false;}
        if(inEqRect(z.targets(),x,y)){fx.drag=-1;int band=eqPointBand(fx,z,x,y,true);if(band<0)return true;fx.eqSelected=band;fx.eqDragging=true;fx.dragX=(float)x;fx.eqDragY=(float)y;int base=eqBandBase(fx.eqSelected);fx.dragValue=fx.values[base].load();fx.eqDragGain=fx.values[base+1].load();SetFocus(window);SetCapture(window);return true;}
    }
    if(message==WM_RBUTTONUP){
        for(int i=0;i<7;i++)if(inEqRect(z.tab(i),x,y)){fx.eqSelected=i;eqBandMenu(fx,window);return true;}
        if(inEqRect(z.detail(3),x,y)){eqBandMenu(fx,window);return true;}
    }
    if(message==WM_LBUTTONDBLCLK&&inEqRect(z.targets(),x,y)){int band=eqPointBand(fx,z,x,y,true);if(band>=0){fx.eqSelected=band;if(eqMode(fx,band)<3)fx.set(eqBandBase(band)+1,fx.spec().parameters[eqBandBase(band)+1].normalized(0),true);}return true;}
    if(message==WM_RBUTTONUP&&inEqRect(z.targets(),x,y)){int band=eqPointBand(fx,z,x,y,true);if(band>=0)fx.eqSelected=band;eqBandMenu(fx,window);return true;}
    if(message==WM_MOUSEWHEEL){
        POINT point{x,y};ScreenToClient(window,&point);if(inEqRect(z.graph,point.x,point.y)){int nearbyBand=eqPointBand(fx,z,point.x,point.y,true);if(nearbyBand>=0)fx.eqSelected=nearbyBand;int id=eqBandBase(fx.eqSelected)+2;fx.set(id,fx.values[id].load()+GET_WHEEL_DELTA_WPARAM(w)/120.*((GetKeyState(VK_CONTROL)&0x8000)?.005:.035),true);return true;}
    }
    if(message==WM_KEYDOWN){int base=eqBandBase(fx.eqSelected);bool control=GetKeyState(VK_CONTROL)&0x8000;
        if(!control&&w>='1'&&w<='7'){fx.eqSelected=int(w-'1');return true;}
        if(w==VK_LEFT||w==VK_RIGHT){fx.set(base,fx.values[base].load()+(w==VK_LEFT?-1:1)*(control?.001:.005),true);return true;}
        if(w==VK_UP||w==VK_DOWN){if(eqMode(fx,fx.eqSelected)<3)fx.set(base+1,fx.spec().parameters[base+1].normalized(eqValue(fx,base+1)+(w==VK_DOWN?-1:1)*(control?.1:.5)),true);return true;}
        if(w==VK_DELETE){fx.set(23+fx.eqSelected,1,true);return true;}if(w==VK_TAB){fx.eqSelected=(fx.eqSelected+((GetKeyState(VK_SHIFT)&0x8000)?6:1))%7;return true;}
        if(w==VK_ESCAPE){SendMessageW(window,WM_CLOSE,0,0);return true;}
    }
    return false;
}
}
