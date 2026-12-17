#pragma once
#ifdef __APPLE__
#include "macos/native_style_mac.hpp"
#else
#include "window_paint.hpp"
#include "hover_motion.hpp"
#include "ui_typography.hpp"
#include "native_button_icons.hpp"
#include <commctrl.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <string>
#include <vector>

namespace pluto::ui {
using NativePalette=ButtonPalette;
inline NativePalette nativePalette;
inline bool hoverMotionEnabled=true;
inline int hoverMotionLevel=2;
inline std::vector<HWND> hoverWindows;
inline void watchHoverWindow(HWND h){if(std::find(hoverWindows.begin(),hoverWindows.end(),h)==hoverWindows.end())hoverWindows.push_back(h);}
inline void unwatchHoverWindow(HWND h){hoverWindows.erase(std::remove(hoverWindows.begin(),hoverWindows.end(),h),hoverWindows.end());}
inline void setHoverMotion(bool enabled,int level){hoverMotionEnabled=enabled;hoverMotionLevel=level;for(HWND h:hoverWindows)InvalidateRect(h,nullptr,FALSE);}
inline void drawHoverGlow(Gdiplus::Graphics&g,Gdiplus::RectF rect,float amount,int level,COLORREF accent){
    drawButtonHover(g,rect,amount,level,accent);
}
struct NativeBrush {HBRUSH handle=nullptr;COLORREF color=~COLORREF(0);~NativeBrush(){if(handle)DeleteObject(handle);}HBRUSH get(COLORREF value){if(!handle||color!=value){if(handle)DeleteObject(handle);handle=CreateSolidBrush(color=value);}return handle;}};
inline NativeBrush panelBrush,fieldBrush,accentBrush;
inline HFONT nativeFont(){static HFONT font=CreateFontW(-13,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,InterfaceFont);return font;}
inline Gdiplus::Color nativeColor(COLORREF c){return Gdiplus::Color(255,GetRValue(c),GetGValue(c),GetBValue(c));}
inline std::wstring nativeText(HWND h){int n=GetWindowTextLengthW(h);std::wstring s(n+1,L'\0');GetWindowTextW(h,s.data(),n+1);s.resize(n);return s;}
inline bool nativeTipsEnabled=true,nativeTipsRussian=false;
inline HWND nativeTipWindow=nullptr,nativeTipOwner=nullptr;inline std::wstring nativeTipText;
inline void hideNativeTooltip(HWND owner=nullptr){if(owner&&owner!=nativeTipOwner)return;if(nativeTipWindow&&nativeTipOwner){TOOLINFOW info{sizeof info};info.hwnd=nativeTipOwner;info.uId=1;SendMessageW(nativeTipWindow,TTM_TRACKACTIVATE,FALSE,(LPARAM)&info);SendMessageW(nativeTipWindow,TTM_DELTOOLW,0,(LPARAM)&info);}nativeTipOwner=nullptr;}
inline void setNativeTooltips(bool enabled,bool russian){nativeTipsEnabled=enabled;nativeTipsRussian=russian;if(!enabled)hideNativeTooltip();EnumThreadWindows(GetCurrentThreadId(),[](HWND h,LPARAM enabled)->BOOL{wchar_t name[64]{};GetClassNameW(h,name,64);if(!_wcsicmp(name,TOOLTIPS_CLASSW))SendMessageW(h,TTM_ACTIVATE,enabled,0);return TRUE;},enabled);}
inline void showNativeTooltip(HWND owner){
    wchar_t kind[32]{};GetClassNameW(owner,kind,32);if(!nativeTipsEnabled||_wcsicmp(kind,L"BUTTON")||!IsWindowVisible(owner)||!IsWindowEnabled(owner))return;
    auto value=nativeButtonHelp(nativeText(owner),nativeTipsRussian);if(value.empty())return;hideNativeTooltip();
    if(!nativeTipWindow){INITCOMMONCONTROLSEX cc{sizeof cc,ICC_WIN95_CLASSES};InitCommonControlsEx(&cc);nativeTipWindow=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX|TTS_NOANIMATE|TTS_NOFADE,0,0,0,0,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);if(!nativeTipWindow)return;auto theme=LoadLibraryW(L"uxtheme.dll");if(theme){using Fn=HRESULT(WINAPI*)(HWND,LPCWSTR,LPCWSTR);auto fn=(Fn)GetProcAddress(theme,"SetWindowTheme");if(fn)fn(nativeTipWindow,L"",L"");FreeLibrary(theme);}}
    nativeTipText=std::move(value);nativeTipOwner=owner;SendMessageW(nativeTipWindow,TTM_SETTIPBKCOLOR,nativePalette.field,0);SendMessageW(nativeTipWindow,TTM_SETTIPTEXTCOLOR,nativePalette.text,0);SendMessageW(nativeTipWindow,WM_SETFONT,(WPARAM)nativeFont(),FALSE);SendMessageW(nativeTipWindow,TTM_SETMAXTIPWIDTH,0,360*GetDpiForWindow(owner)/96);
    TOOLINFOW info{sizeof info};info.hwnd=owner;info.uId=1;info.uFlags=TTF_TRACK|TTF_ABSOLUTE;info.lpszText=nativeTipText.data();SendMessageW(nativeTipWindow,TTM_DELTOOLW,0,(LPARAM)&info);SendMessageW(nativeTipWindow,TTM_ADDTOOLW,0,(LPARAM)&info);RECT rect{};GetWindowRect(owner,&rect);SendMessageW(nativeTipWindow,TTM_TRACKPOSITION,0,MAKELPARAM(rect.left,rect.bottom+6));SendMessageW(nativeTipWindow,TTM_TRACKACTIVATE,TRUE,(LPARAM)&info);
}
inline void nativeLabel(HDC dc,const std::wstring&text,RECT r,COLORREF color,UINT alignment=DT_LEFT){auto font=(HFONT)SendMessageW(WindowFromDC(dc),WM_GETFONT,0,0);auto old=SelectObject(dc,font?font:nativeFont());SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);DrawTextW(dc,text.c_str(),(int)text.size(),&r,alignment|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);SelectObject(dc,old);}
struct NativeControlState {bool hover=false,ownerDraw=false;HoverEnvelope glow;};
inline void drawNativeWidget(HWND h,HDC dc,float glow=0){
    RECT r{};GetClientRect(h,&r);auto&c=nativePalette;wchar_t kind[64]{};GetClassNameW(h,kind,64);bool button=!_wcsicmp(kind,L"BUTTON"),combo=!_wcsicmp(kind,L"COMBOBOX");if(!button&&!combo)return;
    FillRect(dc,&r,panelBrush.get(c.panel));Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    bool enabled=IsWindowEnabled(h),focus=GetFocus()==h;DWORD style=(DWORD)GetWindowLongPtrW(h,GWL_STYLE);int type=style&BS_TYPEMASK;
    bool radio=button&&(type==BS_RADIOBUTTON||type==BS_AUTORADIOBUTTON);
    bool check=button&&!(style&BS_PUSHLIKE)&&(type==BS_CHECKBOX||type==BS_AUTOCHECKBOX||type==BS_3STATE||type==BS_AUTO3STATE||radio);
    auto rounded=[&](float x,float y,float width,float height,COLORREF color){float d=std::min(10.f,std::min(width,height));if(d<=0)return;Gdiplus::GraphicsPath path;path.AddArc(x,y,d,d,180,90);path.AddArc(x+width-d,y,d,d,270,90);path.AddArc(x+width-d,y+height-d,d,d,0,90);path.AddArc(x,y+height-d,d,d,90,90);path.CloseFigure();Gdiplus::SolidBrush brush(nativeColor(color));g.FillPath(&brush,&path);};
    ButtonState state;state.enabled=enabled;state.focus=focus;state.primary=button&&type==BS_DEFPUSHBUTTON;
    state.selected=button&&(style&BS_PUSHLIKE)&&SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED;
    state.selected|=GetPropW(h,L"Pluto.Selected")!=nullptr;
    state.pressed=button&&(SendMessageW(h,BM_GETSTATE,0,0)&BST_PUSHED);
    state.hover=hoverMotionEnabled&&hoverMotionLevel>0?glow:0;
    if(button&&(check||style&BS_PUSHLIKE)&&!radio)state.tone=ButtonTone::Positive;
    RECT text=r;auto ink=check?(enabled?c.text:c.muted):buttonInk(c,state);
    if(check){int value=(int)SendMessageW(h,BM_GETCHECK,0,0);bool checked=value!=BST_UNCHECKED;float y=(r.bottom-16)/2.f;
        auto mark=state;mark.focus=false;mark.primary=false;mark.selected=checked;
        if(radio){Gdiplus::SolidBrush fill(buttonColor(checked?c.accent:buttonMix(c.panel,c.text,.065f)));Gdiplus::Pen edge(buttonColor(checked?c.accent:buttonMix(c.panel,c.text,.2f)));g.FillEllipse(&fill,1.f,y,16.f,16.f);g.DrawEllipse(&edge,1.f,y,16.f,16.f);if(checked){Gdiplus::SolidBrush dot(buttonColor(buttonInk(c,mark)));g.FillEllipse(&dot,6.f,y+5,6.f,6.f);}}
        else {rounded(1,y,16,16,c.field);Gdiplus::Pen box(buttonColor(c.line));g.DrawRectangle(&box,1.f,y,16.f,16.f);drawButtonChrome(g,{1,y,16,16},c,mark);if(checked){Gdiplus::Pen pen(buttonColor(buttonInk(c,mark)),1.7f);if(value==BST_INDETERMINATE)g.DrawLine(&pen,5.f,y+8,13.f,y+8);else {g.DrawLine(&pen,5.f,y+8,8.f,y+11);g.DrawLine(&pen,8.f,y+11,13.f,y+5);}}}
        text.left+=25;
    }else {if(combo)rounded(0,0,(float)r.right,(float)r.bottom,c.field);drawButtonChrome(g,{0,0,(float)r.right,(float)r.bottom},c,state);if(combo&&!state.focus&&r.right>24&&r.bottom>12){Gdiplus::Pen rim(buttonColor(buttonMix(c.field,c.text,.16f)));g.DrawLine(&rim,8.f,2.f,(float)r.right-8.f,2.f);}text.left+=8;text.right-=combo?28:8;}
    auto font=(HFONT)SendMessageW(h,WM_GETFONT,0,0);auto old=SelectObject(dc,font?font:nativeFont());SetBkMode(dc,TRANSPARENT);SetTextColor(dc,ink);auto value=actionCaption(nativeText(h));
    bool drawn=false;
    if(button&&!check){
        float press=state.pressed?1.f:0.f;
        drawn=drawButtonSymbol(g,{0,press,(float)r.right,(float)r.bottom},value,ink);
        if(!drawn){
            auto icon=nativeActionIcon(value);
            if(icon!=ButtonIcon::None){
                if(r.right<=48){
                    drawPreviewIcon(g,{0,press,(float)r.right,(float)r.bottom},icon,ink);
                    drawn=true;
                }else{
                    SIZE label{};
                    GetTextExtentPoint32W(dc,value.c_str(),int(value.size()),&label);
                    constexpr int iconSize=15,gap=5;
                    if(label.cx+iconSize+gap<=text.right-text.left){
                        const int x=(r.right-label.cx-iconSize-gap)/2;
                        drawPreviewIcon(g,{float(x),press,iconSize,float(r.bottom)},icon,ink);
                        text.left=x+iconSize+gap;
                        text.right=text.left+label.cx+2;
                    }
                }
            }
        }
        if(state.pressed)OffsetRect(&text,0,1);
    }
    if(!drawn)DrawTextW(dc,value.c_str(),(int)value.size(),&text,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|(!combo&&!check?DT_CENTER:DT_LEFT));
    SelectObject(dc,old);
    if(combo)drawPreviewIcon(g,{float(r.right)-26,0,23,float(r.bottom)},ButtonIcon::ChevronDown,ink,12);
    if(hoverMotionEnabled&&hoverMotionLevel==3&&glow>0&&!check)drawButtonHover(g,{0,0,(float)r.right,(float)r.bottom},glow,3,buttonStateAccent(c,state));
    if(focus&&check){Gdiplus::Pen pen(nativeColor(c.accent));g.DrawLine(&pen,25.f,(float)r.bottom-1,(float)r.right,(float)r.bottom-1);}
}
inline LRESULT CALLBACK nativeControlProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
    auto*s=(NativeControlState*)data;
    constexpr UINT_PTR timer=0x564748;
    auto animate=[&]{if(!hoverMotionEnabled||!hoverMotionLevel||!IsWindowEnabled(h)){s->glow.reset();KillTimer(h,timer);}else{s->glow.aim(s->hover,GetTickCount64());if(s->glow.moving)SetTimer(h,timer,hoverMotionLevel==3?16:33,nullptr);else KillTimer(h,timer);}};
    if(msg==WM_PAINT&&!s->ownerDraw){animate();WindowPaintBuffer buffer(h);drawNativeWidget(h,buffer.dc,s->glow.value);return 0;}
    if(msg==WM_PRINTCLIENT){WindowPaintBuffer buffer(h,(HDC)w);if(!s->ownerDraw){animate();drawNativeWidget(h,buffer.dc,s->glow.value);}else{RECT rect{};GetClientRect(h,&rect);FillRect(buffer.dc,&rect,panelBrush.get(nativePalette.panel));DRAWITEMSTRUCT item{};item.CtlType=ODT_BUTTON;item.CtlID=GetDlgCtrlID(h);item.hwndItem=h;item.hDC=buffer.dc;item.rcItem=rect;item.itemAction=ODA_DRAWENTIRE;SendMessageW(GetParent(h),WM_DRAWITEM,item.CtlID,(LPARAM)&item);}return 0;}
    if(msg==WM_TIMER&&w==timer){animate();InvalidateRect(h,nullptr,FALSE);return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_MOUSEMOVE&&!s->hover){s->hover=true;TRACKMOUSEEVENT track{sizeof track,TME_LEAVE|TME_HOVER,h,550};TrackMouseEvent(&track);animate();InvalidateRect(h,nullptr,FALSE);}
    if(msg==WM_MOUSEHOVER){showNativeTooltip(h);return 0;}
    if(msg==WM_MOUSELEAVE){s->hover=false;hideNativeTooltip(h);animate();InvalidateRect(h,nullptr,FALSE);}
    if(msg==WM_LBUTTONDOWN||msg==WM_KILLFOCUS||msg==WM_KEYDOWN)hideNativeTooltip(h);
    bool repaint=msg==WM_SETFOCUS||msg==WM_KILLFOCUS||msg==WM_ENABLE||msg==BM_SETCHECK||msg==BM_SETSTATE||msg==CB_SETCURSEL||msg==WM_SETTEXT||msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP||msg==WM_KEYDOWN||msg==WM_KEYUP||msg==WM_CAPTURECHANGED;
    if(msg==WM_NCDESTROY){hideNativeTooltip(h);KillTimer(h,timer);unwatchHoverWindow(h);RemoveWindowSubclass(h,nativeControlProc,id);delete s;}
    auto result=DefSubclassProc(h,msg,w,l);if(repaint&&IsWindow(h))InvalidateRect(h,nullptr,FALSE);return result;
}
inline LRESULT CALLBACK nativeHeaderProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    if(msg==WM_PAINT||msg==WM_PRINTCLIENT){auto draw=[&](HDC dc){RECT r{};GetClientRect(h,&r);auto&c=nativePalette;FillRect(dc,&r,fieldBrush.get(c.field));
        HBRUSH light=CreateSolidBrush(buttonMix(c.field,c.text,.13f)),edge=CreateSolidBrush(buttonMix(c.field,c.line,.8f));
        RECT top{r.left,r.top,r.right,std::min(r.bottom,r.top+1)},bottom{r.left,std::max(r.top,r.bottom-1),r.right,r.bottom};FillRect(dc,&top,light);FillRect(dc,&bottom,edge);
        for(int i=0;i<Header_GetItemCount(h);i++){RECT cell{};Header_GetItemRect(h,i,&cell);RECT separator{std::max(cell.left,cell.right-1),cell.top,cell.right,cell.bottom};FillRect(dc,&separator,edge);wchar_t value[256]{};HDITEMW item{};item.mask=HDI_TEXT|HDI_FORMAT;item.pszText=value;item.cchTextMax=256;Header_GetItem(h,i,&item);cell.left+=10;if(item.fmt&HDF_SORTUP)wcscat_s(value,L" ↑");if(item.fmt&HDF_SORTDOWN)wcscat_s(value,L" ↓");nativeLabel(dc,value,cell,c.muted);}DeleteObject(light);DeleteObject(edge);};
        if(msg==WM_PRINTCLIENT)draw((HDC)w);else{WindowPaintBuffer buffer(h);draw(buffer.dc);}return 0;}
    if(msg==WM_ERASEBKGND)return 1;if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,nativeHeaderProc,id);return DefSubclassProc(h,msg,w,l);
}
inline LRESULT CALLBACK nativePanelProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
    auto&c=nativePalette;
    if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORBTN||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX){bool field=msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX;SetBkColor((HDC)w,field?c.field:c.panel);SetTextColor((HDC)w,c.text);return (LRESULT)(field?fieldBrush.get(c.field):panelBrush.get(c.panel));}
    if(msg==WM_ERASEBKGND){RECT r{};GetClientRect(h,&r);FillRect((HDC)w,&r,panelBrush.get(c.panel));HBRUSH edge=CreateSolidBrush(buttonMix(c.panel,c.line,.75f));FrameRect((HDC)w,&r,edge);DeleteObject(edge);return 1;}
    if(msg==WM_NOTIFY&&l){auto*n=(NMHDR*)l;if(n->code==NM_CUSTOMDRAW){wchar_t kind[64]{};GetClassNameW(n->hwndFrom,kind,64);if(!_wcsicmp(kind,TRACKBAR_CLASSW)){auto*d=(NMCUSTOMDRAW*)l;if(d->dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;if(d->dwDrawStage==CDDS_ITEMPREPAINT){FillRect(d->hdc,&d->rc,d->dwItemSpec==TBCD_THUMB?accentBrush.get(c.accent):d->dwItemSpec==TBCD_CHANNEL?fieldBrush.get(c.line):panelBrush.get(c.panel));return CDRF_SKIPDEFAULT;}}}}
    if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,nativePanelProc,id);return DefSubclassProc(h,msg,w,l);
}
inline void styleNativeControl(HWND h){
    wchar_t kind[64]{};GetClassNameW(h,kind,64);DWORD_PTR data=0;
    if(!_wcsicmp(kind,L"BUTTON")||!_wcsicmp(kind,L"COMBOBOX")){
        if(!GetWindowSubclass(h,nativeControlProc,0x56414d53,&data)){auto*s=new NativeControlState();s->ownerDraw=!_wcsicmp(kind,L"BUTTON")&&(GetWindowLongPtrW(h,GWL_STYLE)&BS_TYPEMASK)==BS_OWNERDRAW;if(!SetWindowSubclass(h,nativeControlProc,0x56414d53,(DWORD_PTR)s))delete s;else watchHoverWindow(h);}
    }
    if(!_wcsicmp(kind,L"EDIT")||!_wcsicmp(kind,L"LISTBOX")){auto style=GetWindowLongPtrW(h,GWL_STYLE),ex=GetWindowLongPtrW(h,GWL_EXSTYLE);if((style&WS_BORDER)||(ex&WS_EX_CLIENTEDGE)){SetWindowLongPtrW(h,GWL_STYLE,style&~WS_BORDER);SetWindowLongPtrW(h,GWL_EXSTYLE,ex&~WS_EX_CLIENTEDGE);SetWindowPos(h,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);}if(!_wcsicmp(kind,L"EDIT"))SendMessageW(h,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(9,9));}
    if(!_wcsicmp(kind,WC_LISTVIEWW)){ListView_SetBkColor(h,nativePalette.panel);ListView_SetTextBkColor(h,nativePalette.panel);ListView_SetTextColor(h,nativePalette.text);auto header=ListView_GetHeader(h);if(header){SendMessageW(header,WM_SETFONT,(WPARAM)nativeFont(),FALSE);SetWindowSubclass(header,nativeHeaderProc,0x56414d48,0);}}
    auto font=(HFONT)SendMessageW(h,WM_GETFONT,0,0);LOGFONTW info{};
    if(!font||!GetObjectW(font,sizeof(info),&info)||_wcsicmp(info.lfFaceName,InterfaceFont))
        SendMessageW(h,WM_SETFONT,(WPARAM)nativeFont(),FALSE);
}
inline void styleNativePanel(HWND h){
    if(!h)return;SetWindowSubclass(h,nativePanelProc,0x56414d50,0);BOOL dark=buttonLuminance(nativePalette.panel)<.35;DwmSetWindowAttribute(h,20,&dark,sizeof dark);DwmSetWindowAttribute(h,34,&nativePalette.line,sizeof(COLORREF));DwmSetWindowAttribute(h,35,&nativePalette.panel,sizeof(COLORREF));DwmSetWindowAttribute(h,36,&nativePalette.text,sizeof(COLORREF));
    EnumChildWindows(h,[](HWND child,LPARAM)->BOOL{styleNativeControl(child);return TRUE;},0);RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
}
#endif
