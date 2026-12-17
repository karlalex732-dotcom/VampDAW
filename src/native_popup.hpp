#pragma once
#ifdef __APPLE__
#include "macos/native_style_mac.hpp"
namespace pluto::ui {inline BOOL trackPopupMenu(HMENU h,UINT flags,int x,int y,int reserved,HWND owner,const RECT*exclude){return ::TrackPopupMenu(h,flags,x,y,reserved,owner,exclude);}}
#else
#include "native_window_style.hpp"
#include <memory>
#include <set>
namespace pluto::ui {
struct PopupSession {
    struct Item{HMENU menu;UINT position,type;ULONG_PTR original;std::wstring label;bool submenu=false;};
    std::vector<std::unique_ptr<Item>>items;std::set<Item*>owned;float scale=1;
    void prepare(HMENU menu){MENUINFO info{sizeof info};info.fMask=MIM_BACKGROUND;info.hbrBack=panelBrush.get(nativePalette.panel);SetMenuInfo(menu,&info);
        for(UINT pos=0;pos<(UINT)GetMenuItemCount(menu);pos++){wchar_t text[1024]{};MENUITEMINFOW m{sizeof m};m.fMask=MIIM_FTYPE|MIIM_DATA|MIIM_STRING|MIIM_SUBMENU;m.dwTypeData=text;m.cch=1023;if(!GetMenuItemInfoW(menu,pos,TRUE,&m))continue;if(m.hSubMenu)prepare(m.hSubMenu);if(m.fType&(MFT_SEPARATOR|MFT_OWNERDRAW|MFT_BITMAP))continue;
            auto item=std::make_unique<Item>(Item{menu,pos,m.fType,m.dwItemData,actionCaption(text),m.hSubMenu!=nullptr});owned.insert(item.get());m.fMask=MIIM_FTYPE|MIIM_DATA;m.fType|=MFT_OWNERDRAW;m.dwItemData=(ULONG_PTR)item.get();SetMenuItemInfoW(menu,pos,TRUE,&m);items.push_back(std::move(item));}}
    ~PopupSession(){for(auto&i:items)if(IsMenu(i->menu)){MENUITEMINFOW m{sizeof m};m.fMask=MIIM_FTYPE|MIIM_DATA;m.fType=i->type;m.dwItemData=i->original;SetMenuItemInfoW(i->menu,i->position,TRUE,&m);}}
    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){auto*self=(PopupSession*)data;
        if(msg==WM_MEASUREITEM){auto*m=(MEASUREITEMSTRUCT*)l;auto*i=(Item*)m->itemData;if(m->CtlType==ODT_MENU&&self->owned.count(i)){HDC dc=GetDC(h);auto old=SelectObject(dc,nativeFont());SIZE size{};GetTextExtentPoint32W(dc,i->label.c_str(),(int)i->label.size(),&size);SelectObject(dc,old);ReleaseDC(h,dc);m->itemWidth=(UINT)std::min(650.f*self->scale,size.cx+68*self->scale);m->itemHeight=(UINT)(27*self->scale);return TRUE;}}
        if(msg==WM_DRAWITEM){auto*d=(DRAWITEMSTRUCT*)l;auto*i=(Item*)d->itemData;if(d->CtlType==ODT_MENU&&self->owned.count(i)){auto&c=nativePalette;bool selected=d->itemState&ODS_SELECTED,disabled=d->itemState&(ODS_DISABLED|ODS_GRAYED);HBRUSH fill=CreateSolidBrush(selected?buttonMix(c.panel,c.accent,.18f):c.panel);FillRect(d->hDC,&d->rcItem,fill);DeleteObject(fill);RECT text=d->rcItem;int margin=(int)(26*self->scale);text.left+=margin;text.right-=margin;auto tab=i->label.find(L'\t');auto label=i->label.substr(0,tab);auto ink=disabled?c.muted:c.text;nativeLabel(d->hDC,label,text,ink);if(tab!=std::wstring::npos)nativeLabel(d->hDC,i->label.substr(tab+1),text,c.muted,DT_RIGHT);if(d->itemState&ODS_CHECKED){RECT check=d->rcItem;check.right=check.left+margin;nativeLabel(d->hDC,L"✓",check,c.accent,DT_CENTER);}if(i->submenu){RECT arrow=d->rcItem;arrow.left=arrow.right-margin;nativeLabel(d->hDC,L"›",arrow,ink,DT_CENTER);}return TRUE;}}
        return DefSubclassProc(h,msg,w,l);
    }
};
inline BOOL trackPopupMenu(HMENU menu,UINT flags,int x,int y,int reserved,HWND owner,const RECT*exclude){
    PopupSession session;session.scale=GetDpiForWindow(owner)/96.f;session.prepare(menu);UINT_PTR id=(UINT_PTR)&session;SetWindowSubclass(owner,PopupSession::proc,id,(DWORD_PTR)&session);BOOL result=::TrackPopupMenu(menu,flags,x,y,reserved,owner,exclude);RemoveWindowSubclass(owner,PopupSession::proc,id);return result;
}
}
#endif
