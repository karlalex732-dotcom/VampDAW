#pragma once
#include "compat/windows.h"
namespace pluto {
class WindowPaintBuffer{
    HWND window;PAINTSTRUCT paint{};HDC target;RECT rect{};bool supplied;
public:HDC dc=nullptr;
    explicit WindowPaintBuffer(HWND h,HDC destination=nullptr):window(h),supplied(destination!=nullptr){target=destination?destination:BeginPaint(h,&paint);GetClientRect(h,&rect);dc=SWELL_CreateMemContext(target,std::max(1,rect.right),std::max(1,rect.bottom));}
    ~WindowPaintBuffer(){if(dc){BitBlt(target,0,0,rect.right,rect.bottom,dc,0,0,0);SWELL_DeleteGfxContext(dc);}if(!supplied)EndPaint(window,&paint);}
};
class WindowPaintRegion{HDC target;RECT rect;public:HDC dc=nullptr;WindowPaintRegion(HDC to,const RECT&r):target(to),rect(r){if(r.right>r.left&&r.bottom>r.top)dc=SWELL_CreateMemContext(to,r.right-r.left,r.bottom-r.top);}bool valid()const{return dc!=nullptr;}~WindowPaintRegion(){if(dc){BitBlt(target,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,dc,0,0,0);SWELL_DeleteGfxContext(dc);}}};
}
