// The CRT retains visual samples on the UI thread, never the audio callback.
void deckMonitor(NativeEffect&fx,HDC dc,RECT r){
    using namespace Gdiplus;
    const int w=r.right-r.left,h=r.bottom-r.top;if(w<250||h<64)return;
    const COLORREF mint=deckMix(accent,RGB(106,255,194),.32f);
    deckPlate(dc,r,deckMix(panelColor,ink,.145f),background,deckMix(deckCopper,background,.49f),10);
    for(float x:{r.left+10.f,r.right-10.f})for(float y:{r.top+10.f,r.bottom-10.f})deckScrew(dc,x,y);
    RECT tube{r.left+18,r.top+8,r.right-18,r.bottom-8};
    deckPlate(dc,tube,RGB(3,10,16),RGB(7,28,30),RGB(4,8,14),13);
    int left=tube.left+39,right=tube.right-(w>620?128:85),top=tube.top+23,bottom=tube.bottom-9;
    if(bottom-top<20)return;
    const bool gr=fx.kind==1||(fx.kind>=3&&fx.kind<=9)||fx.kind==30||fx.kind==37||fx.kind==38||fx.kind==45;
    const float db=20.f*std::log10(std::max(.0001f,fx.outputPeak.load()));
    const float input=20.f*std::log10(std::max(.0001f,fx.inputPeak.load()));
    auto time=GetTickCount64();
    if(time-fx.deckSampleTime>=30||!fx.deckSamples){
        if(fx.deckSamples&&fx.deckSampleTime&&time-fx.deckSampleTime>1000)fx.deckSamples=0;
        fx.deckTrace[fx.deckSamples%fx.deckTrace.size()]=gr?-std::abs(fx.reduction.load()):db;
        ++fx.deckSamples;fx.deckSampleTime=time;
    }
    const int dbSpan=gr?24:60;
    const int lines=h>=113?4:2;
    const float dy=(bottom-top-2)/float(dbSpan);
    {
        Graphics g(dc);
        Pen grid(ui::buttonColor(mint,38),.75f),line(ui::buttonColor(mint,81),.85f),scan(ui::buttonColor(mint,9),1);
        for(int i=1;i<40;i++){float x=left+(right-left)*i/40.f;g.DrawLine(&grid,x,(float)top,x,(float)bottom);}
        for(int y=top;y<bottom;y+=3)g.DrawLine(&scan,(float)left,(float)y,(float)right,(float)y);
        for(int i=0;i<=lines;i++){float y=top+(bottom-top)*i/float(lines);g.DrawLine(&line,(float)left,y,(float)right,y);}
        size_t count=std::min(fx.deckSamples,fx.deckTrace.size());
        std::array<PointF,192> points{};
        for(size_t i=0;i<count;i++){
            const size_t j=(fx.deckSamples-count+i)%fx.deckTrace.size();
            float x=right-(count-1-i)*(right-left)/float(points.size()-1);
            points[i]={x,top+1+(float)clamp(-fx.deckTrace[j],0,dbSpan)*dy};
        }
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        if(count>1){
            Pen glow(ui::buttonColor(mint,47),4.6f),trace(ui::buttonColor(mint),1.7f);
            g.DrawLines(&glow,points.data(),(int)count);g.DrawLines(&trace,points.data(),(int)count);
        }
        if(count){auto pt=points[count-1];SolidBrush beam(ui::buttonColor(mint));g.FillEllipse(&beam,pt.X-2.2f,pt.Y-2.2f,4.4f,4.4f);}
    }
    auto middle=DT_CENTER|DT_VCENTER|DT_SINGLELINE;
    textFx(dc,gr?(ui::language?L"ПОДАВЛЕНИЕ  ·  dB":L"GAIN REDUCTION  ·  dB"):(ui::language?L"УРОВЕНЬ  ·  dBFS":L"OUTPUT  ·  dBFS"),{left,tube.top+2,right-4,top-1},mint,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    for(int k=0;k<=lines;k++){
        int y=top+(bottom-top)*k/lines;
        textFx(dc,std::to_wstring(-dbSpan*k/lines),{tube.left+3,y-9,left-3,y+9},mutedInk,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    }
    for(int j=0;j<2;j++){
        int cx=right+(tube.right-right)*(j*2+1)/4;
        textFx(dc,j?L"OUT":L"IN",{cx-19,tube.top+2,cx+19,top-1},deckIvory,middle);
        const int steps=std::max(6,(bottom-top)/5),span=w>605?11:8;
        float value=j?db:input;
        for(int i=0;i<steps;i++){
            int y=bottom-i*(bottom-top)/steps;
            float limit=-60+60.f*i/steps;
            COLORREF hot=limit>-4?RGB(253,95,58):limit>-12?deckIvory:mint;
            fillFx(dc,{cx-span,y-(bottom-top)/steps+1,cx+span,y},value>limit?hot:deckMix(RGB(4,13,16),mint,.13f));
        }
    }
}
