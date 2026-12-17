// Flight Deck: all lengths are in the editor's logical pixels. No DSP or file IO here.
constexpr COLORREF deckIvory=RGB(238,222,193),deckCopper=RGB(206,139,92),deckOrange=RGB(252,118,40);
COLORREF deckMix(COLORREF a,COLORREF b,float amount){return ui::buttonMix(a,b,amount);}
void deckPlate(HDC dc,RECT r,COLORREF hi,COLORREF lo,COLORREF edge,float radius=6.f){
    using namespace Gdiplus;
    float w=(float)(r.right-r.left)-1,h=(float)(r.bottom-r.top)-1;if(w<2||h<2)return;
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    GraphicsPath shape;ui::buttonPath(shape,{r.left+.5f,r.top+.5f,w,h},radius);
    LinearGradientBrush body(PointF(0,r.top-1.f),PointF(0,r.bottom+1.f),ui::buttonColor(hi),ui::buttonColor(lo));
    Pen rim(ui::buttonColor(edge),1);g.FillPath(&body,&shape);g.DrawPath(&rim,&shape);
}
void deckScrew(HDC dc,float x,float y){
    using namespace Gdiplus;Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    SolidBrush hole(Color(255,4,8,15));g.FillEllipse(&hole,x-5,y-4.5f,10.f,10.f);
    LinearGradientBrush cap(PointF(x-3,y-3),PointF(x+4,y+4),Color(255,249,210,171),Color(255,74,45,36));
    g.FillEllipse(&cap,x-3.5f,y-3.5f,7.f,7.f);
    Pen groove(Color(255,49,32,28),1.2f);g.DrawLine(&groove,x-1.6f,y+1.6f,x+1.6f,y-1.6f);
}
void orbitDial(HDC dc,RECT bounds,double normalized,COLORREF accentColor,bool bipolar,bool hot){
    using namespace Gdiplus;
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    float cx=(bounds.left+bounds.right)*.5f,cy=(bounds.top+bounds.bottom)*.5f;
    float R=std::min(bounds.right-bounds.left,bounds.bottom-bounds.top)*.5f-1;
    if(R<7)return;
    float t=(float)clamp(normalized,0.,1.);
    auto radial=[&](float v,float scale){float a=(135.f+270.f*v)*.01745329252f;return PointF(cx+R*scale*std::cos(a),cy+R*scale*std::sin(a));};
    auto disc=[&](Brush& b,float r,float dy=0){g.FillEllipse(&b,cx-R*r,cy-R*r+dy,R*r*2,R*r*2);};
    auto ring=[&](Color color,float radius,float thickness){Pen line(color,thickness);g.DrawEllipse(&line,cx-R*radius,cy-R*radius,2*R*radius,2*R*radius);};
    const auto signal=ui::buttonColor(accentColor);
    Pen mainMarks(ui::buttonColor(deckIvory,223),1.2f),subMarks(ui::buttonColor(ink,140),.85f),lit(signal,1.65f);
    const int steps=R>33?40:20;
    for(int k=0;k<=steps;k++){
        float v=float(k)/steps;bool big=k%(steps/10)==0;
        bool on=bipolar?(v>=std::min(t,.5f)&&v<=std::max(t,.5f)):v<=t;
        g.DrawLine(on&&hot?&lit:big?&mainMarks:&subMarks,radial(v,big?.805f:.865f),radial(v,big?.997f:.95f));
    }
    SolidBrush shadow(Color(174,1,3,7));disc(shadow,.805f,R*.072f);
    LinearGradientBrush bevel(PointF(cx,cy-R),PointF(cx,cy+R),Color(255,180,167,150),Color(255,33,26,23));disc(bevel,.79f);
    SolidBrush outer(Color(255,14,16,19));disc(outer,.756f);
    LinearGradientBrush grip(PointF(cx-R*.55f,cy-R*.84f),PointF(cx+R*.3f,cy+R*.82f),Color(255,83,86,87),Color(255,14,15,17));
    disc(grip,.72f);
    Pen slot(Color(175,4,7,10),std::max(1.25f,R*.067f)),shine(Color(92,191,191,175),.8f);
    for(int k=0;k<24;k++){
        const float u=k/18.f;
        g.DrawLine(&slot,radial(u,.55f),radial(u,.735f));
        if(R>30)g.DrawLine(&shine,radial(u+.011f,.60f),radial(u+.011f,.7f));
    }
    ring(Color(255,12,10,9),.561f,R*.077f);
    LinearGradientBrush ivory(PointF(cx-R*.38f,cy-R*.48f),PointF(cx+R*.41f,cy+R*.51f),
        Color(255,255,242,215),Color(255,164,143,118));disc(ivory,.535f);
    ring(Color(255,255,238,208),.515f,1.2f);ring(Color(130,113,89,61),.476f,.65f);
    if(hot)ring(signal,.78f,1.5f);
    Pen indexShadow(Color(225,91,46,22),std::max(3.2f,R*.148f));
    Pen pointer(ui::buttonColor(deckOrange),std::max(2.f,R*.092f));
    g.DrawLine(&indexShadow,radial(t,.12f),radial(t,.75f));
    g.DrawLine(&pointer,radial(t,.14f),radial(t,.75f));
    if(bipolar){Pen neutral(signal,1.6f);g.DrawLine(&neutral,radial(.5f,.79f),radial(.5f,.995f));}
}
std::wstring deckValue(const NativeParameter&s,double value){
    if(s.stepped&&s.high==1&&s.low==0)return value>.5?(ui::language?L"ВКЛ":L"ON"):(ui::language?L"ВЫКЛ":L"OFF");
    int precision=s.stepped?0:std::abs(value)>=1000?1:std::abs(value)>=100?2:std::abs(value)<.1?3:2;
    auto digits=numberFx(value,precision);if(precision){while(digits.size()&&digits.back()=='0')digits.pop_back();if(digits.back()=='.')digits.pop_back();}
    if(digits==L"-0")digits=L"0";
    if(s.name=="Ratio")return digits+L" : 1";
    return digits+(s.unit.empty()?L"":L" "+wide(s.unit));
}
void deckKey(HDC dc,RECT box,bool on,COLORREF color){
    deckPlate(dc,box,RGB(8,12,17),RGB(35,39,43),RGB(9,10,13),5);
    RECT face{box.left+3,box.top+3+(on?1:0),box.right-3,box.bottom-4};
    auto base=on?color:deckMix(panelColor,ink,.12f);
    deckPlate(dc,face,deckMix(base,ink,on?.24f:.09f),deckMix(base,RGB(0,0,0),on?.11f:.32f),deckMix(base,deckIvory,.4f),4);
}
void deckParameter(NativeEffect&fx,HDC dc,int index,RECT r,bool hot){
    auto&s=fx.spec().parameters[index];double normalized=fx.values[index].load(),value=s.value(normalized);
    const int w=r.right-r.left,h=r.bottom-r.top,cx=(r.left+r.right)/2;
    if(w<55||h<48)return;
    if(hot)deckPlate(dc,r,deckMix(panelColor,accent,.11f),background,deckMix(accent,background,.49f),7);
    else fillFx(dc,{r.right-1,r.top+9,r.right,r.bottom-7},deckMix(ui::nativePalette.line,deckCopper,.26f));
    bool switched=s.stepped&&s.low==0&&s.high==1;
    int side=std::min({h-54,w-10,110});side=std::max(30,side);
    const int cy=r.top+(h-48)/2+1;
    if(switched){
        int a=std::min(side,61)/2;
        deckKey(dc,{cx-a,cy-a,cx+a,cy+a},value>.5,deckOrange);
        RECT lamp{cx-8,cy-3,cx+8,cy+3};
        deckPlate(dc,lamp,value>.5?RGB(255,247,205):RGB(8,14,18),value>.5?deckIvory:panelColor,background,3);
    }else{
        orbitDial(dc,{cx-side/2,cy-side/2,cx+side/2,cy+side/2},normalized,accent,s.low<0&&s.high>0&&std::abs(s.low+s.high)<.001,hot);
        if(w>=139&&side>=64){
            const int py=cy+side*31/100;
            auto edgeText=[&](double v){if(std::abs(v)>=1000)return numberFx(v/1000.,0)+L"k";return numberFx(v,std::abs(v)>0&&std::abs(v)<1?1:0);};
            textFx(dc,edgeText(s.low),{r.left+2,py-9,cx-side/4,py+10},mutedInk,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            textFx(dc,edgeText(s.high),{cx+side/4,py-9,r.right-2,py+10},mutedInk,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
    }
    RECT name{r.left+3,r.bottom-49,r.right-3,r.bottom-28};auto caption=wide(s.name);
    deckPlate(dc,{r.left+5,r.bottom-49,r.right-5,r.bottom-28},deckMix(panelColor,ink,.12f),RGB(7,12,16),deckMix(background,ink,.19f),4);
    if(s.name=="External sidechain")caption=ui::language?L"Сайдчейн":L"Sidechain";
    textFx(dc,caption,name,hot?ink:deckIvory,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    int cw=std::min(57,(w-8)/2);
    RECT number{cx-cw,r.bottom-27,cx+cw,r.bottom-3};
    deckPlate(dc,number,RGB(2,11,15),RGB(10,25,29),hot?accent:deckMix(ui::nativePalette.line,deckIvory,.32f),4);
    textFx(dc,deckValue(s,value),number,switched&&value>.5?deckOrange:accent,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
