#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <string>
#include "button_icons.hpp"

namespace pluto::ui {
// Signal icons: shared, inexpensive chrome for painted and native controls.
// Theme colours remain user-controlled; no timers, textures or blurred surfaces.
struct ButtonPalette {
    COLORREF panel=RGB(22,21,29),field=RGB(30,27,37),line=RGB(47,41,54),
        text=RGB(234,225,235),muted=RGB(139,131,150),accent=RGB(215,67,98);
};
enum class ButtonTone { Accent, Positive, Record, Warning, Solo, Monitor, Blue, Purple, Freeze };
struct ButtonState {
    bool selected=false,primary=false,pressed=false,enabled=true,focus=false;
    float hover=0;
    ButtonTone tone=ButtonTone::Accent;
};
inline COLORREF buttonMix(COLORREF a,COLORREF b,float t){
    t=std::clamp(t,0.f,1.f);
    return RGB((BYTE)std::lround(GetRValue(a)+(GetRValue(b)-GetRValue(a))*t),
        (BYTE)std::lround(GetGValue(a)+(GetGValue(b)-GetGValue(a))*t),
        (BYTE)std::lround(GetBValue(a)+(GetBValue(b)-GetBValue(a))*t));
}
inline Gdiplus::Color buttonColor(COLORREF c,BYTE opacity=255){return Gdiplus::Color(opacity,GetRValue(c),GetGValue(c),GetBValue(c));}
struct ButtonMetrics {static constexpr float radius=8,compact=27,normal=33,icon=15,gap=7,padding=12;};
inline float buttonRadius(const Gdiplus::RectF&r){return std::max(0.f,std::min(r.Height<=22?5.f:ButtonMetrics::radius,(std::min(r.Width,r.Height)-1)*.5f));}
inline void buttonPath(Gdiplus::GraphicsPath&path,Gdiplus::RectF r,float radius){
    if(r.Width<=0||r.Height<=0)return;
    float d=std::max(0.f,std::min(radius*2,std::min(r.Width,r.Height)));
    if(d<.5f){path.AddRectangle(r);return;}
    path.AddArc(r.X,r.Y,d,d,180,90);path.AddArc(r.GetRight()-d,r.Y,d,d,270,90);
    path.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0,90);path.AddArc(r.X,r.GetBottom()-d,d,d,90,90);path.CloseFigure();
}
inline double buttonLuminance(COLORREF c){
    auto linear=[](BYTE v){double n=v/255.;return n<=.04045?n/12.92:std::pow((n+.055)/1.055,2.4);};
    return .2126*linear(GetRValue(c))+.7152*linear(GetGValue(c))+.0722*linear(GetBValue(c));
}
inline bool buttonDefaultAccent(const ButtonPalette&p){return p.accent==RGB(215,67,98);}
inline COLORREF buttonAccent(const ButtonPalette&p){return buttonDefaultAccent(p)?RGB(229,72,112):p.accent;}
inline COLORREF buttonStateAccent(const ButtonPalette&p,const ButtonState&s){
    switch(s.tone){
        case ButtonTone::Positive:return RGB(73,201,139);
        case ButtonTone::Record:return RGB(229,72,112);
        case ButtonTone::Warning:return RGB(240,163,77);
        case ButtonTone::Solo:return RGB(231,204,97);
        case ButtonTone::Monitor:return RGB(72,199,199);
        case ButtonTone::Blue:return RGB(110,159,232);
        case ButtonTone::Purple:return RGB(179,146,237);
        case ButtonTone::Freeze:return RGB(132,224,250);
        default:return buttonAccent(p);
    }
}
inline COLORREF buttonTextInk(const ButtonPalette&p){return p.panel==RGB(22,21,29)&&buttonDefaultAccent(p)?RGB(243,238,244):p.text;}
struct ButtonColours {COLORREF face,border;};
inline ButtonColours buttonColours(const ButtonPalette&p,ButtonState state={}){
    float hover=state.enabled?std::clamp(state.hover,0.f,1.f):0;
    COLORREF face=p.panel,accent=buttonStateAccent(p,state);
    bool on=state.enabled&&(state.selected||state.primary);
    if(on)face=buttonMix(p.panel,accent,.145f);
    if(hover>0)face=buttonMix(face,p.text,.065f*hover);
    if(state.enabled&&state.pressed)face=buttonMix(face,accent,.13f);
    if(!state.enabled)face=buttonMix(p.panel,face,.38f);
    return{face,buttonMix(face,accent,on?.46f:.29f*hover)};
}
inline COLORREF buttonInk(const ButtonPalette&p,const ButtonState&s){
    if(!s.enabled)return buttonMix(p.panel,buttonTextInk(p),.38f);
    if(s.selected||s.primary){auto ink=buttonStateAccent(p,s);double light=buttonLuminance(buttonColours(p,s).face);for(int n=0;n<12;n++){double i=buttonLuminance(ink);if((std::max(i,light)+.05)/(std::min(i,light)+.05)>=4.5)break;ink=buttonMix(ink,light<.35?RGB(255,255,255):RGB(0,0,0),.2f);}return ink;}
    return buttonTextInk(p);
}
// At 256 steps a cell can be only 2–5 px wide. Reuse brushes for the row and
// avoid thousands of rounded paths and graphics-state allocations per frame.
class DenseButtonPaint {
    Gdiplus::SolidBrush face,border;
public:
    DenseButtonPaint(const ButtonPalette&p,ButtonState state={}):face(buttonColor(state.selected?buttonMix(p.panel,buttonStateAccent(p,state),.65f):buttonMix(p.panel,p.text,.09f))),border(buttonColor(p.line)){}
    void draw(Gdiplus::Graphics&g,const Gdiplus::RectF&r){
        if(r.Width<=0||r.Height<=0)return;
        g.FillRectangle(&border,r);float edge=std::min(.7f,r.Width*.19f);
        g.FillRectangle(&face,r.X+edge,r.Y+1,r.Width-edge*2,std::max(0.f,r.Height-2));
    }
};
inline void drawButtonChrome(Gdiplus::Graphics&g,Gdiplus::RectF rect,const ButtonPalette&p,ButtonState state={}){
    if(rect.Width<2||rect.Height<2)return;
    if(!state.selected&&!state.primary&&state.hover<=.001f&&!state.pressed&&!state.focus)return;
    auto colours=buttonColours(p,state);auto face=colours.face;
    auto save=g.Save();g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::GraphicsPath outer;buttonPath(outer,rect,buttonRadius(rect));
    if((state.selected||state.primary)&&rect.Height>=23){
        const auto tone=buttonStateAccent(p,state);
        Gdiplus::LinearGradientBrush light(Gdiplus::PointF(rect.X,rect.Y-1),Gdiplus::PointF(rect.X,rect.GetBottom()+1),
            buttonColor(buttonMix(face,tone,.045f)),buttonColor(buttonMix(face,p.panel,.27f)));
        g.FillPath(&light,&outer);
    }else if(state.selected||state.primary||state.hover>.001f||state.pressed){
        Gdiplus::SolidBrush fill(buttonColor(face));g.FillPath(&fill,&outer);
    }
    if(rect.Height>=21&&rect.Width>=20&&(state.selected||state.primary||state.hover>.001f)){
        Gdiplus::GraphicsPath contour;
        buttonPath(contour,{rect.X+.6f,rect.Y+.6f,rect.Width-1.2f,rect.Height-1.2f},buttonRadius(rect)-.5f);
        Gdiplus::Pen rim(buttonColor(colours.border),1.f);g.DrawPath(&rim,&contour);
        if(state.selected&&rect.Height>=23){
            Gdiplus::SolidBrush indicator(buttonColor(buttonInk(p,state)));
            float w=std::min(17.f,rect.Width*.38f);
            g.FillRectangle(&indicator,rect.X+(rect.Width-w)/2,rect.GetBottom()-2.35f,w,1.8f);
        }
    }
    if(state.focus){Gdiplus::GraphicsPath focus;buttonPath(focus,{rect.X+2,rect.Y+2,rect.Width-4,rect.Height-4},std::max(0.f,buttonRadius(rect)-1));Gdiplus::Pen ring(buttonColor(buttonInk(p,state),190),1);g.DrawPath(&ring,&focus);}
    g.Restore(save);
}
inline void drawButtonHover(Gdiplus::Graphics&g,Gdiplus::RectF rect,float amount,int level,COLORREF accent){
    if(amount<=0||level<=0||rect.Width<=2||rect.Height<=2)return;
    if(accent==RGB(215,67,98))accent=RGB(229,72,112);auto saved=g.Save();g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    float power=std::clamp(amount,0.f,1.f)*(level==3?1.f:level==2?.8f:.6f);
    Gdiplus::GraphicsPath path;buttonPath(path,{rect.X+.5f,rect.Y+.5f,rect.Width-1,rect.Height-1},buttonRadius(rect));
    Gdiplus::Pen edge(buttonColor(accent,(BYTE)(160*power)),1);g.DrawPath(&edge,&path);
    if(level==3){
        auto clip=g.Save();g.SetClip(rect,Gdiplus::CombineModeIntersect);
        Gdiplus::Pen glow(buttonColor(accent,(BYTE)(22*power)),4);g.DrawPath(&glow,&path);
        float span=std::min(44.f,rect.Width*.35f)*power;
        Gdiplus::LinearGradientBrush sheen(Gdiplus::PointF(rect.X+4,rect.Y+2),Gdiplus::PointF(rect.X+4+std::max(1.f,span),rect.Y+2),buttonColor(accent,0),buttonColor(accent,(BYTE)(170*power)));
        g.FillRectangle(&sheen,rect.X+4,rect.Y+1,span,1.f);
        float arm=std::min(7.f,std::min(rect.Width,rect.Height)*.19f)*power;
        Gdiplus::Pen corner(buttonColor(accent,(BYTE)(170*power)),1.2f);
        g.DrawLine(&corner,rect.GetRight()-3-arm,rect.GetBottom()-3,rect.GetRight()-3,rect.GetBottom()-3);
        g.DrawLine(&corner,rect.GetRight()-3,rect.GetBottom()-3-arm,rect.GetRight()-3,rect.GetBottom()-3);
        g.Restore(clip);
    }
    g.Restore(saved);
}
// Crisp transport/navigation symbols use the same proportions at every UI scale.
inline bool drawButtonSymbol(Gdiplus::Graphics&g,Gdiplus::RectF r,const std::wstring&label,COLORREF ink){
    ButtonIcon icon=ButtonIcon::None;
    if(label==L"▶"||label==L"►")icon=ButtonIcon::Play;else if(label==L"Ⅱ"||label==L"⏸")icon=ButtonIcon::Pause;
    else if(label==L"■"||label==L"⏹")icon=ButtonIcon::Square;else if(label==L"●"||label==L"⏺")icon=ButtonIcon::Circle;
    else if(label==L"+")icon=ButtonIcon::Plus;else if(label==L"−"||label==L"-")icon=ButtonIcon::Minus;
    else if(label==L"×"||label==L"✕")icon=ButtonIcon::X;else if(label==L"‹"||label==L"◀"||label==L"←")icon=ButtonIcon::ChevronLeft;
    else if(label==L"›"||label==L"→")icon=ButtonIcon::ChevronRight;else if(label==L"▾"||label==L"⌄")icon=ButtonIcon::ChevronDown;else if(label==L"▴")icon=ButtonIcon::ChevronUp;
    else if(label==L"↑")icon=ButtonIcon::ArrowUpToLine;else if(label==L"↓")icon=ButtonIcon::ArrowDownToLine;
    else if(label==L"□"||label==L"⛶")icon=ButtonIcon::Maximize2;else if(label==L"↶"||label==L"↺")icon=ButtonIcon::Undo2;else if(label==L"↷")icon=ButtonIcon::Redo2;
    else if(label==L"★"||label==L"☆")icon=ButtonIcon::Star;else if(label==L"…"||label==L"⋯")icon=ButtonIcon::Ellipsis;
    else if(label==L"↻")icon=ButtonIcon::RefreshCw;
    if(icon==ButtonIcon::None)return false;drawPreviewIcon(g,r,icon,ink,r.Height>=35?17:15);return true;
}
inline void drawEditorTool(Gdiplus::Graphics&g,Gdiplus::RectF r,int tool,COLORREF ink){
    constexpr ButtonIcon icons[]={ButtonIcon::Pencil,ButtonIcon::Paintbrush,ButtonIcon::BoxSelect,ButtonIcon::Scissors,ButtonIcon::VolumeX,ButtonIcon::Play,ButtonIcon::ZoomIn};
    if(tool>=0&&tool<7)drawPreviewIcon(g,r,icons[tool],ink);
}
}
