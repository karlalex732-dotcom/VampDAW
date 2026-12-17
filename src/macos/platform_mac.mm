#include "compat/windows.h"
#include "compat/commctrl.h"
#include "platform_mac.hpp"
#include "native_style_mac.hpp"
#include <Cocoa/Cocoa.h>
#include <AVFoundation/AVFoundation.h>
#include <CoreText/CoreText.h>
#include <mach-o/dyld.h>
#include <map>
#include <mutex>
#include <chrono>
#include <ctime>
#include <dlfcn.h>
#include <sys/file.h>
#include <thread>
#include <set>
#include "swell/swell-dlggen.h"
#include "control_style.inc"

namespace {
NSString*ns(const wchar_t*t){auto s=plutoUtf8(t?t:L"");return[NSString stringWithUTF8String:s.c_str()];}
std::map<std::wstring,WNDPROC>classes;
struct NativeTip{HWND target;std::wstring text;};std::map<HWND,std::vector<NativeTip>>nativeTips;
struct WindowRecord{WNDPROC proc=nullptr;std::wstring cls;};std::map<HWND,WindowRecord>records;
struct CreateSpec{WNDPROC proc;std::wstring cls;CREATESTRUCTW create;};
bool shouldQuit=false;HWND mainWindow=nullptr;
void releaseScrollers(HWND);
struct Subclass{SUBCLASSPROC proc;UINT_PTR id;DWORD_PTR data;};std::map<HWND,std::vector<Subclass>>subclasses;
thread_local int subclassIndex=-1;thread_local HWND subclassWindow=nullptr;
LRESULT callBase(HWND h,UINT m,WPARAM w,LPARAM l){auto i=records.find(h);return i==records.end()?DefWindowProc(h,m,w,l):i->second.proc(h,m,w,l);}
LRESULT CALLBACK windowBridge(HWND h,UINT m,WPARAM w,LPARAM l){
    // AppKit already supplies the content bounds. Returning them directly also
    // avoids reentering a window procedure while it is calculating its layout.
    if(m==WM_NCCALCSIZE)return 0;
    if(m==WM_NOTIFY&&l&&reinterpret_cast<NMHDR*>(l)->code==LVN_GETDISPINFO){auto*input=reinterpret_cast<NMLVDISPINFO*>(l);NMLVDISPINFOW wide{};memcpy(&wide,input,sizeof *input);wide.hdr.code=LVN_GETDISPINFOW;wchar_t buffer[4096]{};wide.item.pszText=buffer;wide.item.cchTextMax=4095;auto result=windowBridge(h,m,w,reinterpret_cast<LPARAM>(&wide));static thread_local std::string text;text=plutoUtf8(wide.item.pszText?wide.item.pszText:L"");input->item.pszText=text.data();return result;}if(m==WM_INITDIALOG){auto*s=reinterpret_cast<CreateSpec*>(l);records[h]={s->proc,s->cls};s->create.lpCreateParams=s->create.lpCreateParams;s->proc(h,WM_NCCREATE,0,reinterpret_cast<LPARAM>(&s->create));s->proc(h,WM_CREATE,0,reinterpret_cast<LPARAM>(&s->create));return 1;}
    auto i=subclasses.find(h);if(i!=subclasses.end()&&!i->second.empty()){auto oldWindow=subclassWindow;int oldIndex=subclassIndex;subclassWindow=h;subclassIndex=int(i->second.size())-1;auto c=i->second.back();auto result=c.proc(h,m,w,l,c.id,c.data);subclassWindow=oldWindow;subclassIndex=oldIndex;return result;}auto result=callBase(h,m,w,l);if(m==WM_DESTROY){releaseScrollers(h);records.erase(h);subclasses.erase(h);}return result;}
}

@interface PlutoApplicationDelegate:NSObject<NSApplicationDelegate,NSMenuItemValidation>
@end
@implementation PlutoApplicationDelegate
SWELL_POSTMESSAGE_DELEGATE_IMPL
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender{return YES;}
-(NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender{if(mainWindow&&IsWindow(mainWindow)){SendMessage(mainWindow,WM_CLOSE,0,0);return shouldQuit?NSTerminateNow:NSTerminateCancel;}return NSTerminateNow;}
-(BOOL)validateMenuItem:(NSMenuItem*)item{
    return mainWindow&&IsWindow(mainWindow)&&NSApp.modalWindow==nil;
}
-(void)runPlutoMenuCommand:(NSMenuItem*)item{
    if(!mainWindow||!IsWindow(mainWindow)||NSApp.modalWindow)return;
    const NSInteger command=item.tag;
    NSResponder* responder=NSApp.keyWindow.firstResponder;
    if([responder isKindOfClass:[NSTextView class]]){
        SEL edit=nullptr;
        switch(command){
            case 10: [[(NSTextView*)responder undoManager] undo];return;
            case 11: [[(NSTextView*)responder undoManager] redo];return;
            case 12: edit=@selector(cut:);break;
            case 13: edit=@selector(copy:);break;
            case 14: edit=@selector(paste:);break;
            case 15: edit=@selector(selectAll:);break;
            case 17: edit=@selector(delete:);break;
        }
        if(edit){[NSApp sendAction:edit to:responder from:item];return;}
    }
    SendMessage(mainWindow,pluto::mac::MenuCommandMessage,command,0);
}
@end

namespace {
void applyKeyEquivalent(NSMenuItem* item,std::wstring shortcut){
    // Leave unmodified editor keys to the focused control.
    if(shortcut.find(L" / ")!=std::wstring::npos)return;
    NSEventModifierFlags modifiers=0;
    for(const auto& part:{std::pair{L"Ctrl+",NSEventModifierFlagCommand},
                          std::pair{L"Alt+",NSEventModifierFlagOption},
                          std::pair{L"Shift+",NSEventModifierFlagShift}}){
        const auto start=shortcut.find(part.first);
        if(start!=std::wstring::npos){
            modifiers|=part.second;
            shortcut.erase(start,wcslen(part.first));
        }
    }
    if(shortcut.size()>=2&&shortcut.size()<=3&&shortcut.front()==L'F'&&
       shortcut.find_first_not_of(L"0123456789",1)==std::wstring::npos){
        const int fn=std::stoi(shortcut.substr(1));
        if(fn>=1&&fn<=12){
            const unichar key=NSF1FunctionKey+fn-1;
            item.keyEquivalent=[NSString stringWithCharacters:&key length:1];
        }
    }else if(modifiers&&shortcut.size()==1)
        item.keyEquivalent=[ns(shortcut.c_str()) lowercaseString];
    else if(modifiers&&shortcut==L"Delete")
        item.keyEquivalent=@"\x7f";
    item.keyEquivalentModifierMask=modifiers;
}
}

namespace pluto::mac {
void setApplicationMenus(const std::vector<MenuGroup>& groups,bool russian){
    NSMenu* menu=[[NSMenu alloc] initWithTitle:@""];
    auto addGroup=[&](NSString* title){
        NSMenuItem* entry=[menu addItemWithTitle:title action:nil keyEquivalent:@""];
        NSMenu* group=[[NSMenu alloc] initWithTitle:title];
        group.font=[NSFont fontWithName:@"Manrope-Regular" size:14];
        entry.submenu=group;
        [group release];
        return group;
    };
    auto addCommand=[](NSMenu* group,NSString* title,NSInteger id){
        NSMenuItem* item=[group addItemWithTitle:title action:@selector(runPlutoMenuCommand:) keyEquivalent:@""];
        item.target=NSApp.delegate;
        item.tag=id;
        return item;
    };
    NSMenu* app=addGroup(@"Pluto");
    addCommand(app,russian?@"О Pluto":@"About Pluto",71);
    [app addItem:[NSMenuItem separatorItem]];
    NSMenuItem* preferences=addCommand(app,russian?@"Настройки":@"Settings",50);
    preferences.keyEquivalent=@",";
    preferences.keyEquivalentModifierMask=NSEventModifierFlagCommand;
    [app addItem:[NSMenuItem separatorItem]];
    [app addItemWithTitle:russian?@"Скрыть Pluto":@"Hide Pluto" action:@selector(hide:) keyEquivalent:@"h"];
    NSMenuItem* hideOthers=[app addItemWithTitle:russian?@"Скрыть остальные":@"Hide Others" action:@selector(hideOtherApplications:) keyEquivalent:@"h"];
    hideOthers.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagOption;
    [app addItemWithTitle:russian?@"Показать все":@"Show All" action:@selector(unhideAllApplications:) keyEquivalent:@""];
    [app addItem:[NSMenuItem separatorItem]];
    [app addItemWithTitle:russian?@"Завершить Pluto":@"Quit Pluto" action:@selector(terminate:) keyEquivalent:@"q"];
    NSMenu* help=nil;
    for(const auto& [title,commands]:groups){
        NSMenu* group=addGroup(ns(title.c_str()));
        for(const auto& command:commands){
            auto* item=addCommand(group,ns(command.title.c_str()),command.id);
            if(command.id==10)applyKeyEquivalent(item,L"Ctrl+Z");
            else if(command.id==11)applyKeyEquivalent(item,L"Ctrl+Shift+Z");
            else applyKeyEquivalent(item,command.shortcut);
        }
        help=group;
    }
    SWELL_SetDefaultWindowMenu((HMENU)menu);
    NSApp.mainMenu=menu;
    NSApp.helpMenu=help;
    [menu release];
}

void initializeApplication(){
    for(NSString* weight in @[@"Regular",@"Bold"]){
        NSString* font=[@"Manrope-" stringByAppendingString:weight];
        NSURL* url=[[NSBundle mainBundle] URLForResource:font withExtension:@"ttf" subdirectory:@"fonts"];
        if(url)CTFontManagerRegisterFontsForURL((CFURLRef)url,kCTFontManagerScopeProcess,nullptr);
    }
    [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];static PlutoApplicationDelegate*delegate=[[PlutoApplicationDelegate alloc]init];[NSApp setDelegate:delegate];SWELL_POSTMESSAGE_INIT;[NSApp finishLaunching];[NSApp activateIgnoringOtherApps:YES];}
void showMainWindow(HWND handle){
    NSView* view=(NSView*)handle;
    NSWindow* window=view.window;
    if(NSScreen* screen=window.screen ?: NSScreen.mainScreen){
        const NSRect available=screen.visibleFrame;
        NSRect frame=window.frame;
        frame.size.width=std::min(frame.size.width,available.size.width);
        frame.size.height=std::min(frame.size.height,available.size.height);
        frame.origin.x=NSMidX(available)-frame.size.width*.5;
        frame.origin.y=NSMidY(available)-frame.size.height*.5;
        [window setFrame:frame display:NO];
    }
    // The SWELL content view is hidden when it is first attached to the window.
    [view setHidden:NO];
    [window makeKeyAndOrderFront:nil];
    [view setNeedsDisplay:YES];
    [window displayIfNeeded];
}
fs::path chooseFolder(HWND){auto panel=[NSOpenPanel openPanel];panel.canChooseFiles=NO;panel.canChooseDirectories=YES;panel.allowsMultipleSelection=NO;panel.title=@"Pluto Library Folder";if([panel runModal]!=NSModalResponseOK)return{};return fs::u8path(panel.URL.fileSystemRepresentation);}
void setNativeAppearance(HWND h,COLORREF panel,COLORREF text,COLORREF accent){id object=(id)h;NSView*view=[object isKindOfClass:[NSWindow class]]?[(NSWindow*)object contentView]:[object isKindOfClass:[NSView class]]?object:nil;if(!view)return;view.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];NSWindow*window=view.window;if(window){window.backgroundColor=[NSColor colorWithRed:GetRValue(panel)/255. green:GetGValue(panel)/255. blue:GetBValue(panel)/255. alpha:1];window.titlebarAppearsTransparent=YES;}if([view isKindOfClass:[NSTableView class]])[(NSTableView*)view setBackgroundColor:themeColor(pluto::ui::nativePalette.field)];if([view isKindOfClass:[NSControl class]]){NSControl*control=(NSControl*)view;NSFont* face=[NSFont fontWithName:@"Manrope-Regular" size:13];
        if(face){
            control.font=face;
            if([control isKindOfClass:[NSPopUpButton class]])[(NSPopUpButton*)control menu].font=face;
            if([control isKindOfClass:[NSTableView class]]){
                for(NSTableColumn* column in [(NSTableView*)control tableColumns]){
                    if(![column.headerCell isKindOfClass:[PlutoTableHeaderCell class]]){
                        NSCell* previous=column.headerCell;
                        auto* header=[[PlutoTableHeaderCell alloc] initTextCell:previous.stringValue ?: @""];
                        header.alignment=previous.alignment;
                        column.headerCell=header;
                        [header release];
                    }
                    [(NSCell*)column.headerCell setFont:[NSFont fontWithName:@"Manrope-Bold" size:12] ?: face];
                    if([column.dataCell respondsToSelector:@selector(setFont:)])[column.dataCell setFont:face];
                }
            }
        }
        if([control isKindOfClass:[NSTextField class]]){NSTextField* field=(NSTextField*)control;field.textColor=themeColor(text);if(field.drawsBackground)field.backgroundColor=themeColor(pluto::ui::nativePalette.field);}if([control isKindOfClass:[NSButton class]]&&![control isKindOfClass:[NSPopUpButton class]]&&[[control cell]isKindOfClass:[PlutoButtonCell class]]){auto caption=plutoWide([(NSButton*)control title].UTF8String ?: "");control.toolTip=pluto::ui::nativeTipsEnabled?ns(pluto::ui::nativeButtonHelp(caption,pluto::ui::nativeTipsRussian).c_str()):nil;}}view.needsDisplay=YES;for(NSView*child in view.subviews)setNativeAppearance((HWND)child,panel,text,accent);}
void setControlTooltip(HWND h,const std::wstring&t,bool enabled){id object=(id)h;if([object isKindOfClass:[NSView class]])[(NSView*)object setToolTip:enabled?ns(t.c_str()):nil];}
}

BOOL PlutoSetWindowPos(HWND h, HWND after, int x, int y, int width, int height, UINT flags) {
    if (!h) return FALSE;
    // Win32 combo heights include the expanded list. AppKit sizes its menu separately.
    if ([(id)h isKindOfClass:[NSPopUpButton class]] && height > 64) height = 28;
    (SetWindowPos)(h, after, x, y, width, height, flags);
    return TRUE;
}

ATOM RegisterClassW(const WNDCLASSW*c){if(!c||!c->lpszClassName||!c->lpfnWndProc)return 0;classes[c->lpszClassName]=c->lpfnWndProc;return 1;}
ATOM RegisterClassExW(const WNDCLASSEXW*c){WNDCLASSW w{};w.lpfnWndProc=c->lpfnWndProc;w.lpszClassName=c->lpszClassName;return RegisterClassW(&w);}
HWND CreateWindowExW(DWORD ex,LPCWSTR cls,LPCWSTR title,DWORD style,int x,int y,int width,int height,HWND parent,HMENU menu,HINSTANCE instance,LPVOID data){
    std::wstring name=cls?cls:L"STATIC";auto found=classes.find(name);if(found==classes.end()){
        int controlId=int(reinterpret_cast<intptr_t>(menu));SWELL_MakeSetCurParms(1,1,0,0,parent,false,false);auto c=plutoUtf8(name),label=plutoUtf8(title?title:L"");HWND h=nullptr;
        if(name==L"BUTTON"||name==L"Button"){
            if (!(style & 0x0f) && !(style & (BS_PUSHBUTTON|BS_DEFPUSHBUTTON))) style |= BS_PUSHBUTTON;
            DWORD nativeStyle = style;
            if (nativeStyle & BS_DEFPUSHBUTTON) nativeStyle = (nativeStyle & ~BS_DEFPUSHBUTTON) | BS_PUSHBUTTON;
            h=SWELL_MakeControl(label.c_str(),controlId,"Button",nativeStyle,x,y,width,height,ex);
            if(h) applyButtonFace((NSButton*)h,style);
        }
        else if(name==L"EDIT"||name==L"Edit")h=SWELL_MakeEditField(controlId,x,y,width,height,style);
        else if(name==L"STATIC"||name==L"Static")h=SWELL_MakeLabel(-1,label.c_str(),controlId,x,y,width,height,style);
        else if(name==L"COMBOBOX"||name==L"ComboBox"){
            h=SWELL_MakeCombo(controlId,x,y,width,height,style);
            if(h && [(id)h isKindOfClass:[NSPopUpButton class]]) applyPopupFace((NSPopUpButton*)h);
        }
        else if(name==L"LISTBOX"||name==L"ListBox"){
            h=SWELL_MakeListBox(controlId,x,y,width,height,style);
            if(h && (style & LBS_OWNERDRAWFIXED) && [(id)h isKindOfClass:[NSTableView class]]){
                MEASUREITEMSTRUCT item{};
                item.CtlType=ODT_LISTBOX;
                item.CtlID=controlId;
                if(SendMessage(parent,WM_MEASUREITEM,controlId,reinterpret_cast<LPARAM>(&item))&&item.itemHeight)
                    [(NSTableView*)h setRowHeight:item.itemHeight];
            }
        }
        else if(name==TOOLTIPS_CLASSW)h=SWELL_MakeLabel(-1,"",controlId,0,0,0,0,0);
        else if(name==PROGRESS_CLASSW)h=SWELL_MakeLabel(-1,"",controlId,x,y,width,height,style);
        else h=SWELL_MakeControl(label.c_str(),controlId,c.c_str(),style,x,y,width,height,ex);if(h&&title)SetWindowTextW(h,title);return h;
    }
    CreateSpec spec{found->second,name,{}};spec.create.lpCreateParams=data;spec.create.hwndParent=parent;spec.create.cx=width;spec.create.cy=height;spec.create.style=style;spec.create.lpszName=title;spec.create.lpszClass=cls;
    auto label=plutoUtf8(title?title:L"");SWELL_DialogResourceIndex resource{"pluto.runtime",label.c_str(),2|4|8|16|32,[](HWND,int){},std::max(100,width),std::max(80,height),nullptr};
    if(style&WS_CHILD)resource.windowTypeFlags|=1;auto h=SWELL_CreateDialog(&resource,resource.resid,parent,windowBridge,reinterpret_cast<LPARAM>(&spec));if(h){SetWindowTextW(h,title);if(x>=0&&y>=0)SetWindowPos(h,nullptr,x,y,width,height,SWP_NOZORDER);if(!mainWindow&&!parent)mainWindow=h;}return h;
}
BOOL SetWindowTextW(HWND h,LPCWSTR s){auto text=plutoUtf8(s?s:L"");SetWindowText(h,text.c_str());invalidatePopupFace(h);return TRUE;}
int GetWindowTextLengthW(HWND h){std::vector<char>text(std::max(16,GetWindowTextLength(h)+1));GetWindowText(h,text.data(),text.size());return int(plutoWide(text.data()).size());}
int GetWindowTextW(HWND h,LPWSTR out,int size){if(!out||size<=0)return 0;std::vector<char>text(std::max(16,GetWindowTextLength(h)*4+4));GetWindowText(h,text.data(),text.size());auto value=plutoWide(text.data());int n=std::min(size-1,int(value.size()));std::copy_n(value.data(),n,out);out[n]=0;return n;}
int GetClassNameW(HWND h,LPWSTR out,int size){auto found=records.find(h);std::wstring value;if(found!=records.end())value=found->second.cls;else{char text[256]{};GetClassName(h,text,256);value=plutoWide(text);}int n=std::max(0,std::min(size-1,int(value.size())));if(size>0){std::copy_n(value.data(),n,out);out[n]=0;}return n;}
LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){switch(m){case TTM_ADDTOOLW:{auto*tool=reinterpret_cast<TOOLINFOW*>(l);if(!tool)return FALSE;std::wstring value;if(tool->lpszText==LPSTR_TEXTCALLBACKW){NMTTDISPINFOW tip{};tip.hdr.hwndFrom=h;tip.hdr.idFrom=tool->uId;tip.hdr.code=TTN_GETDISPINFOW;SendMessage(tool->hwnd,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&tip));if(tip.lpszText)value=tip.lpszText;}else if(tool->lpszText)value=tool->lpszText;HWND target=(HWND)tool->uId;nativeTips[h].push_back({target,value});pluto::mac::setControlTooltip(target,value,true);return TRUE;}case TTM_ACTIVATE:for(auto&tip:nativeTips[h])pluto::mac::setControlTooltip(tip.target,tip.text,w!=0);return TRUE;case CB_ADDSTRING:case CB_INSERTSTRING:case CB_FINDSTRING:case CB_FINDSTRINGEXACT:case LB_ADDSTRING:case LB_INSERTSTRING:{auto s=plutoUtf8(l?reinterpret_cast<LPCWSTR>(l):L"");return SendMessage(h,m,w,reinterpret_cast<LPARAM>(s.c_str()));}case EM_SETCUEBANNER:{
        id control=(id)h;
        if(![control isKindOfClass:[NSTextField class]])return FALSE;
        auto* field=(NSTextField*)control;
        NSString* hint=ns(reinterpret_cast<LPCWSTR>(l)) ?: @"";
        NSFont* font=[NSFont fontWithName:@"Manrope-Regular" size:13];
        if(font)field.placeholderAttributedString=[[[NSAttributedString alloc] initWithString:hint
            attributes:@{NSFontAttributeName:font, NSForegroundColorAttributeName:[NSColor secondaryLabelColor]}] autorelease];
        else field.placeholderString=hint;
        return TRUE;
    }case WM_SETTEXT:return SetWindowTextW(h,reinterpret_cast<LPCWSTR>(l));case WM_GETTEXT:return GetWindowTextW(h,reinterpret_cast<LPWSTR>(l),w);default:{auto result=SendMessage(h,m,w,l);if(m==CB_SETCURSEL||m==CB_RESETCONTENT)invalidatePopupFace(h);return result;}}}
BOOL PostMessageW(HWND h,UINT m,WPARAM w,LPARAM l){return PostMessage(h,m,w,l);}
BOOL AppendMenuW(HMENU h,UINT flags,UINT_PTR id,LPCWSTR text){auto value=plutoUtf8(text?text:L"");InsertMenu(h,-1,flags|MF_BYPOSITION,id,value.c_str());return TRUE;}
int MessageBoxW(HWND h,LPCWSTR text,LPCWSTR title,UINT flags){auto t=plutoUtf8(text?text:L""),n=plutoUtf8(title?title:L"");return MessageBox(h,t.c_str(),n.c_str(),flags);}
BOOL SetWindowSubclass(HWND h,SUBCLASSPROC proc,UINT_PTR id,DWORD_PTR data){auto&list=subclasses[h];for(auto&s:list)if(s.proc==proc&&s.id==id){s.data=data;return TRUE;}list.push_back({proc,id,data});return TRUE;}
BOOL GetWindowSubclass(HWND h,SUBCLASSPROC proc,UINT_PTR id,DWORD_PTR*out){for(auto&s:subclasses[h])if(s.proc==proc&&s.id==id){if(out)*out=s.data;return TRUE;}return FALSE;}
BOOL RemoveWindowSubclass(HWND h,SUBCLASSPROC proc,UINT_PTR id){auto&v=subclasses[h];v.erase(std::remove_if(v.begin(),v.end(),[&](auto&s){return s.proc==proc&&s.id==id;}),v.end());return TRUE;}
LRESULT DefSubclassProc(HWND h,UINT m,WPARAM w,LPARAM l){int old=subclassIndex;if(subclassWindow==h&&--subclassIndex>=0){auto&v=subclasses[h];if(subclassIndex<int(v.size())){auto c=v[subclassIndex];auto r=c.proc(h,m,w,l,c.id,c.data);subclassIndex=old;return r;}}auto r=callBase(h,m,w,l);subclassIndex=old;return r;}
DWORD GetEnvironmentVariableW(LPCWSTR key,LPWSTR out,DWORD size){auto k=plutoUtf8(key);auto*value=getenv(k.c_str());if(!value)return 0;auto w=plutoWide(value);if(out&&size){size_t n=std::min(w.size(),size_t(size-1));std::copy_n(w.data(),n,out);out[n]=0;}return w.size();}
DWORD GetModuleFileNameW(HINSTANCE,LPWSTR out,DWORD size){char path[8192]{};uint32_t count=sizeof path;if(_NSGetExecutablePath(path,&count))return 0;auto text=plutoWide(path);if(text.size()>=size)return 0;std::copy(text.begin(),text.end(),out);out[text.size()]=0;return text.size();}
DWORD ExpandEnvironmentStringsW(LPCWSTR text,LPWSTR out,DWORD size){std::wstring value=text?text:L"";if(!value.empty()&&value[0]==L'~'){auto*home=getenv("HOME");if(home)value=plutoWide(home)+value.substr(1);}if(size<=value.size())return value.size()+1;std::copy(value.begin(),value.end(),out);out[value.size()]=0;return value.size()+1;}
static BOOL filePanel(OPENFILENAMEW*f,bool save){NSSavePanel*panel=save?[NSSavePanel savePanel]:[NSOpenPanel openPanel];if(!save){auto p=(NSOpenPanel*)panel;p.canChooseDirectories=NO;p.allowsMultipleSelection=NO;p.treatsFilePackagesAsDirectories=NO;}if(f->lpstrTitle)panel.title=ns(f->lpstrTitle);if(f->lpstrInitialDir){auto path=ns(f->lpstrInitialDir);panel.directoryURL=[NSURL fileURLWithPath:path isDirectory:YES];}if(save&&f->lpstrFile&&*f->lpstrFile)panel.nameFieldStringValue=[ns(f->lpstrFile) lastPathComponent];if([panel runModal]!=NSModalResponseOK)return FALSE;auto path=plutoWide(panel.URL.fileSystemRepresentation);if(path.size()>=f->nMaxFile)return FALSE;std::copy(path.begin(),path.end(),f->lpstrFile);f->lpstrFile[path.size()]=0;return TRUE;}
BOOL GetOpenFileNameW(OPENFILENAMEW*f){return filePanel(f,false);}BOOL GetSaveFileNameW(OPENFILENAMEW*f){return filePanel(f,true);}
BOOL ChooseColorW(CHOOSECOLORW*f){auto alert=[[NSAlert alloc]init];alert.messageText=@"Pluto / Color";auto well=[[NSColorWell alloc]initWithFrame:NSMakeRect(0,0,260,50)];well.color=[NSColor colorWithRed:GetRValue(f->rgbResult)/255. green:GetGValue(f->rgbResult)/255. blue:GetBValue(f->rgbResult)/255. alpha:1];alert.accessoryView=well;[alert addButtonWithTitle:@"Apply"];[alert addButtonWithTitle:@"Cancel"];auto result=[alert runModal];if(result==NSAlertFirstButtonReturn){auto c=[well.color colorUsingColorSpace:[NSColorSpace deviceRGBColorSpace]];f->rgbResult=RGB(int(c.redComponent*255),int(c.greenComponent*255),int(c.blueComponent*255));}[well release];[alert release];return result==NSAlertFirstButtonReturn;}
int GetMessageW(MSG*out,HWND,UINT,UINT){@autoreleasepool{if(shouldQuit)return 0;SWELL_MessageQueue_Flush();NSEvent*event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:.015] inMode:NSDefaultRunLoopMode dequeue:YES];if(event)[NSApp sendEvent:event];[NSApp updateWindows];SWELL_MessageQueue_Flush();*out={};return shouldQuit?0:1;}}
BOOL PeekMessageW(MSG*,HWND,UINT,UINT,UINT){return FALSE;}void PostQuitMessage(int){shouldQuit=true;}
BOOL TrackMouseEvent(TRACKMOUSEEVENT*){return TRUE;}int GetDpiForWindow(HWND){return 96;}DWORD GetWindowThreadProcessId(HWND,DWORD*out){if(out)*out=getpid();return 1;}
HMONITOR MonitorFromWindow(HWND h,DWORD){id o=(id)h;NSWindow*w=[o isKindOfClass:[NSWindow class]]?o:[o isKindOfClass:[NSView class]]?[o window]:nil;return(HMONITOR)(w.screen?:[NSScreen mainScreen]);}
BOOL GetMonitorInfoW(HMONITOR monitor,MONITORINFO*out){NSScreen*s=(NSScreen*)monitor;auto r=s.frame,v=s.visibleFrame;out->rcMonitor={int(r.origin.x),int(r.origin.y),int(NSMaxX(r)),int(NSMaxY(r))};out->rcWork={int(v.origin.x),int(v.origin.y),int(NSMaxX(v)),int(NSMaxY(v))};return TRUE;}
BOOL DrawTextW(HDC dc,LPCWSTR s,int n,RECT*r,UINT flags){auto t=plutoUtf8(std::wstring(s,n<0?wcslen(s):n));return DrawText(dc,t.c_str(),t.size(),r,flags);}
BOOL GetTextExtentPoint32W(HDC dc,LPCWSTR s,int n,SIZE*out){RECT r{};DrawTextW(dc,s,n,&r,DT_CALCRECT|DT_SINGLELINE);out->cx=r.right-r.left;out->cy=r.bottom-r.top;return TRUE;}
HFONT CreateFontW(int a,int b,int c,int d,int e,DWORD f,DWORD g,DWORD h,DWORD i,DWORD j,DWORD k,DWORD l,DWORD m,LPCWSTR name){auto n=plutoUtf8(name?name:pluto::ui::InterfaceFont);return CreateFont(a,b,c,d,e,f,g,h,i,j,k,l,m,n.c_str());}
void GetSystemTime(SYSTEMTIME*out){auto now=std::time(nullptr);std::tm t{};gmtime_r(&now,&t);out->wYear=t.tm_year+1900;out->wMonth=t.tm_mon+1;out->wDay=t.tm_mday;out->wHour=t.tm_hour;out->wMinute=t.tm_min;out->wSecond=t.tm_sec;}
HANDLE PlutoSetClipboardData(UINT format,HANDLE memory){if(format==CF_UNICODETEXT&&memory){auto*text=static_cast<wchar_t*>(GlobalLock(memory));[[NSPasteboard generalPasteboard]setString:ns(text) forType:NSPasteboardTypeString];GlobalUnlock(memory);GlobalFree(memory);return memory;}return nullptr;}
void*ShellExecuteW(HWND,LPCWSTR,LPCWSTR file,LPCWSTR,LPCWSTR,int){auto text=ns(file);NSURL*url=[text hasPrefix:@"https:"]||[text hasPrefix:@"http:"]?[NSURL URLWithString:text]:[NSURL fileURLWithPath:text];return reinterpret_cast<void*>([[NSWorkspace sharedWorkspace]openURL:url]?33:0);}
UINT DragQueryFileW(HDROP drop,UINT index,LPWSTR out,UINT size){if(index==UINT(-1))return DragQueryFile(drop,index,nullptr,0);std::vector<char>text(32768);auto n=DragQueryFile(drop,index,text.data(),text.size());if(!n)return 0;auto value=plutoWide(text.data());if(out&&size){int count=std::min(size-1,UINT(value.size()));std::copy_n(value.data(),count,out);out[count]=0;}return value.size();}

#include "scroll_mac.inc"
namespace {
struct DeferredWindowMove{HWND window,after;int x,y,width,height;UINT flags;};
using DeferredWindowMoves=std::vector<DeferredWindowMove>;
}
HDWP BeginDeferWindowPos(int count){auto moves=new DeferredWindowMoves;moves->reserve(std::max(0,count));return moves;}
HDWP DeferWindowPos(HDWP batch,HWND h,HWND after,int x,int y,int width,int height,UINT flags){if(!batch)return nullptr;static_cast<DeferredWindowMoves*>(batch)->push_back({h,after,x,y,width,height,flags});return batch;}
BOOL EndDeferWindowPos(HDWP batch){std::unique_ptr<DeferredWindowMoves>moves(static_cast<DeferredWindowMoves*>(batch));if(!moves)return FALSE;for(auto&m:*moves)SetWindowPos(m.window,m.after,m.x,m.y,m.width,m.height,m.flags);return TRUE;}
BOOL IsIconic(HWND h){id object=(id)h;NSWindow*window=[object isKindOfClass:[NSWindow class]]?object:[object isKindOfClass:[NSView class]]?[object window]:nil;return window.miniaturized;}
HWND GetAncestor(HWND h,UINT kind){id object=(id)h;NSWindow*window=[object isKindOfClass:[NSWindow class]]?object:[object isKindOfClass:[NSView class]]?[object window]:nil;if(kind==GA_ROOTOWNER)while(window.parentWindow)window=window.parentWindow;return window?(HWND)window:h;}
BOOL EnumThreadWindows(DWORD,BOOL(*proc)(HWND,LPARAM),LPARAM data){return EnumWindows(proc,data);}
int MapWindowPoints(HWND from,HWND to,POINT*points,UINT count){if(!points||!count)return 0;POINT first=points[0];for(UINT i=0;i<count;i++){if(from)ClientToScreen(from,&points[i]);if(to)ScreenToClient(to,&points[i]);}return MAKELONG(points[0].x-first.x,points[0].y-first.y);}
BOOL ValidateRect(HWND h,const RECT*){id object=(id)h;NSView*view=[object isKindOfClass:[NSWindow class]]?[object contentView]:[object isKindOfClass:[NSView class]]?object:nil;if(!view)return FALSE;view.needsDisplay=NO;return TRUE;}
int GetDlgCtrlID(HWND h){id object=(id)h;return [object respondsToSelector:@selector(tag)]?int([object tag]):0;}
BOOL DrawFocusRect(HDC dc,const RECT*r){if(!dc||!r)return FALSE;auto context=static_cast<CGContextRef>(SWELL_GetCtxGC(dc));CGContextSaveGState(context);CGContextSetRGBStrokeColor(context,.6,.8,1,.8);CGContextSetLineWidth(context,1);CGFloat dash[]={2,2};CGContextSetLineDash(context,0,dash,2);CGContextStrokeRect(context,CGRectMake(r->left+.5,r->top+.5,std::max(0,r->right-r->left-1),std::max(0,r->bottom-r->top-1)));CGContextRestoreGState(context);return TRUE;}
#undef CloseHandle
#undef WaitForSingleObject
namespace {struct FileMutex{int fd=-1;bool locked=false;};std::mutex handleMutex;std::set<FileMutex*>fileMutexes;thread_local DWORD lastMacError=0;}
HANDLE PlutoCreateMutex(const wchar_t*name){std::string value=plutoUtf8(name?name:L"Pluto");uint64_t hash=1469598103934665603ull;for(unsigned char c:value){hash^=c;hash*=1099511628211ull;}auto path=std::filesystem::temp_directory_path()/("pluto-"+std::to_string(getuid())+"-"+std::to_string(hash)+".lock");auto*m=new FileMutex;m->fd=open(path.c_str(),O_CREAT|O_RDWR,0600);if(m->fd<0){delete m;return nullptr;}m->locked=flock(m->fd,LOCK_EX|LOCK_NB)==0;lastMacError=m->locked?0:ERROR_ALREADY_EXISTS;{std::lock_guard<std::mutex>guard(handleMutex);fileMutexes.insert(m);}return m;}
DWORD PlutoGetLastError(){return lastMacError;}
BOOL PlutoCloseHandle(HANDLE h){{std::lock_guard<std::mutex>guard(handleMutex);auto*m=static_cast<FileMutex*>(h);auto i=fileMutexes.find(m);if(i!=fileMutexes.end()){fileMutexes.erase(i);if(m->locked)flock(m->fd,LOCK_UN);close(m->fd);delete m;return TRUE;}}return ::CloseHandle(h);}
DWORD PlutoWaitForSingleObject(HANDLE h,DWORD timeout){FileMutex*m=nullptr;{std::lock_guard<std::mutex>guard(handleMutex);auto i=fileMutexes.find(static_cast<FileMutex*>(h));if(i!=fileMutexes.end())m=*i;}if(!m)return ::WaitForSingleObject(h,timeout);auto start=GetTickCount64();while(!m->locked){m->locked=flock(m->fd,LOCK_EX|LOCK_NB)==0;if(m->locked)break;if(timeout!=INFINITE&&GetTickCount64()-start>=timeout)return WAIT_TIMEOUT;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return WAIT_OBJECT_0;}
BOOL ReleaseMutex(HANDLE h){std::lock_guard<std::mutex>guard(handleMutex);auto*m=static_cast<FileMutex*>(h);if(!fileMutexes.count(m))return FALSE;if(m->locked)flock(m->fd,LOCK_UN);m->locked=false;return TRUE;}
