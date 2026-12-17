#pragma once
#include "../window_paint.hpp"
#include "../ui_typography.hpp"
#include "../hover_motion.hpp"
#include "../native_button_icons.hpp"
#include "platform_mac.hpp"
namespace pluto::ui {
using NativePalette=ButtonPalette;inline NativePalette nativePalette;
inline bool hoverMotionEnabled=true,nativeTipsEnabled=true,nativeTipsRussian=false;inline int hoverMotionLevel=2;
struct NativeBrush{HBRUSH handle=nullptr;COLORREF color=~COLORREF(0);~NativeBrush(){if(handle)DeleteObject(handle);}HBRUSH get(COLORREF value){if(!handle||color!=value){if(handle)DeleteObject(handle);handle=CreateSolidBrush(color=value);}return handle;}};
inline NativeBrush panelBrush,fieldBrush,accentBrush;
inline HFONT nativeFont(){static auto font=CreateFontW(-13,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,0,0,InterfaceFont);return font;}
inline Gdiplus::Color nativeColor(COLORREF c){return Gdiplus::Color(255,GetRValue(c),GetGValue(c),GetBValue(c));}
inline std::wstring nativeText(HWND h){int n=GetWindowTextLengthW(h);std::wstring text(n+1,L'\0');auto count=GetWindowTextW(h,text.data(),text.size());text.resize(count);return text;}
inline void watchHoverWindow(HWND){}inline void unwatchHoverWindow(HWND){}inline void setHoverMotion(bool enabled,int level){hoverMotionEnabled=enabled;hoverMotionLevel=level;}
inline void hideNativeTooltip(HWND=nullptr){}inline void showNativeTooltip(HWND){}
inline void setNativeTooltips(bool enabled,bool russian){
    nativeTipsEnabled=enabled;nativeTipsRussian=russian;
    EnumWindows([](HWND window,LPARAM)->BOOL{mac::setNativeAppearance(window,nativePalette.panel,nativePalette.text,nativePalette.accent);return TRUE;},0);
}
inline void drawHoverGlow(Gdiplus::Graphics&g,Gdiplus::RectF r,float amount,int level,COLORREF accent){drawButtonHover(g,r,amount,level,accent);}
inline void nativeLabel(HDC dc,const std::wstring&text,RECT r,COLORREF color,UINT align=DT_LEFT){auto old=SelectObject(dc,nativeFont());SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);DrawTextW(dc,text.c_str(),-1,&r,align|DT_SINGLELINE|DT_VCENTER);SelectObject(dc,old);}
inline void styleNativeControl(HWND h){if(!h)return;mac::setNativeAppearance(h,nativePalette.panel,nativePalette.text,nativePalette.accent);}
inline void styleNativePanel(HWND h){if(!h)return;mac::setNativeAppearance(h,nativePalette.panel,nativePalette.text,nativePalette.accent);InvalidateRect(h,nullptr,FALSE);}
}
