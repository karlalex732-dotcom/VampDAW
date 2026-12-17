// Visible history and autoscaling are local to the editor. The DSP publishes
// a single input peak, output peak and gain reduction for each block.
void deckMonitor(NativeEffect&fx,HDC dc,RECT r){
    using namespace Gdiplus;
    const int w=r.right-r.left,h=r.bottom-r.top;
    if(w<250||h<64)return;
    const bool gr=fx.kind==1||(fx.kind>=3&&fx.kind<=9)||fx.kind==30||fx.kind==37||fx.kind==38||fx.kind==45;
    auto peakDb=[](float sample){return 20.f*std::log10(std::max(.000001f,std::isfinite(sample)?sample:0.f));};
    const float input=peakDb(fx.inputPeak.load(std::memory_order_relaxed));
    const float output=peakDb(fx.outputPeak.load(std::memory_order_relaxed));
    const auto now=GetTickCount64();
    if(now-fx.deckSampleTime>=30||!fx.deckSamples){
        if(fx.deckSamples&&fx.deckSampleTime&&now-fx.deckSampleTime>1000)fx.deckSamples=0;
        const float value=gr?-std::abs(fx.reduction.load(std::memory_order_relaxed)):output;
        fx.deckTrace[fx.deckSamples%fx.deckTrace.size()]=std::isfinite(value)?value:0.f;
        ++fx.deckSamples;fx.deckSampleTime=now;
    }
    const size_t count=std::min(fx.deckSamples,fx.deckTrace.size());
    const size_t start=fx.deckSamples-count;
    auto at=[&](size_t i){return fx.deckTrace[(start+i)%fx.deckTrace.size()];};
    // Keep the entire visible GR history on one scale. Use fixed range steps
    // so small fluctuations in the signal do not stretch the display.
    float maximum=0.f;
    if(gr)for(size_t i=0;i<count;++i)maximum=std::max(maximum,-at(i));
    float span=60.f;
    if(gr){
        span=120.f;
        for(float range:{.4f,.8f,1.2f,2.f,4.f,6.f,12.f,24.f,36.f,48.f,60.f,96.f}){
            if(maximum<=range*.94f){span=range;break;}
        }
    }

    const bool compact=h<110,narrow=w<505,tiny=w<350;
    const float X=narrow?16.f:23.f,Y=h<85?5.f:compact?7.f:10.f;
    const float spacing=compact?17.f:22.f;
    const float y1=Y+spacing+(compact?4.f:7.f),y2=h-Y-(h<85?9.f:compact?11.f:15.f);
    const float x1=X+(narrow?39.f:54.f),divider=w-X-(tiny?65.f:narrow?96.f:127.f);
    const float x2=divider-(narrow?8.f:15.f);
    if(y2<=y1||x2<=x1)return;
    const COLORREF mint=deckMix(RGB(109,255,208),accent,.19f);
    const COLORREF marks=deckMix(RGB(219,232,223),mint,.13f);
    const COLORREF steel=deckMix(RGB(44,59,76),panelColor,.32f);
    const COLORREF black=RGB(3,8,12),glass=RGB(3,14,18);
    // Warm copper rim, satin machined plate and a recessed, rounded CRT lip.
    auto rim=[&](int dx,int dy,COLORREF hi,COLORREF lo,COLORREF edge,float radius){
        deckPlate(dc,{r.left+dx,r.top+dy,r.right-dx,r.bottom-dy},hi,lo,edge,radius);
    };
    rim(0,0,RGB(115,132,147),RGB(18,25,32),deckMix(deckCopper,black,.18f),13.f);
    rim(2,2,deckMix(steel,ink,.05f),RGB(18,30,44),RGB(8,15,24),11.f);
    const float radius=compact?16.f:std::min(narrow?21.f:34.f,h*.20f);
    rim(int(X)-3,int(Y)-2,RGB(6,11,16),RGB(151,168,181),RGB(4,8,14),radius+4);
    rim(int(X)-1,int(Y),RGB(5,9,13),RGB(47,65,79),RGB(51,67,82),radius+2);
    rim(int(X)+2,int(Y)+3,RGB(1,7,10),glass,RGB(1,5,8),radius);
    float screwX=narrow?8.f:11.f,screwY=compact?11.f:17.f;
    for(float x:{r.left+screwX,r.right-screwX})for(float y:{r.top+screwY,r.bottom-screwY})deckScrew(dc,x,y);

    Graphics g(dc);
    g.TranslateTransform(float(r.left),float(r.top));
    g.SetClip(RectF(0.f,0.f,float(w),float(h)),CombineModeIntersect);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    auto label=ui::makeInterfaceFont(compact||narrow?10.f:13.f,true);
    auto scale=ui::makeInterfaceFont(compact||narrow?10.f:12.f,false);
    StringFormat format(StringFormat::GenericTypographic());
    format.SetFormatFlags(StringFormatFlagsNoWrap);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetTrimming(StringTrimmingNone);
    auto text=[&](const std::wstring&s,float x,float y,float width,float height,COLORREF color,bool bold,int align){
        if(width<=1)return;
        format.SetAlignment(align<0?StringAlignmentNear:align>0?StringAlignmentFar:StringAlignmentCenter);
        SolidBrush face(ui::buttonColor(color));
        g.DrawString(s.c_str(),-1,bold?label.get():scale.get(),RectF(x,y,width,height),&format,&face);
    };
    // Prepare a small luminance falloff once. Its broad highlight has no
    // signal information. Only the polyline below carries the measured data.
    {
        constexpr int tw=320,th=72;
        static auto phosphor=[]{
            std::array<unsigned int,tw*th> pixels{};
            for(int y=0;y<th;++y){
                const float v=(y+.5f)/th;
                const float height=std::max(0.f,1.f-std::pow((v-.49f)*2.1f,2.f));
                for(int x=0;x<tw;++x){
                    const float u=(x+.5f)/tw;
                    const float lateral=std::max(0.f,1.f-std::pow((u-.5f)*2.03f,6.f));
                    const float t=lateral*height;
                    const unsigned alpha=(unsigned)(31.f*t+.5f);
                    // Premultiplied sea-green light, fading completely at the lip.
                    pixels[y*tw+x]=(alpha<<24)|((alpha/4)<<16)|(alpha<<8)|(alpha*9/10);
                }
            }
            return pixels;
        }();
        Bitmap wash(tw,th,tw*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(phosphor.data()));
        const float x=X+3.5f,y=Y+4.f,right=w-x,bottom=h-y;
        g.DrawImage(&wash,RectF(x,y,right-x,bottom-y),0.f,0.f,float(tw),float(th),UnitPixel);

        // The inner glass rolls away from the face. Keep the shadow above
        // the centreline and let the lower, polished lip catch the light.
        GraphicsPath upper,lower;
        float mid=h*.5f,corner=std::min(radius,(bottom-y)*.48f);
        upper.AddBezier(x,mid,x,y+3.f,x+corner*.45f,y,x+corner*1.7f,y);
        upper.AddLine(x+corner*1.7f,y,right-corner*1.7f,y);
        upper.AddBezier(right-corner*1.7f,y,right-corner*.45f,y,right,y+3.f,right,mid);
        lower.AddBezier(x,mid,x,bottom-3.f,x+corner*.45f,bottom,x+corner*1.7f,bottom);
        lower.AddLine(x+corner*1.7f,bottom,right-corner*1.7f,bottom);
        lower.AddBezier(right-corner*1.7f,bottom,right-corner*.45f,bottom,right,bottom-3.f,right,mid);
        Pen shade(ui::buttonColor(black,148),compact?4.f:7.f);
        Pen recess(ui::buttonColor(RGB(2,7,11),206),compact?2.5f:4.f);
        Pen glint(ui::buttonColor(RGB(166,217,221),57),.85f);
        g.DrawPath(&shade,&upper);g.DrawPath(&recess,&lower);
        g.DrawPath(&glint,&lower);
        const float reflection=std::min(12.f,corner*.45f);
        GraphicsPath reflectionBand;
        reflectionBand.AddBezier(x+8.f,y+corner*.93f,x+12.f,y+3.f,x+corner,y+2.f,x+2*corner,y+2.f);
        reflectionBand.AddLine(x+2*corner,y+2.f,right-2*corner,y+2.f);
        reflectionBand.AddBezier(right-2*corner,y+2.f,right-corner,y+2.f,right-12.f,y+3.f,right-8.f,y+corner*.93f);
        reflectionBand.CloseFigure();
        LinearGradientBrush gloss(PointF(0.f,y+1.f),PointF(0.f,y+reflection+2.f),
            ui::buttonColor(RGB(136,210,212),25),ui::buttonColor(mint,0));
        // Limit the brush to a single pass on both GDI+ and Quartz.
        const auto saved=g.Save();
        g.SetClip(RectF(x,y+2.f,right-x,reflection),CombineModeIntersect);
        g.FillPath(&gloss,&reflectionBand);
        g.Restore(saved);
    }
    Pen grid(ui::buttonColor(mint,45),.8f),major(ui::buttonColor(mint,74),.9f);
    Pen scan(ui::buttonColor(mint,7),.7f),tick(ui::buttonColor(marks,195),1.f);
    const int lines=y2-y1>=65.f?4:y2-y1>=32?2:1;
    const int cells=std::clamp(int((x2-x1)/85.f),2,12)*5;
    for(int i=1;i<=cells;i++){
        float x=x1+(x2-x1)*i/cells;
        g.DrawLine(i%5?&grid:&major,x,y1,x,y2);
    }
    for(float y=y1+2.f;y<y2;y+=3.f)g.DrawLine(&scan,x1,y,x2,y);
    g.DrawLine(&tick,x1-1.f,y1,x1-1.f,y2);
    for(int k=0;k<=lines*2;k++){
        float y=y1+(y2-y1)*k/(2*lines);
        g.DrawLine(k%2?&grid:&major,x1,y,x2,y);
        if(k%2)continue;
        float value=-span*k/(2*lines);
        g.DrawLine(&tick,x1-6.f,y,x1-1.f,y);
        const int precision=std::abs(value-std::round(value))<1e-4f?0:1;
        text(k==0?L"0":numberFx(value,precision),X+3.f,y-8.f,x1-X-12.f,16.f,marks,false,1);
    }
    const float titleY=Y+3.f,titleH=spacing;
    bool showAuto=gr&&x2-x1>260;
    text(gr?(tiny?L"GR · dB":ui::language?L"ПОДАВЛЕНИЕ  ·  dB":L"GAIN REDUCTION  ·  dB")
           :(tiny?L"OUT · dBFS":ui::language?L"УРОВЕНЬ  ·  dBFS":L"OUTPUT  ·  dBFS"),
         x1,titleY,x2-x1-(showAuto?103.f:0.f),titleH,marks,true,-1);
    if(showAuto)text(std::wstring(ui::language?L"АВТО  ":L"AUTO  ")+numberFx(span,span<2.f?1:0)+L" dB",
                     x2-104.f,titleY,104.f,titleH,mint,true,1);
    {
        const auto saved=g.Save();
        g.SetClip(RectF(x1-1.f,y1-5.5f,x2-x1+6.f,y2-y1+11.f),CombineModeIntersect);
        std::array<PointF,192> points;
        for(size_t i=0;i<count;i++){
            const float x=x2-(count-1-i)*(x2-x1)/float(points.size()-1);
            const float y=y1+(float)clamp(-at(i)/span,0.,1.)*(y2-y1);
            points[i]={x,y};
        }
        if(count>1){
            auto trace=[&](float width,COLORREF tint,BYTE opacity){
                Pen pen(ui::buttonColor(tint,opacity),width);pen.SetLineJoin(LineJoinRound);
                g.DrawLines(&pen,points.data(),(int)count);
            };
            trace(14.f,mint,15);trace(7.5f,mint,34);trace(3.8f,mint,78);
            trace(compact?1.65f:2.2f,deckMix(mint,RGB(216,255,239),.21f),255);
        }
        if(count){
            const auto beam=points[count-1];
            SolidBrush aura(ui::buttonColor(mint,63)),tip(ui::buttonColor(mint));
            g.FillEllipse(&aura,beam.X-4.f,beam.Y-4.f,8.f,8.f);
            g.FillEllipse(&tip,beam.X-2.f,beam.Y-2.f,4.f,4.f);
        }
        g.Restore(saved);
    }
    // Each column is a single measured peak. Its bright core and dim edge
    // are facets of one LED, not fabricated left and right channel levels.
    const float meterStart=divider+(tiny?3.f:narrow?5.f:8.f);
    const float width=tiny?23.f:narrow?27.f:37.f;
    const float meterEnd=meterStart+width*2.f;
    const float spanPx=y2-y1;
    const int steps=std::clamp(int(spanPx/5.5f),4,24);
    const int meterLabels=spanPx>=91?5:spanPx>=54?3:spanPx>=32?2:1;
    Pen separator(ui::buttonColor(marks,138),1.f);
    g.DrawLine(&separator,divider,titleY+3.f,divider,y2+1.f);
    for(int j=0;j<2;j++){
        const float cx=meterStart+width*(j+.5f);
        const float half=tiny?5.f:narrow?6.5f:9.f;
        text(j?L"OUT":L"IN",cx-width*.5f,titleY,width,titleH,marks,true,0);
        const float level=j?output:input;
        const float active=(float)clamp((level+60.f)/60.f,0.,1.);
        const float x=cx-half;
        SolidBrush trough(ui::buttonColor(RGB(2,7,10))),off(ui::buttonColor(deckMix(glass,mint,.105f)));
        g.FillRectangle(&trough,x-2.f,y1-1.f,half*2.f+4.f,spanPx+2.f);
        if(active>0){
            LinearGradientBrush glow(PointF(cx,y2),PointF(cx,y2-spanPx*active-1.f),
                ui::buttonColor(mint,29),ui::buttonColor(mint,5));
            g.FillRectangle(&glow,x-3.f,y2-spanPx*active,half*2+6.f,spanPx*active);
        }
        for(int i=0;i<steps;i++){
            const float top=std::round(y2-spanPx*(i+1)/steps),bottom=std::round(y2-spanPx*i/steps)-1.f;
            const float lit=(float)clamp(active*steps-i,0.,1.);
            const COLORREF light=i==steps-1&&level>=0?RGB(255,97,53):i>=steps*.9f?deckIvory:mint;
            g.FillRectangle(&off,x,top,half*2,bottom-top);
            if(lit<=0)continue;
            const float y=bottom-lit*(bottom-top);
            SolidBrush bar(ui::buttonColor(light,225)),shine(ui::buttonColor(RGB(231,255,248),102));
            g.FillRectangle(&bar,x,y,half*2,bottom-y);
            g.FillRectangle(&shine,x+1.f,y,half*.48f,bottom-y);
        }
    }
    if(!tiny)for(int k=0;k<=meterLabels;k++){
        float y=y1+spanPx*k/meterLabels;
        g.DrawLine(&tick,meterEnd-2.f,y,meterEnd+2.f,y);
        text(std::to_wstring(-60*k/meterLabels),meterEnd+7.f,y-8.f,w-X-meterEnd-13.f,16.f,marks,false,-1);
    }
}
