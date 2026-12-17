#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <memory>
#include <string>

namespace pluto::ui {
inline constexpr wchar_t InterfaceFont[] = L"Manrope";

#ifndef __APPLE__
inline void loadInterfaceFonts(Gdiplus::PrivateFontCollection* collection=nullptr) {
    auto module=GetModuleHandleW(nullptr);
    for(int id : {221,222}){
        auto resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
        if(!resource)continue;
        auto size=SizeofResource(module,resource);
        auto data=LockResource(LoadResource(module,resource));
        if(!data||!size)continue;
        if(collection)collection->AddMemoryFont(data,size);
        else {DWORD fonts=0;AddFontMemResourceEx(data,size,nullptr,&fonts);}
    }
}

inline Gdiplus::PrivateFontCollection& interfaceFonts() {
    // All cached faces use this process-local collection.
    static auto* fonts=[]{
        auto* collection=new Gdiplus::PrivateFontCollection;
        loadInterfaceFonts(collection);
        return collection;
    }();
    return *fonts;
}
#endif

inline std::unique_ptr<Gdiplus::Font> makeInterfaceFont(float size,bool bold=false) {
    auto style=bold?Gdiplus::FontStyleBold:Gdiplus::FontStyleRegular;
#ifdef __APPLE__
    return std::make_unique<Gdiplus::Font>(InterfaceFont,size,style,Gdiplus::UnitPixel);
#else
    Gdiplus::FontFamily family(InterfaceFont,&interfaceFonts());
    auto font=std::make_unique<Gdiplus::Font>(&family,size,style,Gdiplus::UnitPixel);
    if(font->GetLastStatus()==Gdiplus::Ok)return font;
    return std::make_unique<Gdiplus::Font>(L"Segoe UI",size,style,Gdiplus::UnitPixel);
#endif
}

inline std::wstring actionCaption(std::wstring text) {
    while(!text.empty()&&(text.back()==L'…'||text.back()==L' '))text.pop_back();
    if(text.size()>=3&&text.compare(text.size()-3,3,L"...")==0)text.resize(text.size()-3);
    return text;
}
}
