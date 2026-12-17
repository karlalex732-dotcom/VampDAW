#pragma once
#include "windows.h"
#define TBS_HORZ 0
#define TBS_NOTICKS 0x10
#define TBS_TOOLTIPS 0x100
#define TBM_SETPAGESIZE (WM_USER+21)
#define TRACKBAR_CLASSW L"msctls_trackbar32"
#define WC_LISTVIEWW L"SysListView32"
#define WC_HEADERW L"SysHeader32"
#define ICC_WIN95_CLASSES 255
#define ICC_STANDARD_CLASSES 0
#define ICC_LISTVIEW_CLASSES 1
#define ICC_BAR_CLASSES 4
struct INITCOMMONCONTROLSEX{DWORD dwSize=sizeof(INITCOMMONCONTROLSEX),dwICC=0;};inline BOOL InitCommonControlsEx(INITCOMMONCONTROLSEX*){return TRUE;}
struct LVITEMW{int mask=0,iItem=0,iSubItem=0,state=0,stateMask=0;wchar_t*pszText=nullptr;int cchTextMax=0,iImage=0;LPARAM lParam=0;};
struct LVCOLUMNW{int mask=0,fmt=0,cx=0;wchar_t*pszText=nullptr;int cchTextMax=0,iSubItem=0;};
struct HDITEMW{UINT mask=0;int cxy=0;wchar_t*pszText=nullptr;HBITMAP hbm=nullptr;int cchTextMax=0,fmt=0;LPARAM lParam=0;int iImage=0,iOrder=0;UINT type=0;void*pvFilter=nullptr;UINT state=0;};
struct NMLVDISPINFOW{NMHDR hdr{};LVITEMW item;};
struct NMLVODSTATECHANGE{NMHDR hdr{};int iFrom=0,iTo=0;UINT uNewState=0,uOldState=0;};
#define LVN_ODSTATECHANGED (LVN_FIRST-15)
#define LVS_EX_INFOTIP 0x400
inline void ListView_InsertColumn(HWND h,int n,const LVCOLUMNW*p){auto text=plutoUtf8(p->pszText?p->pszText:L"");LVCOLUMN a{p->mask,p->fmt,p->cx,text.data(),int(text.size()),p->iSubItem};ListView_InsertColumn(h,n,&a);}
inline BOOL Header_SetItem(HWND h,int n,HDITEMW*p){HDITEM a{};memcpy(&a,p,sizeof a);auto text=plutoUtf8(p->pszText?p->pszText:L"");a.pszText=text.data();return Header_SetItem(h,n,&a);}
inline BOOL Header_GetItem(HWND h,int n,HDITEMW*p){HDITEM a{};a.mask=p->mask;char text[4096]{};a.pszText=text;a.cchTextMax=4095;BOOL result=Header_GetItem(h,n,&a);auto target=p->pszText;int count=p->cchTextMax;memcpy(p,&a,sizeof a);p->pszText=target;p->cchTextMax=count;if(target&&count){auto wide=plutoWide(text);int size=std::min(count-1,int(wide.size()));std::copy_n(wide.data(),size,target);target[size]=0;}return result;}
#ifndef LVSICF_NOSCROLL
#define LVSICF_NOSCROLL 2
#endif
#ifndef LVS_EX_DOUBLEBUFFER
#define LVS_EX_DOUBLEBUFFER 0
#endif
#define LVS_EX_FULLROWSELECT 0x20
#define LVS_SHOWSELALWAYS 8
#define ICC_PROGRESS_CLASS 0x20
#define PROGRESS_CLASSW L"msctls_progress32"
#define PBM_SETRANGE32 (WM_USER+6)
#define TOOLTIPS_CLASSW L"tooltips_class32"
#define TTS_ALWAYSTIP 1
#define TTS_NOPREFIX 2
#define TTM_SETMAXTIPWIDTH (WM_USER+24)
#define TTM_ACTIVATE (WM_USER+1)
#define TTM_SETTIPBKCOLOR (WM_USER+19)
#define TTM_SETTIPTEXTCOLOR (WM_USER+20)
#define TTM_ADDTOOLW (WM_USER+50)
#define TTF_IDISHWND 1
#define TTF_SUBCLASS 0x10
#define TTN_GETDISPINFOW (UINT(-530))
#define LPSTR_TEXTCALLBACKW ((LPWSTR)-1)
struct TOOLINFOW{UINT cbSize=sizeof(TOOLINFOW),uFlags=0;HWND hwnd=nullptr;UINT_PTR uId=0;RECT rect{};HINSTANCE hinst=nullptr;LPWSTR lpszText=nullptr;LPARAM lParam=0;void*lpReserved=nullptr;};
struct NMTTDISPINFOW{NMHDR hdr{};LPWSTR lpszText=nullptr;wchar_t szText[80]{};HINSTANCE hinst=nullptr;UINT uFlags=0;LPARAM lParam=0;};
#define LVS_EX_LABELTIP 0x4000
#define LVM_GETHEADER (0x1000+31)
inline void ListView_SetBkColor(HWND,COLORREF){}inline void ListView_SetTextBkColor(HWND,COLORREF){}inline void ListView_SetTextColor(HWND,COLORREF){}
inline HWND ListView_GetHeader(HWND h){return(HWND)SendMessage(h,LVM_GETHEADER,0,0);}

inline void ListView_SetExtendedListViewStyle(HWND h,int style){ListView_SetExtendedListViewStyleEx(h,~0,style);}
