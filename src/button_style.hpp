#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include "button_icons.hpp"

namespace pluto::ui {
// Shared keycaps for the Flight Deck, native controls and painted tools.
// The panel, legends and functional colours always follow the active palette.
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
    // Contrast tests are repeated for every lit switch in the mixer.
    static const auto linear=[]{
        std::array<double,256> result{};
        for(size_t i=0;i<result.size();++i){
            double n=i/255.;result[i]=n<=.04045?n/12.92:std::pow((n+.055)/1.055,2.4);
        }
        return result;
    }();
    return .2126*linear[GetRValue(c)]+.7152*linear[GetGValue(c)]+.0722*linear[GetBValue(c)];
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
    if(s.selected||s.primary){
        auto ink=buttonStateAccent(p,s);
        const double light=buttonLuminance(buttonColours(p,s).face);
        // Black and white offer equal contrast at luminance sqrt(.05*1.05)-.05.
        const auto limit=light<.17913?RGB(255,255,255):RGB(0,0,0);
        for(int n=0;n<12;++n){
            const double i=buttonLuminance(ink);
            // Leave room for the brighter bevel above the centre of the key.
            if((std::max(i,light)+.05)/(std::min(i,light)+.05)>=4.9)return ink;
            ink=buttonMix(ink,limit,.2f);
        }
        return limit;
    }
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
    const bool switchRole=state.tone==ButtonTone::Warning||state.tone==ButtonTone::Solo||
        state.tone==ButtonTone::Monitor||state.tone==ButtonTone::Record||state.tone==ButtonTone::Freeze;
    const bool compact=rect.Width<25||rect.Height<23||(switchRole&&rect.Height<28);
    const bool engaged=state.enabled&&(state.selected||state.primary||state.hover>.001f||state.pressed);
    // Large icon keys sit in individual wells. Wider navigation tabs share
    // their rail. Limit the treatment to normal button heights, so previews,
    // checkboxes, step cells and narrow channel switches can stay borderless.
    const bool hardware=state.enabled&&!compact&&rect.Height>=27&&rect.Height<=52&&rect.Width>=28;
    const bool key=hardware&&rect.Width<=rect.Height*1.52f&&rect.Width>=rect.Height*.77f;
    const bool tab=hardware&&!key&&rect.Width<=rect.Height*2.15f;
    const bool action=hardware&&!key&&!tab&&rect.Width<=rect.Height*18.f;
    if(!key&&!tab&&!action&&!engaged&&!state.focus)return;
    const bool down=state.enabled&&state.pressed;
    const bool lit=state.enabled&&(state.selected||state.primary);
    auto save=g.Save();g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    const float radius=std::min(buttonRadius(rect),compact?4.f:key?5.f:6.f);
    if(key||tab||action){
        using namespace Gdiplus;
        const auto tone=buttonStateAccent(p,state);
        // Blackened steel has a much less saturated reflection than the
        // cabinet itself. Respect custom light panels with dark legends.
        const bool night=buttonLuminance(p.panel)<.15;
        const auto dark=buttonMix(p.panel,RGB(1,3,5),night?.92f:.23f);
        const auto steel=buttonMix(p.text,RGB(177,196,211),.80f);
        const auto copper=buttonMix(p.line,RGB(148,92,55),.86f);
        const float amount=std::clamp(state.hover,0.f,1.f);
        const auto shell=night?buttonMix(RGB(23,31,37),p.panel,.23f):p.field;
        auto face=buttonMix(shell,tone,(lit?.12f:0.f)+(down?.085f:.04f*amount));
        if(amount>0)face=buttonMix(face,p.text,.042f*amount);
        const float inset=key?2.1f:tab?1.15f:1.f;
        const float shift=down?(key?1.15f:.65f):0.f;
        RectF cap(rect.X+inset,rect.Y+inset+shift,rect.Width-2*inset,rect.Height-2*inset-(key?1.6f:.7f));
        GraphicsPath outline;buttonPath(outline,cap,radius-1.f);
        // A wide stroke behind the cap gives depth without a second path.
        // All strokes stay within the hit rectangle on both GDI+ and Quartz.
        Pen socket(buttonColor(lit?buttonMix(dark,tone,.22f):dark),key?3.8f:1.9f);
        g.DrawPath(&socket,&outline);
        auto top=buttonMix(face,lit?tone:steel,down?.01f:lit?.056f:key?.05f:.068f);
        auto bottom=buttonMix(face,dark,down?.25f:lit?.13f:.16f);
        if(down)std::swap(top,bottom);
        LinearGradientBrush surface(PointF(0.f,cap.Y-.6f),PointF(0.f,cap.GetBottom()+.6f),
            buttonColor(top),buttonColor(bottom));
        g.FillPath(&surface,&outline);
        auto neutral=buttonMix(face,steel,key?.30f:tab?.21f:.24f);
        auto edge=buttonMix(neutral,tone,lit?.86f:amount*.68f);
        Pen rim(buttonColor(edge),1.f);g.DrawPath(&rim,&outline);
        const float x=cap.X+radius-1.f,right=cap.GetRight()-radius+1.f;
        // One specular ridge and an amber undercut. Both use straight
        // strokes so the bevel needs no extra gradient or clipping path.
        const auto ridge=lit?buttonMix(tone,RGB(249,249,236),.67f):steel;
        Pen highlight(buttonColor(down?dark:ridge,down?210:lit?208:key?145:121),1.25f);
        g.DrawLine(&highlight,x,cap.Y+.65f,right,cap.Y+.65f);
        Pen lip(buttonColor(lit?tone:down?steel:copper,down?110:lit?232:key?190:146),1.35f);
        float y=cap.GetBottom()+(down?0.f:key?1.f:.46f);
        g.DrawLine(&lip,x,y,right,y);
        if(lit&&!down){
            Pen glow(buttonColor(tone,66),2.f);
            g.DrawLine(&glow,x,cap.GetBottom()-1.15f,right,cap.GetBottom()-1.15f);
        }
        if(state.focus){
            Pen focus(buttonColor(buttonInk(p,state),224),1.5f);
            g.DrawPath(&focus,&outline);
        }
        g.Restore(save);return;
    }
    const auto colours=buttonColours(p,state);
    const auto face=colours.face;
    Gdiplus::GraphicsPath outer;
    buttonPath(outer,{rect.X+.5f,rect.Y+.5f,rect.Width-1.f,rect.Height-1.f},radius);
    if(engaged){Gdiplus::SolidBrush fill(buttonColor(face));g.FillPath(&fill,&outer);}
    if(compact&&engaged&&rect.Width>=20&&rect.Height>=21){
        Gdiplus::Pen rim(buttonColor(colours.border),1.f);g.DrawPath(&rim,&outer);
    }
    if(!compact&&engaged){
        // A single outline and two short edges suggest a metal bezel without
        // gradients, textures or per-frame cached surfaces.
        const auto neutralBorder=buttonMix(p.line,p.text,.12f);
        const auto border=engaged?buttonMix(neutralBorder,colours.border,.6f):neutralBorder;
        Gdiplus::Pen rim(buttonColor(border),1.f);g.DrawPath(&rim,&outer);
        const float inset=std::max(3.f,radius);
        const auto top=buttonMix(face,down?p.line:p.text,down?.42f:.27f);
        const auto bottom=buttonMix(face,down?p.text:p.line,down?.18f:.52f);
        Gdiplus::Pen upper(buttonColor(top),1.f),lower(buttonColor(bottom),1.f);
        g.DrawLine(&upper,rect.X+inset,rect.Y+1.5f,rect.GetRight()-inset,rect.Y+1.5f);
        g.DrawLine(&lower,rect.X+inset,rect.GetBottom()-1.5f,rect.GetRight()-inset,rect.GetBottom()-1.5f);
        if(state.enabled&&state.selected){
            Gdiplus::SolidBrush indicator(buttonColor(buttonInk(p,state),190));
            float w=std::min(15.f,rect.Width*.30f);
            g.FillRectangle(&indicator,rect.X+(rect.Width-w)/2,rect.GetBottom()-2.4f,w,1.f);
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
