#pragma once
#include "model.hpp"
#include "branding.hpp"
#include "ui_typography.hpp"
#include <map>
#include <cwctype>
#include <unordered_map>

namespace vamp::ui {
inline int language=1; // 0 English, 1 Russian. Project data is never changed.
struct Translation{const wchar_t*source;const wchar_t*target;};
inline const Translation english[]={
#include "locale_en.inc"
};
inline const Translation russian[]={
#include "locale_ru.inc"
#include "locale_oracle_ru.inc"
#include "locale_ui048_ru.inc"
#include "locale_ui049_ru.inc"
#include "locale_ui0410_ru.inc"
#include "locale_ui0411_ru.inc"
#include "locale_ui0412_ru.inc"
#include "locale_ui0414_ru.inc"
#include "locale_ui0415_ru.inc"
#include "locale_ui0417_ru.inc"
#include "locale_ui0418_ru.inc"
#include "locale_ui0419_ru.inc"
#include "locale_ui0421_ru.inc"
#include "locale_ui050_ru.inc"
#include "locale_ui056_ru.inc"
};
// Short captions take precedence over the fragment dictionaries. Never pass a
// translated label back through the fragment matcher (especially for mixed scripts).
struct Caption { const wchar_t* key; const wchar_t* en; const wchar_t* ru; };
inline constexpr Caption captions[]={
#include "interface_copy.inc"
};
inline const Caption* exactCaption(const std::wstring& key){
    static const auto index=[]{
        std::unordered_map<std::wstring,const Caption*> labels;
        for(const auto& row:captions)labels.emplace(row.key,&row);
        return labels;
    }();
    auto found=index.find(key);
    return found==index.end()?nullptr:found->second;
}
inline std::wstring counted(int value,const wchar_t* one,const wchar_t* many,
                             const wchar_t* singular,const wchar_t* few,const wchar_t* plural){
    int last=value%10,tens=value%100;
    auto unit=language?(tens>=11&&tens<=14?plural:last==1?singular:last>=2&&last<=4?few:plural)
                      :(value==1?one:many);
    return std::to_wstring(value)+L" "+unit;
}
inline std::wstring barCount(int bars){
    return counted(bars,L"bar",L"bars",L"такт",L"такта",L"тактов");
}
inline std::wstring pluginCount(int plugins){
    return counted(plugins,L"plug-in",L"plug-ins",L"плагин",L"плагина",L"плагинов");
}
inline std::wstring patternLabel(int index){
    return (language?L"Пат. ":L"Pat. ")+std::to_wstring(index);
}
inline std::wstring displayKeys(std::wstring text){
#ifdef __APPLE__
    replaceBrandText(text,L"Ctrl+Alt+Z",L"Cmd+Z");
    replaceBrandText(text,L"Ctrl+Y",L"Cmd+Shift+Z");
    replaceBrandText(text,L"Ctrl",L"Cmd");
    replaceBrandText(text,L"Alt+",L"Option+");
    replaceBrandText(text,L"Alt ",L"Option ");
#endif
    return text;
}
inline bool latin(wchar_t c){return(c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z');}
inline std::wstring translate(const std::wstring&value){
    // Painting reuses the same captions thousands of times. Keep the cache
    // bounded and local to the calling thread; language is part of its key.
    struct Cache{int language=-1;std::unordered_map<std::wstring,std::wstring>values;};
    thread_local Cache cache;if(cache.language!=language){cache.values.clear();cache.language=language;}
    if(auto found=cache.values.find(value);found!=cache.values.end())return found->second;
    using Index=std::map<wchar_t,std::vector<const Translation*>>;
    static auto index=[](auto&entries){Index result;for(auto&entry:entries)if(*entry.source)result[*entry.source].push_back(&entry);for(auto&[ch,rows]:result)std::stable_sort(rows.begin(),rows.end(),[](auto*a,auto*b){return wcslen(a->source)>wcslen(b->source);});return result;};
    static auto en=index(english),ru=index(russian);
    auto apply=[](const Index&entries,const std::wstring&text){std::wstring result;result.reserve(text.size()+32);for(size_t i=0;i<text.size();){const Translation*found=nullptr;auto candidates=entries.find(text[i]);if(candidates!=entries.end())for(auto*row:candidates->second){size_t n=wcslen(row->source);if(text.compare(i,n,row->source))continue;if(latin(row->source[0])&&i&&latin(text[i-1]))continue;if(latin(row->source[n-1])&&i+n<text.size()&&latin(text[i+n]))continue;found=row;break;}if(found){result+=found->target;i+=wcslen(found->source);}else result+=text[i++];}return result;};
    std::wstring result;
    if(const auto* row=exactCaption(value))result=language?row->ru:row->en;
    else {
        const auto canonical=apply(en,value);
        if(const auto* row=exactCaption(canonical))result=language?row->ru:row->en;
        else result=plutoDisplayText(language?apply(ru,canonical):canonical);
    }
    result=displayKeys(std::move(result));
    if(!language){
        replaceBrandText(result,L"User Sounds folder",L"Your sounds folder");
        replaceBrandText(result,L"User Sounds",L"Your Sounds");
        replaceBrandText(result,L"User Plugins",L"Your Plugins");
        replaceBrandText(result,L"User library",L"Your library");
        replaceBrandText(result,L"Open user data folder",L"Open your data folder");
        replaceBrandText(result,L"Star a plugin in Pluto or User.",L"Star a plugin in Pluto or Your Plugins.");
    }
    if(value.size()<=512){if(cache.values.size()>=4096)cache.values.clear();cache.values.emplace(value,result);}return result;
}
inline BOOL appendMenu(HMENU h,UINT flags,UINT_PTR id,LPCWSTR text){if(!text||(flags&MF_BITMAP)||(flags&MF_OWNERDRAW))return ::AppendMenuW(h,flags,id,text);std::wstring item(text);
    auto tab=item.find(L'\t');
    auto value=actionCaption(translate(item.substr(0,tab)));
    if(tab!=item.npos)value+=displayKeys(item.substr(tab));
    return ::AppendMenuW(h,flags,id,value.c_str());}
inline int messageBox(HWND h,LPCWSTR text,LPCWSTR title,UINT flags){auto a=translate(text?text:L""),b=translate(title?title:L"");return ::MessageBoxW(h,a.c_str(),b.c_str(),flags);}
inline HWND createWindow(DWORD ex,LPCWSTR cls,LPCWSTR title,DWORD style,int x,int y,int w,int h,HWND parent,HMENU menu,HINSTANCE instance,LPVOID param){bool raw=(ULONG_PTR)cls<=65535||!wcscmp(cls,L"EDIT")||!wcscmp(cls,L"COMBOBOX");auto value=raw?std::wstring(title?title:L""):actionCaption(translate(title?title:L""));return ::CreateWindowExW(ex,cls,title?value.c_str():nullptr,style,x,y,w,h,parent,menu,instance,param);}
inline BOOL setTextRaw(HWND h,LPCWSTR text){return ::SetWindowTextW(h,text);}
inline BOOL setText(HWND h,LPCWSTR text){auto value=translate(text?text:L"");return ::SetWindowTextW(h,value.c_str());}
inline BOOL setItemText(HWND h,int id,LPCWSTR text){auto value=translate(text?text:L"");return ::SetDlgItemTextW(h,id,value.c_str());}
inline LRESULT sendRaw(HWND h,UINT msg,WPARAM w,LPARAM l){return ::SendMessageW(h,msg,w,l);}
inline BOOL setItemTextRaw(HWND h,int id,LPCWSTR text){return ::SetDlgItemTextW(h,id,text);}
inline LRESULT send(HWND h,UINT msg,WPARAM w,LPARAM l){if(l&&(msg==CB_ADDSTRING||msg==CB_INSERTSTRING||msg==LB_ADDSTRING)){auto value=translate((LPCWSTR)l);return ::SendMessageW(h,msg,w,(LPARAM)value.c_str());}return ::SendMessageW(h,msg,w,l);}
inline LRESULT sendItem(HWND h,int id,UINT msg,WPARAM w,LPARAM l){if(l&&(msg==CB_ADDSTRING||msg==CB_INSERTSTRING||msg==LB_ADDSTRING)){auto value=translate((LPCWSTR)l);return ::SendDlgItemMessageW(h,id,msg,w,(LPARAM)value.c_str());}return ::SendDlgItemMessageW(h,id,msg,w,l);}
}
