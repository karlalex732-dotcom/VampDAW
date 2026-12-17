#pragma once
#include <gdiplus.h>
#include <algorithm>
namespace pluto::ui {
// Borrowed from the application: decoded once, shared by every editor and effect.
// The owner clears this pointer before shutting down its graphics runtime.
inline Gdiplus::Bitmap*brandArtwork=nullptr;
inline bool drawBrandArtwork(Gdiplus::Graphics&g,Gdiplus::RectF bounds,float opacity=1){
    auto*image=brandArtwork;if(!image||bounds.Width<=0||bounds.Height<=0)return false;
    Gdiplus::ImageAttributes attributes;Gdiplus::ColorMatrix matrix{};
    for(int i=0;i<5;i++)matrix.m[i][i]=1;
    matrix.m[3][3]=std::clamp(opacity,0.f,1.f);attributes.SetColorMatrix(&matrix);
    g.DrawImage(image,bounds,0,0,image->GetWidth(),image->GetHeight(),Gdiplus::UnitPixel,&attributes);
    return true;
}
}
