#pragma once
#include "../../platform.hpp"
#include <CoreGraphics/CoreGraphics.h>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <vector>
#include <string>
#include <memory>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
struct SIZE{LONG cx=0,cy=0;};
using HDWP=void*;
HDWP BeginDeferWindowPos(int);HDWP DeferWindowPos(HDWP,HWND,HWND,int,int,int,int,UINT);BOOL EndDeferWindowPos(HDWP);
using HMODULE=HINSTANCE;using HMONITOR=void*;using HGLOBAL=void*;using HRSRC=void*;using LPWSTR=wchar_t*;using LPCWSTR=const wchar_t*;using LPCSTR=const char*;using WORD=uint16_t;using ATOM=uint16_t;using HRESULT=int32_t;using UINT_PTR=uintptr_t;using LONG64=int64_t;
#ifndef WINAPI
#define WINAPI
#endif
#ifndef CALLBACK
#define CALLBACK
#endif
#define SUCCEEDED(x) ((x)>=0)
#define FAILED(x) ((x)<0)
#define S_OK 0
#define S_FALSE 1
#define E_FAIL int32_t(0x80004005)
#define WM_NCCREATE 0x0081
#define WM_NCDESTROY 0x0082
#define WS_OVERLAPPEDWINDOW (WS_CAPTION|WS_SYSMENU|WS_THICKFRAME)
#define WS_OVERLAPPED 0
#define WS_POPUP 0x80000000u
#define MK_CONTROL 8
#define MK_SHIFT 4
#define MF_OWNERDRAW 0x100
#define CB_GETDROPPEDSTATE 0x0157
#define WM_GETTEXT 0x000D
#define WM_GETTEXTLENGTH 0x000E
#define WS_CLIPCHILDREN 0
#define WS_CLIPSIBLINGS 0
#define WS_BORDER 0
#define WS_EX_ACCEPTFILES 0
#define WS_EX_TOOLWINDOW 0
#define WS_EX_NOACTIVATE 0
#define WS_EX_DLGMODALFRAME 0
#define WS_EX_CLIENTEDGE 0
#define WS_EX_WINDOWEDGE 0
#define RDW_INVALIDATE 1
#define RDW_ALLCHILDREN 128
#define RDW_UPDATENOW 256
#define CS_DBLCLKS 8
#define CS_HREDRAW 0
#define CS_VREDRAW 0
#define CW_USEDEFAULT (-1)
#define SW_SHOWMAXIMIZED 3
#define MB_ICONERROR 0x10
#define MB_ICONWARNING 0x30
#define VK_LBUTTON 1
#define VK_RBUTTON 2
#define VK_MBUTTON 4
#define VK_OEM_PLUS 0xbb
#define VK_OEM_MINUS 0xbd
#define VK_OEM_4 0xdb
#define VK_OEM_6 0xdd
#define VK_OEM_1 0xba
#define VK_OEM_7 0xde
#define VK_OEM_COMMA 0xbc
#define VK_OEM_PERIOD 0xbe
#define VK_OEM_2 0xbf
#define VK_OEM_3 0xc0
#define TME_LEAVE 2
#define TME_HOVER 1
#define HOVER_DEFAULT 400
#define WAIT_ABANDONED 0x80
#define CB_SETITEMHEIGHT 0x0153
#define CB_SETDROPPEDWIDTH 0x0160
#define BM_GETSTATE 0x00F2
#define BST_PUSHED 4
#define ERROR_ALREADY_EXISTS 183
#define ERROR_SUCCESS 0
#define ERROR_NO_MORE_ITEMS 259
#define MOVEFILE_REPLACE_EXISTING 1
#define MOVEFILE_WRITE_THROUGH 8
#define WM_APP 0x8000
#define WM_PRINTCLIENT 0x0318
#define WM_DPICHANGED 0x02E0
#define WM_SETREDRAW 0x000B
#define WM_GETMINMAXINFO 0x0024
#define WM_MOUSELEAVE 0x02A3
#define WM_MOUSEHOVER 0x02A1
#define WM_DROPFILES 0x0233
#define COLOR_WINDOW 5
#define CLR_INVALID 0xffffffff
#define HGDI_ERROR ((void*)-1)
#define GET_X_LPARAM(lp) ((int)(int16_t)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(int16_t)HIWORD(lp))
#define GET_WHEEL_DELTA_WPARAM(wp) ((int)(int16_t)HIWORD(wp))
#define GET_KEYSTATE_WPARAM(wp) LOWORD(wp)
#define MAKEINTRESOURCEW(i) ((const wchar_t*)(uintptr_t)(uint16_t)(i))
#define FW_NORMAL 400
#define FW_BOLD 700
#define DEFAULT_GUI_FONT 17
#define DEFAULT_CHARSET 1
#define OUT_DEFAULT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define CLEARTYPE_QUALITY 0
#define DEFAULT_PITCH 0
#define RT_RCDATA MAKEINTRESOURCEW(10)
#define GMEM_MOVEABLE 2
#define CF_UNICODETEXT 13
HANDLE PlutoSetClipboardData(UINT,HANDLE);
#define SetClipboardData PlutoSetClipboardData
#define SEM_FAILCRITICALERRORS 0
#define SEM_NOGPFAULTERRORBOX 0
#define SEM_NOOPENFILEERRORBOX 0
#define COINIT_MULTITHREADED 0
#define COINIT_APARTMENTTHREADED 0
#define CP_UTF8 65001
#define PM_REMOVE 1
#define MAX_PATH 4096
#define GWL_STYLE (-16)
#define GWLP_USERDATA (-21)
#define GWLP_WNDPROC (-4)
#define GW_OWNER 4
#define GA_ROOT 2
#define GA_ROOTOWNER 3
#define MONITOR_DEFAULTTONEAREST 2
#define THREAD_PRIORITY_BELOW_NORMAL (-1)
#define THREAD_PRIORITY_HIGHEST 2
HANDLE PlutoCreateMutex(const wchar_t*);DWORD PlutoGetLastError();BOOL PlutoCloseHandle(HANDLE);DWORD PlutoWaitForSingleObject(HANDLE,DWORD);BOOL ReleaseMutex(HANDLE);
inline HANDLE CreateMutexW(void*,BOOL,const wchar_t*name){return PlutoCreateMutex(name);}
#define CloseHandle PlutoCloseHandle
#define WaitForSingleObject PlutoWaitForSingleObject
struct WNDCLASSW{UINT style=0;WNDPROC lpfnWndProc=nullptr;int cbClsExtra=0,cbWndExtra=0;HINSTANCE hInstance=nullptr;HICON hIcon=nullptr;HCURSOR hCursor=nullptr;HBRUSH hbrBackground=nullptr;LPCWSTR lpszMenuName=nullptr,lpszClassName=nullptr;};
struct WNDCLASSEXW{UINT cbSize=sizeof(WNDCLASSEXW);UINT style=0;WNDPROC lpfnWndProc=nullptr;int cbClsExtra=0,cbWndExtra=0;HINSTANCE hInstance=nullptr;HICON hIcon=nullptr;HCURSOR hCursor=nullptr;HBRUSH hbrBackground=nullptr;LPCWSTR lpszMenuName=nullptr,lpszClassName=nullptr;HICON hIconSm=nullptr;};
struct CREATESTRUCTW{void*lpCreateParams=nullptr;HINSTANCE hInstance=nullptr;HMENU hMenu=nullptr;HWND hwndParent=nullptr;int cy=0,cx=0,y=0,x=0;LONG style=0;LPCWSTR lpszName=nullptr,lpszClass=nullptr;DWORD dwExStyle=0;};
struct TRACKMOUSEEVENT{DWORD cbSize=sizeof(TRACKMOUSEEVENT),dwFlags=0;HWND hwndTrack=nullptr;DWORD dwHoverTime=0;};
struct SYSTEMTIME{WORD wYear=0,wMonth=0,wDayOfWeek=0,wDay=0,wHour=0,wMinute=0,wSecond=0,wMilliseconds=0;};
struct OPENFILENAMEW{DWORD lStructSize=sizeof(OPENFILENAMEW);HWND hwndOwner=nullptr;HINSTANCE hInstance=nullptr;LPCWSTR lpstrFilter=nullptr;LPWSTR lpstrCustomFilter=nullptr;DWORD nMaxCustFilter=0,nFilterIndex=0;LPWSTR lpstrFile=nullptr;DWORD nMaxFile=0;LPWSTR lpstrFileTitle=nullptr;DWORD nMaxFileTitle=0;LPCWSTR lpstrInitialDir=nullptr,lpstrTitle=nullptr;DWORD Flags=0;WORD nFileOffset=0,nFileExtension=0;LPCWSTR lpstrDefExt=nullptr;LPARAM lCustData=0;void*lpfnHook=nullptr;LPCWSTR lpTemplateName=nullptr;void*pvReserved=nullptr;DWORD dwReserved=0,FlagsEx=0;};
struct CHOOSECOLORW{DWORD lStructSize=sizeof(CHOOSECOLORW);HWND hwndOwner=nullptr;HWND hInstance=nullptr;COLORREF rgbResult=0;COLORREF*lpCustColors=nullptr;DWORD Flags=0;LPARAM lCustData=0;void*lpfnHook=nullptr;LPCWSTR lpTemplateName=nullptr;};
using SUBCLASSPROC=LRESULT(*)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
ATOM RegisterClassW(const WNDCLASSW*);ATOM RegisterClassExW(const WNDCLASSEXW*);
HWND CreateWindowExW(DWORD,LPCWSTR,LPCWSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,LPVOID);
LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM);BOOL SetWindowTextW(HWND,LPCWSTR);int GetWindowTextW(HWND,LPWSTR,int);int GetClassNameW(HWND,LPWSTR,int);
BOOL AppendMenuW(HMENU,UINT,UINT_PTR,LPCWSTR);int MessageBoxW(HWND,LPCWSTR,LPCWSTR,UINT);
BOOL PostMessageW(HWND,UINT,WPARAM,LPARAM);
DWORD GetEnvironmentVariableW(LPCWSTR,LPWSTR,DWORD);DWORD GetModuleFileNameW(HINSTANCE,LPWSTR,DWORD);DWORD ExpandEnvironmentStringsW(LPCWSTR,LPWSTR,DWORD);
BOOL GetOpenFileNameW(OPENFILENAMEW*);BOOL GetSaveFileNameW(OPENFILENAMEW*);BOOL ChooseColorW(CHOOSECOLORW*);
BOOL SetWindowSubclass(HWND,SUBCLASSPROC,UINT_PTR,DWORD_PTR);BOOL GetWindowSubclass(HWND,SUBCLASSPROC,UINT_PTR,DWORD_PTR*);BOOL RemoveWindowSubclass(HWND,SUBCLASSPROC,UINT_PTR);LRESULT DefSubclassProc(HWND,UINT,WPARAM,LPARAM);
BOOL IsIconic(HWND);inline WORD GetKeyState(int key){return GetAsyncKeyState(key);}
BOOL PlutoSetWindowPos(HWND h,HWND after,int x,int y,int w,int height,UINT flags);
inline BOOL MoveWindow(HWND h,int x,int y,int w,int height,BOOL repaint){PlutoSetWindowPos(h,nullptr,x,y,w,height,SWP_NOZORDER|SWP_NOACTIVATE);if(repaint)InvalidateRect(h,nullptr,FALSE);return TRUE;}
BOOL TrackMouseEvent(TRACKMOUSEEVENT*);void GetSystemTime(SYSTEMTIME*);void PostQuitMessage(int);int GetMessageW(MSG*,HWND,UINT,UINT);BOOL PeekMessageW(MSG*,HWND,UINT,UINT,UINT);

void*ShellExecuteW(HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,int);
UINT DragQueryFileW(HDROP,UINT,LPWSTR,UINT);
int GetDpiForWindow(HWND);HWND GetForegroundWindow();DWORD GetWindowThreadProcessId(HWND,DWORD*);
BOOL GetMonitorInfoW(HMONITOR,MONITORINFO*);HMONITOR MonitorFromWindow(HWND,DWORD);
HWND GetAncestor(HWND,UINT);BOOL EnumThreadWindows(DWORD,BOOL(*)(HWND,LPARAM),LPARAM);
void ShowScrollBar(HWND,int,BOOL);int SetScrollInfo(HWND,int,const SCROLLINFO*,BOOL);BOOL GetScrollInfo(HWND,int,SCROLLINFO*);int SetScrollPos(HWND,int,int,BOOL);
inline HANDLE GetPropW(HWND h,LPCWSTR key){return GetProp(h,plutoUtf8(key).c_str());}inline BOOL SetPropW(HWND h,LPCWSTR key,HANDLE value){return SetProp(h,plutoUtf8(key).c_str(),value);}inline HANDLE RemovePropW(HWND h,LPCWSTR key){return RemoveProp(h,plutoUtf8(key).c_str());}
inline BOOL RedrawWindow(HWND h,const RECT*r,void*,UINT flags){InvalidateRect(h,r,FALSE);if(flags&RDW_UPDATENOW)UpdateWindow(h);return TRUE;}
inline HINSTANCE GetModuleHandleExW(DWORD,LPCWSTR,HMODULE*out){*out=nullptr;return nullptr;}
BOOL DrawTextW(HDC,LPCWSTR,int,RECT*,UINT);BOOL GetTextExtentPoint32W(HDC,LPCWSTR,int,SIZE*);
HFONT CreateFontW(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,LPCWSTR);
using LOGFONTW=LOGFONT;inline HFONT CreateFontIndirectW(const LOGFONTW*f){return CreateFontIndirect(f);}
inline BOOL GetObjectW(HGDIOBJ h,int n,void*p){return GetObject((HICON)h,n,p);}
inline HINSTANCE GetModuleHandleW(LPCWSTR){return nullptr;}
inline LONG_PTR GetWindowLongPtrW(HWND h,int n){return GetWindowLong(h,n);}inline LONG_PTR SetWindowLongPtrW(HWND h,int n,LONG_PTR v){return SetWindowLong(h,n,v);}
inline LONG_PTR GetWindowLongW(HWND h,int n){return GetWindowLong(h,n);}inline LONG_PTR SetWindowLongW(HWND h,int n,LONG_PTR v){return SetWindowLong(h,n,v);}
inline LRESULT DefWindowProcW(HWND h,UINT m,WPARAM w,LPARAM l){return DefWindowProc(h,m,w,l);}
inline BOOL SetDlgItemTextW(HWND h,int id,LPCWSTR s){return SetWindowTextW(GetDlgItem(h,id),s);}inline int GetDlgItemTextW(HWND h,int id,LPWSTR s,int n){return GetWindowTextW(GetDlgItem(h,id),s,n);}int GetWindowTextLengthW(HWND);
inline LRESULT SendDlgItemMessageW(HWND h,int id,UINT m,WPARAM w,LPARAM l){return SendMessageW(GetDlgItem(h,id),m,w,l);}
inline BOOL IsDialogMessageW(HWND,MSG*){return FALSE;}inline BOOL TranslateMessage(const MSG*){return TRUE;}inline LRESULT DispatchMessageW(MSG*m){return SendMessage(m->hwnd,m->message,m->wParam,m->lParam);}
inline HCURSOR LoadCursorW(HINSTANCE,const char*id){return LoadCursor(nullptr,id);}
inline HCURSOR LoadCursorW(HINSTANCE,LPCWSTR id){return LoadCursor(nullptr,(const char*)id);}inline HICON LoadIconW(HINSTANCE,LPCWSTR){return nullptr;}
inline BOOL AdjustWindowRect(RECT*,DWORD,BOOL){return TRUE;}inline BOOL DwmSetWindowAttribute(HWND,DWORD,const void*,DWORD){return TRUE;}
inline HRESULT CoInitializeEx(void*,DWORD){return S_OK;}inline void CoUninitialize(){}inline void CoTaskMemFree(void*p){free(p);}inline void*LocalFree(void*p){free(p);return nullptr;}
inline BOOL SetErrorMode(UINT){return TRUE;}inline DWORD GetLastError(){return PlutoGetLastError();}
inline BOOL SetThreadPriority(HANDLE,int){return TRUE;}inline HANDLE GetCurrentThread(){return nullptr;}inline DWORD GetCurrentThreadId(){return 0;}
inline BOOL CopyFileW(const char*a,const char*b,BOOL fail){std::error_code e;std::filesystem::copy_file(a,b,fail?std::filesystem::copy_options::none:std::filesystem::copy_options::overwrite_existing,e);return!e;}inline BOOL CopyFileW(LPCWSTR a,LPCWSTR b,BOOL fail){return CopyFileW(plutoUtf8(a).c_str(),plutoUtf8(b).c_str(),fail);}
inline BOOL MoveFileExW(const char*a,const char*b,DWORD){std::error_code e;std::filesystem::rename(a,b,e);return!e;}inline BOOL MoveFileExW(LPCWSTR a,LPCWSTR b,DWORD f){return MoveFileExW(plutoUtf8(a).c_str(),plutoUtf8(b).c_str(),f);}
inline BOOL DeleteFileW(const char*p){std::error_code e;return std::filesystem::remove(p,e);}inline BOOL DeleteFileW(LPCWSTR p){return DeleteFileW(plutoUtf8(p).c_str());}
inline HMODULE LoadLibraryW(LPCWSTR p){return LoadLibrary(plutoUtf8(p).c_str());}
inline BOOL EqualRect(const RECT*a,const RECT*b){return!memcmp(a,b,sizeof(RECT));}inline BOOL PtInRect(const RECT*r,POINT p){return p.x>=r->left&&p.x<r->right&&p.y>=r->top&&p.y<r->bottom;}
inline HDC CreateCompatibleDC(HDC){return SWELL_CreateMemContext(nullptr,1,1);}inline BOOL DeleteDC(HDC h){SWELL_DeleteGfxContext(h);return TRUE;}
inline int SaveDC(HDC h){CGContextSaveGState(static_cast<CGContextRef>(SWELL_GetCtxGC(h)));return 1;}inline BOOL RestoreDC(HDC h,int){CGContextRestoreGState(static_cast<CGContextRef>(SWELL_GetCtxGC(h)));return TRUE;}
inline int IntersectClipRect(HDC h,int l,int t,int r,int b){CGContextClipToRect(static_cast<CGContextRef>(SWELL_GetCtxGC(h)),CGRectMake(l,t,r-l,b-t));return 1;}
#define OFN_EXPLORER 0
#define OFN_FILEMUSTEXIST 1
#define OFN_PATHMUSTEXIST 2
#define OFN_OVERWRITEPROMPT 4
#define OFN_NOCHANGEDIR 8
#define CC_RGBINIT 1
#define CC_FULLOPEN 2
#define _wcsicmp wcscasecmp
#define _wcsnicmp wcsncasecmp
// SWELL returns unsigned DWORDs from the colour macros. Win32 returns
// BYTE, which promotes to signed int on subtraction. Keep the byte result
// so darker gradient stops cannot wrap to an enormous positive delta.
#undef RGB
#undef GetRValue
#undef GetGValue
#undef GetBValue
#define GetGValue(c) static_cast<BYTE>((c)>>8)
#ifdef SWELL_USE_WIN32_RGB
#define GetRValue(c) static_cast<BYTE>(c)
#define GetBValue(c) static_cast<BYTE>((c)>>16)
#define RGB(r,g,b) (COLORREF(((BYTE)(b)<<16)|((BYTE)(g)<<8)|BYTE(r)))
#else
#define GetRValue(c) static_cast<BYTE>((c)>>16)
#define GetBValue(c) static_cast<BYTE>(c)
#define RGB(r,g,b) (COLORREF(((BYTE)(r)<<16)|((BYTE)(g)<<8)|BYTE(b)))
#endif
static_assert(GetRValue(RGB(2,7,9))-GetRValue(RGB(19,3,7))==-17 &&
              GetGValue(RGB(3,5,7))-GetGValue(RGB(4,17,6))==-12 &&
              GetBValue(RGB(5,2,1))-GetBValue(RGB(2,7,21))==-20,
              "Channel differences must retain their sign");
#define WM_ENABLE 0x000A
#define BM_SETSTATE 0x00F3
#define WM_MEASUREITEM 0x002C
#define WM_DEVICECHANGE 0x0219
#define WS_EX_TOPMOST 8
#define CBS_OWNERDRAWFIXED 0x0010
#define CBS_HASSTRINGS 0x0200
#define LBS_NOTIFY 1
#define LBS_NOINTEGRALHEIGHT 0x0100
#define LBS_HASSTRINGS 0x0040
#define ODS_DISABLED 4
#define ODS_FOCUS 0x0010
#define EM_SETCUEBANNER 0x1501
#define EM_SETLIMITTEXT 0x00C5
#define LB_ITEMFROMPOINT 0x01A9
#define WHEEL_DELTA 120
#define IDC_CROSS "cross"
#define THREAD_MODE_BACKGROUND_BEGIN 0x10000
#define THREAD_MODE_BACKGROUND_END 0x20000
struct MEASUREITEMSTRUCT{UINT CtlType,CtlID,itemID,itemWidth,itemHeight;ULONG_PTR itemData;};
int MapWindowPoints(HWND,HWND,POINT*,UINT);BOOL ValidateRect(HWND,const RECT*);int GetDlgCtrlID(HWND);BOOL DrawFocusRect(HDC,const RECT*);
#define SetWindowPos(...) PlutoSetWindowPos(__VA_ARGS__)
inline void*ShellExecuteW(HWND h,LPCWSTR verb,const char*file,LPCWSTR args,LPCWSTR folder,int show){auto path=plutoWide(file?file:"");return ShellExecuteW(h,verb,path.c_str(),args,folder,show);}

inline BOOL PlutoGetClientRect(HWND h,RECT*r){if(!h||!r)return FALSE;::GetClientRect(h,r);return TRUE;}
#define GetClientRect PlutoGetClientRect
