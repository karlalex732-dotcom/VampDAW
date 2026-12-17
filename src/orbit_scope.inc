// The display runs on the editor thread. Only read the meter snapshots and
// scope ring published by NativeEffect::process, never the active DSP state.
static void orbitScopePanel(NativeEffect& fx,HDC dc,RECT bounds){
    using namespace Gdiplus;
    const float outerW=float(bounds.right-bounds.left),outerH=float(bounds.bottom-bounds.top);
    if(!dc||outerW<300||outerH<80||(fx.kind!=29&&fx.kind!=31))return;
    const bool scope=fx.kind==29,lowPanel=outerH<135,wide=outerW>=670;
    const auto mix=ui::buttonMix;
    const COLORREF brass=RGB(243,182,104),black=RGB(3,8,11),paper=RGB(227,247,240);
    const COLORREF signal=mix(RGB(102,255,214),accent,.15f);
    const COLORREF quiet=RGB(177,208,206),edge=RGB(58,99,104);
    const COLORREF glass=RGB(7,29,30);
    const float insetX=wide?32.f:18.f,insetY=lowPanel?8.f:15.f;
    const float w=outerW-2*insetX,h=outerH-2*insetY;
    const float info=std::min(w*.40f,std::clamp(w*.256f,140.f,348.f));
    const float right=w-info;
    const float meterW=wide?std::clamp(w*.155f,119.f,161.f):0.f;
    const float left=right-meterW-5.f;
    Graphics g(dc);
    const auto saved=g.Save();
    g.TranslateTransform(float(bounds.left),float(bounds.top));
    g.SetClip(RectF(0,0,outerW,outerH),CombineModeIntersect);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    auto label=ui::makeInterfaceFont(lowPanel||!wide?10.f:12.f,true);
    auto value=ui::makeInterfaceFont(lowPanel?12.f:info<195?14.f:info<258?17.f:21.f,true);
    auto scale=ui::makeInterfaceFont(lowPanel||!wide?9.f:11.f,false);
    StringFormat format(StringFormat::GenericTypographic());
    format.SetFormatFlags(StringFormatFlagsNoWrap);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetTrimming(StringTrimmingNone);
    auto text=[&](const std::wstring& s,float x,float y,float width,float height,
                  COLORREF c,int face=0,int align=1){
        if(width<=0||height<=0)return;
        format.SetAlignment(align==1?StringAlignmentCenter:align==0?StringAlignmentNear:StringAlignmentFar);
        SolidBrush b(ui::buttonColor(c));
        g.DrawString(s.c_str(),-1,face==1?value.get():face==2?scale.get():label.get(),
                     RectF(x,y,width,height),&format,&b);
    };
    auto line=[&](float x,float y,float xx,float yy,COLORREF c,float weight=1.f,BYTE a=255){
        Pen pen(ui::buttonColor(c,a),weight);
        g.DrawLine(&pen,x,y,xx,yy);
    };
    auto light=[&](float x,float y,float radius,COLORREF c,BYTE a=255){
        SolidBrush b(ui::buttonColor(c,a));
        g.FillEllipse(&b,x-radius,y-radius,radius*2,radius*2);
    };
    // A three-step machined lip surrounds one continuous phosphor tube.
    auto bezel=[&](float dx,float dy,float radius,COLORREF top,COLORREF bottom,COLORREF border){
        GraphicsPath frame;
        ui::buttonPath(frame,{dx,dy,outerW-2*dx,outerH-2*dy},radius);
        LinearGradientBrush gradient(PointF(0,dy),PointF(0,outerH-dy),ui::buttonColor(top),ui::buttonColor(bottom));
        g.FillPath(&gradient,&frame);
        Pen lip(ui::buttonColor(border),1.f);g.DrawPath(&lip,&frame);
    };
    bezel(1,1,13,RGB(44,59,77),RGB(15,24,36),RGB(144,102,70));
    bezel(2.5f,2.5f,12,RGB(29,43,60),RGB(17,26,38),RGB(86,105,126));
    const float rx=wide?22.f:12.f,ry=lowPanel?5.f:10.f;
    bezel(rx-3,ry-1,lowPanel?14.f:22.f,RGB(22,35,48),RGB(89,108,124),RGB(2,7,10));
    bezel(rx-1,ry+1,lowPanel?12.f:20.f,RGB(4,8,11),RGB(8,16,19),RGB(109,132,147));
    bezel(rx+1,ry+2,lowPanel?11.f:18.f,glass,RGB(4,14,18),black);
    {
        const float y=ry+3.f;
        GraphicsPath shine;
        shine.AddBezier(rx+6,y+9,rx+9,y,rx+15,y,rx+22,y);
        shine.AddLine(rx+22,y,outerW*.73f,y);
        shine.AddBezier(outerW*.73f,y,outerW*.42f,y+2,rx+16,y+5,rx+6,y+13);
        shine.CloseFigure();
        LinearGradientBrush reflection(PointF(0,y),PointF(0,y+13),
            ui::buttonColor(paper,32),ui::buttonColor(paper,0));
        g.FillPath(&reflection,&shine);
    }
    for(float x:{wide?11.f:7.f,outerW-(wide?11.f:7.f)}){
        for(float y:{lowPanel?11.f:16.f,outerH-(lowPanel?11.f:16.f)}){
            const float r=wide?4.7f:3.f;
            light(x,y+1,r+1,black);light(x,y,r,RGB(111,83,60));
            light(x,y-.8f,r-.6f,RGB(206,176,145));light(x,y+.3f,r-1,RGB(77,61,53));
            line(x-r*.43f,y+r*.43f,x+r*.43f,y-r*.43f,black,1.3f);
        }
    }
    g.TranslateTransform(insetX,insetY);
    const auto parameter=[&](size_t i){
        return fx.spec().parameters[i].value(fx.values[i].load(std::memory_order_relaxed));
    };
    const auto loud=[](double db){return db<=-99.99||!std::isfinite(db)?std::wstring(L"−∞"):numberFx(db);};
    const double moment=fx.momentary.load(),integral=fx.integrated.load();
    const float rms=fx.rms.load();
    const double correlation=clamp(fx.correlation.load(),-1,1);
    const double reduction=std::max(0.,double(fx.reduction.load()));
    const double output=20*std::log10(std::max(1e-8f,fx.outputPeak.load()));
    const double input=20*std::log10(std::max(1e-8f,fx.inputPeak.load()));
    const float gap=info>210?14.f:10.f;
    const float half=info*.5f;
    const float mid=right+half;
    const float split=h*.48f;
    const float head=lowPanel?1.f:6.f;
    line(right,6,right,h-6,quiet,1.f,143);
    line(right+gap,split,w-gap,split,edge,1.f,153);
    line(mid,head+3,mid,split-5,edge,1.f,136);
    for(int col=0;col<2;col++){
        float x=right+col*half;
        text(col?L"LUFS   I":L"LUFS   M",x,head,half,14,paper);
        text(loud(col?integral:moment),x,head+14,half,split-head-15,signal,1);
    }
    if(wide){
        // A single bar per input/output bus. The DSP publishes one peak per
        // bus, not separate left and right channel values.
        const float y0=lowPanel?17.f:24.f,y1=h-(lowPanel?8.f:12.f);
        const float x=right-meterW;
        const int channels=scope?2:3;
        const float dx=(meterW-35)/channels;
        const float led=std::min(15.f,dx*.54f);
        line(x,6,x,h-6,quiet,1.f,143);
        const int steps=lowPanel?10:20;
        const float pitch=(y1-y0)/steps;
        for(int col=0;col<channels;col++){
            const float center=x+6+dx*(col+.5f);
            text(col==0?L"IN":col==1?L"OUT":L"GR",center-16,0,32,y0-2,paper,2);
            const double level=col==2?reduction:30.+(col==0?input:output);
            SolidBrush off(ui::buttonColor(RGB(21,51,54))),green(ui::buttonColor(signal));
            SolidBrush yellow(ui::buttonColor(brass)),hot(ui::buttonColor(RGB(254,113,63)));
            const int count=int(clamp(std::ceil(level*steps/30.),0,steps));
            for(int i=0;i<steps;i++){
                const float y=col==2?y0+pitch*i:y1-pitch*(i+1);
                const bool on=i<count;
                const bool overload=col<2&&i==steps-1&&level>=30;
                auto* lamp=!on?&off:overload?&hot:col==2||i>=steps*.8f?&yellow:&green;
                g.FillRectangle(lamp,center-led*.5f,y,led,pitch*.76f);
            }
        }
        for(int i=0;i<=5;i++){
            const float y=y0+(y1-y0)*i/5;
            if(lowPanel&&i!=0&&i!=2&&i!=5)continue;
            text(std::to_wstring(scope&&i?-i*6:i*6),right-29,y-7,24,14,quiet,2,2);
            line(right-30,y,right-26,y,quiet,.8f,180);
        }
    }
    if(scope){
        const float base=h-(lowPanel?7.f:10.f);
        const float cell=info>=180?half:half-3;
        const float row=(base-split-3)*.5f;
        text(L"RMS",right+gap,split+1,34,row,quiet,0,0);
        text(loud(20*std::log10(std::max(rms,1e-8f))),right+gap+30,split+1,
             info-2*gap-68,row,paper,1,2);
        text(L"dBFS",w-gap-36,split+1,36,row,quiet,2,2);
        text(info>171?(ui::language?L"КОРРЕЛЯЦИЯ":L"CORRELATION"):L"CORR",
             right+gap,split+row,info-gap*2-48,base-split-row-3,quiet,0,0);
        text(rms>1e-7f?(correlation>0?L"+":L"")+numberFx(correlation,2):L"—",
             w-gap-49,split+row,49,base-split-row-3,correlation<0?RGB(253,121,99):signal,0,2);
        const float span=cell-gap;
        line(mid-span,base,mid,base,RGB(132,70,53),3.f);
        line(mid,base,mid+span,base,mix(black,signal,.48f),3.f);
        for(int i=-4;i<=4;i++){
            float x=mid+span*.25f*i,dy=i%2==0?3.5f:2.f;
            line(x,base-dy,x,base+dy,quiet,1.f,160);
        }
        if(rms>1e-7f){
            float x=mid+span*float(correlation);
            light(x,base,5.f,signal,55);light(x,base,2.4f,paper);
        }

        const float x0=lowPanel?27.f:32.f,x1=left-15;
        const float y0=lowPanel?21.f:28.f,y1=h-(lowPanel?18.f:23.f);
        const double range=parameter(0),rate=std::max(1000.,fx.rate);
        const double first=rate/1024.,last=std::min(20000.,511.*first);
        const double spanLog=std::log(last/first);
        auto xHz=[&](double hz){return x0+float(std::log(hz/first)/spanLog)*(x1-x0);};
        auto yDb=[&](double db){return y0+float(clamp(-db/range,0,1))*(y1-y0);};
        const uint64_t cursor=fx.scopeHead.load(std::memory_order_acquire);
        // A 1024-sample Hann window with 4x zero padding interpolates the
        // spectral shape. This does not increase the actual time aperture.
        // The EQ and scope are mutually exclusive. Cache the first 32 bins
        // densely, then use one point per full bin in the remaining treble.
        const auto bin=[](int i){return i<=124?4+i:128+4*(i-124);};
        const int end=124+int(last/first)-32;
        if(fx.eqSpectrumHead!=cursor||fx.eqCurveRate!=rate){
            std::array<std::complex<double>,4096> data{};
            static const auto hann=[]{
                std::array<double,1024> win{};
                for(int n=0;n<1024;n++)win[n]=.5-.5*std::cos(n*(6.283185307179586/1023));
                return win;
            }();
            for(int i=0;i<1024;i++)
                data[i]=fx.scope[(cursor+i)%1024].load(std::memory_order_relaxed)*hann[i];
            fftFx(data);
            // eqTotalDb has room for all 604 display points even at 8 kHz.
            for(int i=0;i<=end;i++){
                // Single-sided dBFS. The sum of this Hann window is 511.5.
                int peakBin=bin(i);
                if(i>124)for(int j=1;j<=3;j++){
                    const int candidate=bin(i)-j;
                    if(std::norm(data[candidate])>std::norm(data[peakBin]))peakBin=candidate;
                }
                fx.eqBandDb[i]=float(first*.25*peakBin);
                fx.eqTotalDb[i]=float(20.*std::log10(std::max(1e-8,std::abs(data[peakBin])/255.75)));
            }
            fx.eqCurveRate=rate;
            fx.eqSpectrumHead=cursor;
        }
        int dominant=0;
        for(int i=1;i<=end;i++)if(fx.eqTotalDb[i]>fx.eqTotalDb[dominant])dominant=i;
        bool audible=fx.eqTotalDb[dominant]>-range;
        light(13,y0*.48f,5,signal,audible?42:8);
        light(13,y0*.48f,2.3f,audible?signal:quiet);
        text(wide?L"FFT   4096     /     MID     ·     dBFS":L"FFT    /    MID",22,0,left*.57f,y0,paper,0,0);
        const auto freq=[](double hz){return hz>=1000?numberFx(hz*.001,2)+L" kHz":numberFx(hz,0)+L" Hz";};
        auto peak=audible?freq(fx.eqBandDb[dominant]):L"— Hz";
        if(wide&&audible)peak+=L"    "+numberFx(fx.eqTotalDb[dominant])+L" dB";
        text(peak,left*.55f,0,left*.45f-13,y0,brass,0,2);
        Pen scan(ui::buttonColor(signal,14),.7f);
        for(float y=y0+2;y<y1;y+=4)g.DrawLine(&scan,x0,y,x1,y);
        const int divisions=(y1-y0<60)?2:4;
        for(int i=0;i<=divisions;i++){
            double db=-range*i/divisions;
            float y=yDb(db);
            text(numberFx(db,0),2,y-7,x0-7,14,quiet,2,2);
            line(x0,y,x1,y,signal,.9f,i==0||i==divisions?75:42);
            if(i<divisions)line(x0,y+(y1-y0)/(2*divisions),x1,y+(y1-y0)/(2*divisions),signal,.8f,19);
        }
        float previous=-40;
        for(int hz:{20,30,40,50,60,80,100,150,200,300,400,500,600,800,1000,1500,2000,3000,4000,5000,6000,8000,10000,15000,20000}){
            if(hz<first||hz>last)continue;
            float x=xHz(hz);
            bool major=hz==50||hz==100||hz==200||hz==500||hz==1000||hz==2000||hz==5000||hz==10000||hz==20000;
            line(x,y0,x,y1,signal,.85f,major?52:21);
            if(!major||x-previous<31.f||(x1-x<30&&hz!=20000&&last>=20000))continue;
            previous=x;
            text(hz>=1000?std::to_wstring(hz/1000)+L"k":std::to_wstring(hz),x-14,y1+1,28,h-y1-3,quiet,2);
        }
        if(audible){
            std::array<PointF,608> points;
            for(int i=0;i<=end;i++)points[i]=PointF(xHz(fx.eqBandDb[i]),yDb(fx.eqTotalDb[i]));
            points[end+1]=PointF(points[end].X,y1);points[end+2]=PointF(x0,y1);
            LinearGradientBrush area(PointF(0,y0),PointF(0,y1),ui::buttonColor(signal,109),ui::buttonColor(signal,5));
            g.FillPolygon(&area,points.data(),end+3);
            Pen halo(ui::buttonColor(signal,21),8.f),glow(ui::buttonColor(signal,55),4.f),trace(ui::buttonColor(signal),1.65f);
            halo.SetLineJoin(LineJoinRound);g.DrawLines(&halo,points.data(),end+1);
            glow.SetLineJoin(LineJoinRound);trace.SetLineJoin(LineJoinRound);
            g.DrawLines(&glow,points.data(),end+1);g.DrawLines(&trace,points.data(),end+1);
            auto tip=points[dominant];
            light(tip.X,tip.Y,5,brass,54);light(tip.X,tip.Y,2.5f,brass);
        }
    }else{
        // Steady-state response to a peak with stereo link at unity. The
        // live input/output readings can differ during release or lookahead.
        const double drive=parameter(0),ceiling=parameter(1),guard=ceiling-1.2;
        const float row=(h-split-5)*.5f;
        text(info>175?(ui::language?L"ПОТОЛОК":L"CEILING"):L"MAX",right+gap,split,half-gap,row,quiet,0,0);
        text(numberFx(ceiling)+L" dBTP",mid-14,split,half+14-gap,row,brass,0,2);
        text(L"GR",right+gap,split+row,half-gap,row,quiet,0,0);
        text(numberFx(reduction)+L" dB",mid-14,split+row,half+14-gap,row,reduction>.05?brass:signal,0,2);
        const float x0=lowPanel?29.f:35.f,x1=left-15;
        const float y0=lowPanel?21.f:29.f,y1=h-(lowPanel?17.f:22.f);
        const auto xDb=[&](double v){return x0+(x1-x0)*float(clamp((v+48.)/60.,0,1));};
        const auto yDb=[&](double v){return y1-(y1-y0)*float(clamp((v+48.)/48.,0,1));};
        light(13,y0*.49f,5,signal,reduction>.05?60:14);
        light(13,y0*.49f,2.2f,reduction>.05?brass:signal);
        text(wide?(ui::language?L"ХАРАКТЕРИСТИКА   /   dBFS":L"TRANSFER   /   dBFS"):L"IN  →  OUT",23,0,left*.62f,y0,paper,0,0);
        text(wide?L"5 ms   ·   4×":L"dBFS",left*.65f,0,left*.35f-14,y0,quiet,0,2);
        Pen grid(ui::buttonColor(signal,26),.8f);
        for(float y=y0+2;y<y1;y+=4)line(x0,y,x1,y,signal,.7f,12);
        for(int i=-48;i<=12;i+=3){
            float x=xDb(i);
            if(i%12==0){
                text((i>0?L"+":L"")+std::to_wstring(i),x-14,y1,28,h-y1-1,quiet,2);
                line(x,y0,x,y1,signal,.9f,i==0?100:52);
            }else g.DrawLine(&grid,x,y0,x,y1);
            if(i<=0){
                float y=yDb(i);
                if(i%12==0){
                    line(x0,y,x1,y,signal,.9f,58);
                    if(!lowPanel||i%24==0)text(std::to_wstring(i),2,y-7,x0-7,14,quiet,2,2);
                }else g.DrawLine(&grid,x0,y,x1,y);
            }
        }
        // Unity reference. Limit threshold accounts for both input trim and
        // the safety margin in NativeEffect::process.
        const float knee=xDb(guard-drive),yLimit=yDb(guard);
        Pen ref(ui::buttonColor(quiet,115),1.f);ref.SetDashStyle(DashStyleDash);
        g.DrawLine(&ref,x0,y1,xDb(0),y0);
        const float start=xDb(-48.-drive);
        const float end=xDb(12);
        PointF response[]={{start,yDb(-48.+drive)},{knee,yLimit},{end,yLimit}};
        PointF area[]={{start,y1},response[0],response[1],response[2],{end,y1}};
        LinearGradientBrush wash(PointF(0,y0),PointF(0,y1),ui::buttonColor(signal,55),ui::buttonColor(signal,1));
        g.FillPolygon(&wash,area,5);
        Pen bloom(ui::buttonColor(signal,23),9.f),glow(ui::buttonColor(signal,60),4.f),tube(ui::buttonColor(signal),1.85f);
        g.DrawLines(&bloom,response,3);g.DrawLines(&glow,response,3);g.DrawLines(&tube,response,3);
        line(knee,yLimit+4,knee,y1,brass,1.f,102);
        light(knee,yLimit,4.7f,brass,67);light(knee,yLimit,2.4f,brass);
        if(input>=-48&&output>=-48){
            const float xx=xDb(input),yy=yDb(output);
            line(xx,yy,xx,y1,signal,1.f,160);
            line(x0,yy,xx,yy,signal,1.f,123);
            light(xx,yy,8,signal,48);
            light(xx,yy,4.3f,signal);light(xx,yy,2.2f,paper);
        }
    }
    g.Restore(saved);
}
