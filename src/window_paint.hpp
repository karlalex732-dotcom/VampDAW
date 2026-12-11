#pragma once
#ifdef __APPLE__
#include "macos/window_paint_mac.hpp"
#else
#include <windows.h>
#include <algorithm>

namespace vamp {
inline HBITMAP createPaintBitmap(HDC target,int width,int height,void**pixels=nullptr){
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=std::max(1,width);info.bmiHeader.biHeight=-std::max(1,height);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void*data=nullptr;
    auto bitmap=CreateDIBSection(target,&info,DIB_RGB_COLORS,&data,nullptr,0);if(pixels)*pixels=data;return bitmap;
}
class WindowPaintBuffer {
    HWND window;PAINTSTRUCT paint{};HDC target;HBITMAP bitmap,old;RECT rect{};bool supplied=false;
public:
    HDC dc;
    explicit WindowPaintBuffer(HWND h,HDC destination=nullptr):window(h),supplied(destination!=nullptr){target=destination?destination:BeginPaint(h,&paint);GetClientRect(h,&rect);dc=CreateCompatibleDC(target);bitmap=createPaintBitmap(target,rect.right,rect.bottom);old=(HBITMAP)SelectObject(dc,bitmap);}
    ~WindowPaintBuffer(){BitBlt(target,0,0,rect.right,rect.bottom,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);if(!supplied)EndPaint(window,&paint);}
};
// Draw a small status region off screen and publish it in one transfer.
// The caller must initialize the whole bitmap before this scope ends.
class WindowPaintRegion {
    HDC target;RECT rect;HBITMAP bitmap=nullptr,old=nullptr;
public:
    HDC dc=nullptr;
    WindowPaintRegion(HDC destination,const RECT&bounds):target(destination),rect(bounds){
        if(!target||rect.right<=rect.left||rect.bottom<=rect.top)return;
        dc=CreateCompatibleDC(target);if(!dc)return;
        bitmap=createPaintBitmap(target,rect.right-rect.left,rect.bottom-rect.top);
        if(bitmap)old=(HBITMAP)SelectObject(dc,bitmap);
    }
    bool valid()const{return dc&&bitmap&&old&&old!=(HBITMAP)HGDI_ERROR;}
    ~WindowPaintRegion(){
        if(valid()){BitBlt(target,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,dc,0,0,SRCCOPY);SelectObject(dc,old);}
        if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);
    }
    WindowPaintRegion(const WindowPaintRegion&)=delete;
    WindowPaintRegion&operator=(const WindowPaintRegion&)=delete;
};
}
#endif
