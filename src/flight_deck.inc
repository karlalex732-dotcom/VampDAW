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
    Pen mainMarks(ui::buttonColor(deckIvory,245),1.55f),subMarks(ui::buttonColor(ink,210),1.05f),lit(signal,1.65f);
    const int steps=20;
    for(int k=0;k<=steps;k++){
        float v=float(k)/steps;bool big=k%(steps/10)==0;
        bool on=bipolar?(v>=std::min(t,.5f)&&v<=std::max(t,.5f)):v<=t;
        g.DrawLine(on&&hot?&lit:big?&mainMarks:&subMarks,radial(v,big?.805f:.865f),radial(v,big?.997f:.95f));
    }
    SolidBrush contact(Color(55,0,1,3)),shadow(Color(213,1,3,7));
    disc(contact,.85f,R*.105f);disc(contact,.828f,R*.115f);disc(shadow,.78f,R*.11f);
    ring(Color(255,195,191,172),.803f,1.15f);
    LinearGradientBrush bevel(PointF(cx,cy-R),PointF(cx,cy+R),Color(255,180,167,150),Color(255,33,26,23));disc(bevel,.79f);
    SolidBrush outer(Color(255,14,16,19));disc(outer,.756f);
    LinearGradientBrush grip(PointF(cx-R*.55f,cy-R*.84f),PointF(cx+R*.3f,cy+R*.82f),Color(255,99,97,90),Color(255,27,22,19));
    disc(grip,.72f);
    Pen slot(Color(175,4,7,10),std::max(1.25f,R*.10f)),shine(Color(122,201,187,172),1.25f);
    for(int k=0;k<16;k++){
        const float u=k/12.f;
        g.DrawLine(&slot,radial(u,.55f),radial(u,.735f));
        if(R>30)g.DrawLine(&shine,radial(u+.019f,.569f),radial(u+.019f,.708f));
    }
    ring(Color(255,12,10,9),.555f,R*.089f);
    ring(Color(166,164,145,124),.567f,1.25f);
    LinearGradientBrush ivory(PointF(cx-R*.38f,cy-R*.48f),PointF(cx+R*.41f,cy+R*.51f),
        Color(255,255,242,215),Color(255,164,143,118));disc(ivory,.512f);
    ring(Color(255,255,238,208),.497f,1.6f);ring(Color(126,113,89,61),.46f,.65f);
    if(hot)ring(signal,.78f,1.5f);
    Pen indexShadow(Color(225,91,46,22),std::max(3.2f,R*.148f));
    Pen pointer(ui::buttonColor(deckOrange),std::max(2.f,R*.096f));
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
    if(s.unit=="beats"&&ui::language)return digits+(digits==L"1"?L" доля":L" доли");
    return digits+(s.unit.empty()?L"":L" "+wide(s.unit));
}
void deckKey(HDC dc,RECT box,bool on,COLORREF color){
    deckPlate(dc,box,RGB(8,12,17),RGB(35,39,43),RGB(9,10,13),5);
    RECT face{box.left+3,box.top+3+(on?1:0),box.right-3,box.bottom-4};
    auto base=on?color:deckMix(panelColor,RGB(12,14,16),.52f);
    RECT side=face;side.top+=2;side.bottom+=3;
    deckPlate(dc,side,RGB(9,8,7),deckMix(base,RGB(57,26,10),.69f),RGB(5,6,9),4);
    deckPlate(dc,face,deckMix(base,deckIvory,on?.34f:.12f),deckMix(base,RGB(5,6,7),on?.16f:.47f),deckMix(base,deckIvory,.58f),4);
    if(face.right-face.left>14){
        fillFx(dc,{face.left+4,face.top+1,face.right-4,face.top+2},deckMix(base,RGB(255,249,230),on?.81f:.48f));
        fillFx(dc,{face.left+4,face.bottom-2,face.right-4,face.bottom-1},deckMix(base,deckCopper,.49f));
    }
}
// Single-pass, deterministic fine enamel. Only the small reusable grain tile is allocated.
void flightEnamel(HDC dc,int w,int h){
    using namespace Gdiplus;
    constexpr int size=256;
    static auto grain=[]{
        std::array<unsigned int,size*size> data{};
        unsigned seed=0x6ab351u;
        for(auto&v:data){
            seed=seed*1664525u+1013904223u;
            unsigned a=(seed>>26)%10;
            v=(a<<24)|((seed&0x800000u)?(a*0x010101u):0u);
        }
        return data;
    }();
    Bitmap tile(size,size,size*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(grain.data()));
    Graphics g(dc);
#ifdef __APPLE__
    g.TileEnamel(&tile,RectF(4.f,4.f,float(w-8),float(h-8)));
#else
    for(int y=4;y<h-4;y+=size)for(int x=4;x<w-4;x+=size){
        float width=(float)std::min(w-4-x,size),height=(float)std::min(h-4-y,size);
        g.DrawImage(&tile,RectF((float)x,(float)y,width,height),0,0,width,height,UnitPixel);
    }
#endif
}
void deckParameter(NativeEffect&fx,HDC dc,int index,RECT r,bool hot){
    auto&s=fx.spec().parameters[index];double normalized=fx.values[index].load(),value=s.value(normalized);
    const int w=r.right-r.left,h=r.bottom-r.top,cx=(r.left+r.right)/2;
    if(w<55)return;
    const bool binary=s.stepped&&s.low==0&&s.high==1;
    if(h<48){
        // Secondary compressor controls use the same drag, wheel and numeric hit area.
        const bool on=binary&&value>.5;
        auto name=index==5?L"SC":index==4?L"MAKEUP":L"KNEE";
        auto keyColor=on?deckOrange:index==4?deckIvory:deckMix(accent,deckIvory,.37f);
        RECT key{r.left,r.top,r.left+std::min(94,w/2),r.bottom};
        deckKey(dc,key,!binary||on,keyColor);
        textFx(dc,name,key,binary&&!on?deckIvory:RGB(14,22,29),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RECT panel{key.right+3,r.top+3,r.right,r.bottom-3};
        deckPlate(dc,panel,RGB(4,9,14),RGB(8,28,32),hot?accent:deckMix(deckCopper,background,.49f),5);
        textFx(dc,deckValue(s,value),panel,on?deckOrange:accent,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        return;
    }
    if(hot)deckPlate(dc,r,deckMix(panelColor,accent,.11f),background,deckMix(accent,background,.49f),7);
    else {
        fillFx(dc,{r.right-1,r.top+11,r.right,r.bottom-8},RGB(5,11,15));
        fillFx(dc,{r.right,r.top+12,r.right+1,r.bottom-9},deckMix(deckCopper,ink,.14f));
    }
    bool switched=s.stepped&&s.low==0&&s.high==1;
    bool ticks=w>=128&&h>=146&&!switched;
    int side=std::max(30,std::min({h-(ticks?79:55),w-(ticks?51:8),114}));
    const int cy=r.top+(h-54)/2+(ticks?8:0);
    if(switched){
        int a=std::min(side,61)/2;
        deckKey(dc,{cx-a,cy-a,cx+a,cy+a},value>.5,deckOrange);
        RECT lamp{cx-8,cy-3,cx+8,cy+3};
        deckPlate(dc,lamp,value>.5?RGB(255,247,205):RGB(8,14,18),value>.5?deckIvory:panelColor,background,3);
    }else{
        orbitDial(dc,{cx-side/2,cy-side/2,cx+side/2,cy+side/2},normalized,accent,s.low<0&&s.high>0&&std::abs(s.low+s.high)<.001,hot);
        if(ticks){
            auto scaleFont=CreateFontW(16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,ui::InterfaceFont);
            auto old=SelectObject(dc,scaleFont);
            for(int k=0;k<=4;k++){
                double v=s.value(k*.25);
                if(std::abs(v)>=1000)v/=1000.;
                auto label=numberFx(v,(std::abs(v)>.001&&std::abs(v)<1)?(std::abs(v)<.1?2:1):0);
                if(std::abs(s.value(k*.25))>=1000)label+=L"k";
                if(s.name=="Ratio")label+=L":1";
                double angle=(135.+67.5*k)*.017453292519943;
                int tx=cx+(int)std::lround((side*.5+14.)*std::cos(angle)),ty=cy+(int)std::lround((side*.5+10.)*std::sin(angle));
                tx=(int)clamp(tx,r.left+18,r.right-18);
                textFx(dc,label,{tx-18,ty-8,tx+18,ty+8},deckMix(ink,deckIvory,.6f),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            }
            SelectObject(dc,old);DeleteObject(scaleFont);
        }
    }
    int nw=std::min(fx.kind>=3&&fx.kind<=5?57:70,(w-8)/2);
    RECT name{cx-nw,r.bottom-54,cx+nw,r.bottom-31};
    auto caption=wide(s.name);
    if(fx.kind>=3&&fx.kind<=5){
        for(auto&c:caption)if(c>=L'a'&&c<=L'z')c=c-L'a'+L'A';
    }else if(s.name=="External sidechain")caption=ui::language?L"Сайдчейн":L"Sidechain";
    deckPlate(dc,name,RGB(43,47,51),RGB(6,9,12),deckMix(background,deckIvory,.36f),4);
    textFx(dc,caption,name,hot?ink:deckIvory,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    int cw=std::min(fx.kind>=3&&fx.kind<=5?50:58,(w-8)/2);
    RECT number{cx-cw,r.bottom-30,cx+cw,r.bottom-2};
    deckPlate(dc,number,RGB(2,11,15),RGB(10,25,29),hot?accent:deckMix(ui::nativePalette.line,deckIvory,.4f),4);
    auto displayFont=CreateFontW(21,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,ui::InterfaceFont);
    auto savedFont=SelectObject(dc,displayFont);
    textFx(dc,deckValue(s,value),number,switched&&value>.5?deckOrange:accent,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,savedFont);DeleteObject(displayFont);
}
