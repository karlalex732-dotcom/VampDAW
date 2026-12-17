#include "plugin_brand.hpp"
#include "brand_artwork.hpp"
#include "native_window_style.hpp"
#include "native_popup.hpp"
#define TrackPopupMenu pluto::ui::trackPopupMenu
#include "window_lifecycle.hpp"
#include "native_fx.hpp"
#include "localization.hpp"
#include <windowsx.h>
#include <commdlg.h>
#include <commctrl.h>
#include <complex>
#include <sstream>
#include <locale>
#include <iomanip>
#include "ui_prompt.hpp"
#include "oracle_picker.hpp"
#include "native_biquad.hpp"
#include <gdiplus.h>
#include <dwmapi.h>
namespace pluto {
namespace {
const COLORREF&background=ui::nativePalette.panel,&panelColor=ui::nativePalette.field,&accent=ui::nativePalette.accent,&ink=ui::nativePalette.text,&mutedInk=ui::nativePalette.muted;
std::wstring numberFx(double value,int digits=1){std::wostringstream s;s<<std::fixed<<std::setprecision(digits)<<value;return s.str();}
void fillFx(HDC dc,RECT rect,COLORREF color){auto brush=CreateSolidBrush(color);FillRect(dc,&rect,brush);DeleteObject(brush);}
void textFx(HDC dc,const std::wstring&value,RECT rect,COLORREF color=ink,UINT flags=DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS){SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);auto localized=ui::actionCaption(ui::translate(value));
#ifdef __APPLE__
    replaceBrandText(localized,L"Cmd",L"Command");
#endif
    DrawTextW(dc,localized.c_str(),-1,&rect,flags);}
#include "flight_deck.inc"
#include "flight_monitor.inc"
void buttonTextFx(HDC dc,const std::wstring&value,RECT rect,COLORREF color){auto old=SelectObject(dc,ui::nativeFont());rect.left+=6;rect.right-=6;textFx(dc,value,rect,color,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);SelectObject(dc,old);}
COLORREF buttonFx(NativeEffect&fx,HDC dc,RECT rect,bool selected=false,bool primary=false,bool enabled=true){
    ui::ButtonState state;state.selected=selected;state.primary=primary;state.enabled=enabled;
    if(EqualRect(&rect,&fx.hoverRect)&&ui::hoverMotionEnabled&&ui::hoverMotionLevel>0)state.hover=fx.hoverGlow.value;
    if(IsWindowVisible(fx.window)&&(GetKeyState(VK_LBUTTON)&0x8000)){POINT point;GetCursorPos(&point);ScreenToClient(fx.window,&point);state.pressed=PtInRect(&rect,point)!=FALSE;}
    {Gdiplus::Graphics g(dc);ui::drawButtonChrome(g,{(float)rect.left,(float)rect.top,(float)(rect.right-rect.left),(float)(rect.bottom-rect.top)},ui::nativePalette,state);}
    return ui::buttonInk(ui::nativePalette,state);
}
struct LayoutFx {
    int w,h,cols,row,header,rows,count,displayHeight;
    bool compressor=false;
    LayoutFx(HWND window,double scale,int kind){
        RECT r;GetClientRect(window,&r);w=r.right;h=r.bottom;
        count=(int)nativeSpecs()[kind].parameters.size();
        compressor=kind>=3&&kind<=5&&count==9&&w>=820&&h>=440;
        displayHeight=(int)clamp(h*(kind==29||kind==31?.36:.315),92,kind==29||kind==31?200:183);
        header=kind==0?124:displayHeight+(compressor?74:102);
        const int cap=(int)clamp((w-32)/(132*scale),1,7);
        rows=compressor?1:std::max(1,(count+cap-1)/cap);
        cols=compressor?6:(count+rows-1)/rows;
        row=(int)clamp((h-header-(compressor?91:40))/double(rows),110,compressor?231:207);
    }
    int page()const{return std::max(1,h-header-(compressor?91:40));}
    int content()const{return rows*row;}
    RECT rect(int index,int scroll)const{
        if(compressor&&index>=4&&index<=6){
            int item=index==5?0:index==4?1:2;
            int span=(w-280)/3,x=25+item*span;
            return {x,h-81,x+span-12,h-39};
        }
        if(compressor&&index>=7)index-=3;
        int line=index/cols,n=compressor?6:std::min(cols,count-line*cols),pos=index%cols;
        const int cell=std::min(247,(w-32)/std::max(1,n)),start=(w-n*cell)/2,top=header+row*line-scroll+std::max(0,(page()-row*rows)/2);
        return {start+pos*cell+1,top+1,start+(pos+1)*cell-1,top+row-3};
    }
};
fs::path presetFile(HWND owner,bool save){
    wchar_t file[32768]{};OPENFILENAMEW ofn{sizeof ofn};ofn.hwndOwner=owner;
    std::wstring filter=ui::language?L"Пресет эффекта Pluto (*.plutopreset)":L"Pluto effect preset (*.plutopreset)";
    filter.push_back(0);filter+=L"*.plutopreset";
    if(!save)filter+=L";*"+legacyPresetExtension();
    filter.push_back(0);
    ofn.lpstrFilter=filter.c_str();ofn.lpstrFile=file;ofn.nMaxFile=32768;
    ofn.lpstrDefExt=L"plutopreset";
    ofn.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(save?GetSaveFileNameW(&ofn):GetOpenFileNameW(&ofn)))return {};
    fs::path path(file);
    if(save&&path.extension().empty())path+=L".plutopreset";
    return path;
}
template<size_t N>void fftFx(std::array<std::complex<double>,N>&a){for(size_t i=1,j=0;i<N;i++){size_t bit=N/2;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j)std::swap(a[i],a[j]);}for(size_t length=2;length<=N;length*=2){auto step=std::polar(1.,-6.283185307179586/length);for(size_t i=0;i<N;i+=length){std::complex<double>w=1;for(size_t j=0;j<length/2;j++){auto x=a[i+j],y=w*a[i+j+length/2];a[i+j]=x+y;a[i+j+length/2]=x-y;w*=step;}}}}
}
#include "native_eq_editor.inc"
namespace {
constexpr UINT_PTR fxHoverTimer=0x564748;
void paintFxHover(NativeEffect&fx,HDC dc){
    if(!ui::hoverMotionEnabled||!ui::hoverMotionLevel){fx.hoverGlow.reset();KillTimer(fx.window,fxHoverTimer);return;}
    fx.hoverGlow.advance(GetTickCount64());if(!fx.hoverGlow.moving)KillTimer(fx.window,fxHoverTimer);
    auto r=fx.hoverRect;if(fx.hoverGlow.value>0&&r.right>r.left){Gdiplus::Graphics g(dc);ui::drawHoverGlow(g,Gdiplus::RectF((float)r.left,(float)r.top,(float)(r.right-r.left),(float)(r.bottom-r.top)),fx.hoverGlow.value,ui::hoverMotionLevel,accent);}
}
void fxHoverInput(NativeEffect&fx,UINT message,LPARAM l){
    if(message!=WM_MOUSEMOVE&&message!=WM_MOUSELEAVE&&message!=WM_KILLFOCUS&&message!=WM_SIZE&&message!=WM_VSCROLL&&message!=WM_MOUSEWHEEL)return;
    RECT next{};int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);LayoutFx z(fx.window,fx.zoom,fx.kind);
    if(message==WM_MOUSEMOVE){
        if(fx.kind==46){int gap=8,cell=(z.w-44-gap*3)/4;if(y>=230&&y<266)for(int i=0;i<4;i++){RECT box{22+i*(cell+gap),230,22+i*(cell+gap)+cell,266};if(inEqRect(box,x,y))next=box;}}
        else if(fx.kind==0){EqLayout eq(z.w,z.h);for(auto r:{eq.source(),eq.spectrum()})if(inEqRect(r,x,y))next=r;for(int i=0;i<4;i++){auto r=eq.detail(i);if(inEqRect(r,x,y))next=r;}for(int i=0;i<2;i++){auto r=eq.output(i);if(inEqRect(r,x,y))next=r;}for(int i=0;i<7;i++){auto r=eq.tab(i);if(inEqRect(r,x,y))next=r;}}
        else if(y>=z.header&&y<z.h-35){for(size_t i=0;i<fx.spec().parameters.size();i++){auto r=z.rect((int)i,fx.scroll);r.top=std::max<LONG>(r.top,z.header);r.bottom=std::min<LONG>(r.bottom,z.h-35);if(inEqRect(r,x,y))next=r;}}
        if(!next.right&&fx.kind!=46&&y>=20&&y<53&&x>=z.w-255){int left=z.w-255;for(int width:{53,88,100}){RECT r{left,20,left+width-5,53};if(inEqRect(r,x,y))next=r;left+=width;}}
        TRACKMOUSEEVENT track{sizeof track,TME_LEAVE,fx.window,0};TrackMouseEvent(&track);
    }
    bool hovered=next.right>next.left;
    if(hovered&&!EqualRect(&next,&fx.hoverRect)){fx.hoverRect=next;fx.hoverGlow.reset();}
    fx.hoverGlow.aim(hovered,GetTickCount64());
    if(!ui::hoverMotionEnabled||!ui::hoverMotionLevel)fx.hoverGlow.reset();
    if(fx.hoverGlow.moving)SetTimer(fx.window,fxHoverTimer,ui::hoverMotionLevel==3?16:33,nullptr);
    InvalidateRect(fx.window,nullptr,FALSE);
}
}
#include "oracle_editor.inc"
#include "orbit_scope.inc"
void NativeEffect::paint(){
    if(kind==46){paintAssistant(*this);return;}
    PAINTSTRUCT ps;HDC target=BeginPaint(window,&ps);LayoutFx layout(window,zoom,kind);
#ifdef __APPLE__
    HDC dc=SWELL_CreateMemContext(target,layout.w,layout.h);
#else
    HDC dc=CreateCompatibleDC(target);auto bitmap=createPaintBitmap(target,layout.w,layout.h);auto oldBitmap=SelectObject(dc,bitmap);
#endif
    const int w=layout.w,h=layout.h;
    fillFx(dc,{0,0,w,h},RGB(5,9,15));
    deckPlate(dc,{0,0,w,h},RGB(255,214,178),RGB(120,74,44),RGB(95,67,48),16);
    deckPlate(dc,{2,2,w-2,h-2},RGB(153,168,174),RGB(36,41,46),RGB(35,21,16),14);
    deckPlate(dc,{4,4,w-4,h-4},deckMix(deckMix(panelColor,deckIvory,.10f),RGB(24,27,32),.40f),deckMix(background,RGB(7,12,16),.52f),deckMix(ui::nativePalette.line,deckCopper,.76f),10);
    deckPlate(dc,{6,6,w-6,64},deckMix(panelColor,deckIvory,.125f),deckMix(background,RGB(8,15,21),.50f),deckMix(background,ink,.16f),9);
    if(kind!=0){
        int bottom=layout.compressor?h-90:h-36;
        deckPlate(dc,{11,layout.compressor?66:86,w-11,bottom+1},RGB(2,6,9),deckMix(deckCopper,ink,.38f),RGB(5,8,12),15);
        deckPlate(dc,{12,layout.compressor?67:87,w-12,bottom},deckMix(panelColor,deckIvory,.148f),deckMix(background,RGB(19,23,26),.55f),deckMix(deckCopper,background,.49f),14);
    }
    flightEnamel(dc,w,h);
    for(float x:{14.f,w-14.f})for(float y:{14.f,h-15.f})deckScrew(dc,x,y);
    auto font=CreateFontW(17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,ui::InterfaceFont);
    auto titleFont=CreateFontW(w>700?29:w>550?20:16,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,ui::InterfaceFont);
    auto oldFont=SelectObject(dc,titleFont);
    {Gdiplus::Graphics artwork(dc);ui::drawBrandArtwork(artwork,{21,12,43,43});}
    if(w>700){
        textFx(dc,L"PLUTO",{67,10,164,58},deckIvory);
        fillFx(dc,{165,21,166,49},deckCopper);
    }
    SetTextColor(dc,ink);SetBkMode(dc,TRANSPARENT);RECT titleRect{w>700?184:66,10,w-260,58};DrawTextW(dc,wide(spec().name).c_str(),-1,&titleRect,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);SelectObject(dc,font);
    const wchar_t*buttons[]={activeB?L"B":L"A",activeB?L"B → A":L"A → B",L"Preset ▾"};
    int widths[]={53,88,100};int x=w-255;
    for(int i=0;i<3;i++){
        RECT r{x,20,x+widths[i]-5,53};bool hot=EqualRect(&r,&hoverRect)&&hoverGlow.value>.01f;
        deckKey(dc,r,i==0||hot,i==0?accent:deckIvory);
        buttonTextFx(dc,buttons[i],r,(i==0||hot)?RGB(12,21,27):ink);x+=widths[i];
    }
    const double input=20*std::log10(std::max(1e-7f,inputPeak.load())),output=20*std::log10(std::max(1e-7f,outputPeak.load()));
    int split=w/3;
    for(int i=0;i<3;i++){
        double v=i==0?input:i==1?output:reduction.load();
        auto value=v< -110?std::wstring(L"−∞"):numberFx(v);
        RECT r{16+i*split,65,(i+1)*split-16,89};
        if(layout.compressor)r={w-263+80*i,h-76,w-184+80*i,h-43};
        if(layout.compressor){
            deckPlate(dc,r,RGB(2,10,14),RGB(9,24,27),deckMix(panelColor,deckIvory,.31f),4);
            textFx(dc,std::wstring(i==0?L"I ":i==1?L"O ":L"GR ")+value,r,i==2?deckIvory:accent,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }else textFx(dc,std::wstring(i==0?L"IN   ":i==1?L"OUT   ":L"GR   ")+value+L" dB",r,i==2?deckIvory:v>0?deckOrange:accent,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    if(kind==0){
        deckPlate(dc,{18,92,w-18,116},RGB(4,11,15),RGB(8,28,32),ui::nativePalette.line,5);
        for(int i=0;i<88;i++){
            int left=24+(w-48)*i/88,right=24+(w-48)*(i+1)/88;
            fillFx(dc,{left,98,right-2,110},output>-60.+60.*i/88?(i<74?accent:i<84?deckIvory:deckOrange):panelColor);
        }
        paintEqualizer(*this,dc,w,h);
    }else{
        RECT screen{13,layout.compressor?69:89,w-13,layout.header-7};
        if(layout.compressor)fillFx(dc,{15,h-89,w-15,h-88},deckMix(panelColor,deckCopper,.7f));
        if(kind==29||kind==31)orbitScopePanel(*this,dc,screen);else deckMonitor(*this,dc,screen);
        int saved=SaveDC(dc);IntersectClipRect(dc,0,layout.header,w,h-35);
        for(int i=0;i<layout.count;i++){
            RECT r=layout.rect(i,scroll);if(r.bottom<layout.header||r.top>h-35)continue;
            bool hot=drag==i||(hoverGlow.value>.01f&&hoverRect.left==r.left&&hoverRect.top==std::max<LONG>(r.top,layout.header));
            deckParameter(*this,dc,i,r,hot);
        }
        RestoreDC(dc,saved);
    }
    fillFx(dc,{20,h-34,w-20,h-33},deckMix(background,deckCopper,.36f));
    if(kind==0)textFx(dc,L"Drag: frequency / gain · Wheel: Q · Right-click: filter / exact · Ctrl: fine",{28,layout.h-31,layout.w-28,layout.h-3},mutedInk);
    else {auto hint=ui::displayKeys(ui::language?L"Тянуть / колесо · Ctrl: точнее · Shift: прокрутка · ПКМ: число · 2×: сброс":L"Drag / wheel · Ctrl: fine · Shift: scroll · Right-click: exact · 2×: reset");
#ifdef __APPLE__
        replaceBrandText(hint,L"Cmd",L"Command");
#endif
        RECT r{28,layout.h-31,layout.w-(kind>=11&&kind<=14?160:20),layout.h-3};SetTextColor(dc,mutedInk);SetBkMode(dc,TRANSPARENT);DrawTextW(dc,hint.c_str(),-1,&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
    if(kind>=11&&kind<=14)textFx(dc,L"Quality: "+std::to_wstring(1<<quality.load())+L"x ▾",{layout.w-152,layout.h-31,layout.w-12,layout.h-3},accent,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    paintFxHover(*this,dc);BitBlt(target,0,0,layout.w,layout.h,dc,0,0,SRCCOPY);SelectObject(dc,oldFont);DeleteObject(font);DeleteObject(titleFont);
#ifdef __APPLE__
    SWELL_DeleteGfxContext(dc);
#else
    SelectObject(dc,oldBitmap);DeleteObject(bitmap);DeleteDC(dc);
#endif
    EndPaint(window,&ps);
}
LRESULT CALLBACK NativeEffect::windowProc(HWND h,UINT message,WPARAM w,LPARAM l){
    auto*self=(NativeEffect*)GetWindowLongPtrW(h,GWLP_USERDATA);if(message==WM_NCCREATE){self=(NativeEffect*)((CREATESTRUCTW*)l)->lpCreateParams;self->window=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)self);}if(!self)return DefWindowProcW(h,message,w,l);
    if(message==WM_NCDESTROY)ui::unwatchHoverWindow(h);
    fxHoverInput(*self,message,l);
    if(message==WM_TIMER&&w==fxHoverTimer){self->hoverGlow.advance(GetTickCount64());if(!self->hoverGlow.moving||!ui::hoverMotionEnabled||!ui::hoverMotionLevel)KillTimer(h,fxHoverTimer);InvalidateRect(h,nullptr,FALSE);return 0;}
#ifdef __APPLE__
    if(message==WM_TIMER&&self->hoverGlow.target>0){POINT point;GetCursorPos(&point);ScreenToClient(h,&point);RECT client;GetClientRect(h,&client);if(!PtInRect(&client,point))fxHoverInput(*self,WM_MOUSELEAVE,0);}
#endif
    if(self->kind==46)return assistantWindowProc(*self,h,message,w,l);
    auto refresh=[&]{if(self->kind==0){ShowScrollBar(h,SB_VERT,FALSE);InvalidateRect(h,nullptr,FALSE);return;}LayoutFx z(h,self->zoom,self->kind);SCROLLINFO si{sizeof si,SIF_RANGE|SIF_PAGE|SIF_POS};si.nMin=0;si.nMax=z.content()-1;si.nPage=z.page();self->scroll=(int)clamp(self->scroll,0,std::max(0,si.nMax+1-(int)si.nPage));si.nPos=self->scroll;SetScrollInfo(h,SB_VERT,&si,TRUE);InvalidateRect(h,nullptr,FALSE);};
    auto hit=[&](int x,int y){if(self->kind==0){RECT r;GetClientRect(h,&r);return eqParameterAt(*self,EqLayout(r.right,r.bottom),x,y);}LayoutFx z(h,self->zoom,self->kind);if(y<z.header||y>z.h-35)return -1;for(size_t i=0;i<self->spec().parameters.size();i++){auto rect=z.rect((int)i,self->scroll);POINT point{x,y};if(PtInRect(&rect,point))return(int)i;}return -1;};
    bool undoKey=w=='Z'||w==L'я'||w==L'Я',redoKey=w=='Y'||w==L'н'||w==L'Н';
    if(message==WM_KEYDOWN&&(GetKeyState(VK_CONTROL)&0x8000)&&(undoKey||redoKey)){bool redo=redoKey||(GetKeyState(VK_SHIFT)&0x8000);auto&from=redo?self->editorRedo:self->editorUndo;auto&to=redo?self->editorUndo:self->editorRedo;auto current=self->state();while(!from.empty()&&from.back()==current)from.pop_back();if(!from.empty()){to.push_back(std::move(current));auto state=from.back();from.pop_back();self->restore(state);self->edited=true;refresh();}return 0;}
    bool editWheel=false;if(message==WM_MOUSEWHEEL){POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&point);editWheel=hit(point.x,point.y)>=0;if(self->kind==0){RECT r;GetClientRect(h,&r);editWheel|=inEqRect(EqLayout(r.right,r.bottom).graph,point.x,point.y);}else if(GetKeyState(VK_SHIFT)&0x8000)editWheel=false;}
    bool editKey=self->kind==0&&message==WM_KEYDOWN&&(w==VK_LEFT||w==VK_RIGHT||w==VK_UP||w==VK_DOWN||w==VK_DELETE);
    if(message==WM_LBUTTONDOWN||message==WM_LBUTTONDBLCLK||message==WM_RBUTTONUP||editKey||(editWheel&&GetTickCount64()-self->editorWheelTime>250)){auto current=self->state();if(self->editorUndo.empty()||self->editorUndo.back()!=current){self->editorUndo.push_back(std::move(current));if(self->editorUndo.size()>100)self->editorUndo.erase(self->editorUndo.begin());}self->editorRedo.clear();}if(editWheel)self->editorWheelTime=GetTickCount64();
    if(self->kind==0&&equalizerInput(*self,h,message,w,l)){refresh();return 0;}
    switch(message){
        case WM_PAINT:self->paint();return 0;
        case WM_ERASEBKGND:return 1;
        case WM_TIMER:if(IsWindowVisible(h))InvalidateRect(h,nullptr,FALSE);return 0;
        case WM_SIZE:refresh();return 0;
        case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize=self->kind==0?POINT{720,520}:POINT{480,360};return 0;
        case WM_CLOSE:closePanelWindow(h);return 0;
        case WM_DESTROY:KillTimer(h,1);self->window=nullptr;return 0;
        case WM_VSCROLL:{SCROLLINFO si{sizeof si,SIF_ALL};GetScrollInfo(h,SB_VERT,&si);int code=LOWORD(w);if(code==SB_THUMBTRACK)self->scroll=si.nTrackPos;else if(code==SB_THUMBPOSITION)self->scroll=HIWORD(w);else if(code==SB_TOP)self->scroll=0;else if(code==SB_BOTTOM)self->scroll=si.nMax;else self->scroll+=(code==SB_LINEUP?-30:code==SB_LINEDOWN?30:code==SB_PAGEUP?-(int)si.nPage:code==SB_PAGEDOWN?(int)si.nPage:0);refresh();return 0;}
        case WM_KEYDOWN:if(w==VK_ESCAPE){SendMessageW(h,WM_CLOSE,0,0);return 0;}if(w==VK_UP||w==VK_DOWN||w==VK_PRIOR||w==VK_NEXT){self->scroll+=(w==VK_UP?-35:w==VK_DOWN?35:w==VK_PRIOR?-200:200);refresh();return 0;}break;
        case WM_MOUSEWHEEL:{POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&point);int index=hit(point.x,point.y),delta=GET_WHEEL_DELTA_WPARAM(w);if(index>=0&&delta&&(self->kind==0||!(GetKeyState(VK_SHIFT)&0x8000))){auto&p=self->spec().parameters[index];double current=self->values[index].load();double step=p.stepped&&p.high>p.low?1./(p.high-p.low):((GetKeyState(VK_CONTROL)&0x8000)?.001:.01);self->set(index,current+delta/120.*step,true);refresh();}else if(self->kind!=0){int distance=(int)std::lround(delta/120.*45);if(delta&&!distance)distance=delta>0?1:-1;self->scroll-=distance;refresh();}return 0;}
        case WM_LBUTTONDBLCLK:{int index=hit(GET_X_LPARAM(l),GET_Y_LPARAM(l));if(index>=0){auto&p=self->spec().parameters[index];self->set(index,p.normalized(p.initial),true);refresh();}return 0;}
        case WM_RBUTTONUP:{int index=hit(GET_X_LPARAM(l),GET_Y_LPARAM(l));if(index>=0){auto&p=self->spec().parameters[index];auto value=TextPrompt::show(h,ui::translate(wide(p.name))+L" / "+wide(p.unit),numberFx(p.value(self->values[index].load()),4));if(value)try{std::replace(value->begin(),value->end(),L',',L'.');std::wistringstream input(*value);input.imbue(std::locale::classic());double n;if(!(input>>n)||!std::isfinite(n))throw std::runtime_error("Invalid number");input>>std::ws;if(!input.eof())throw std::runtime_error("Invalid number");self->set(index,p.normalized(n),true);}catch(...){MessageBoxW(h,ui::translate(L"Enter a valid number").c_str(),L"Pluto",MB_OK);}refresh();}return 0;}
        case WM_LBUTTONDOWN:{int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);LayoutFx z(h,self->zoom,self->kind);
            int item=-1;{int left=z.w-255;int widths[]={53,88,100};POINT point{x,y};for(int i=0;i<3;i++){RECT box{left,20,left+widths[i]-5,53};if(PtInRect(&box,point))item=i;left+=widths[i];}}if(item>=0){if(item==0){auto&old=self->activeB?self->bankB:self->bankA;auto&next=self->activeB?self->bankA:self->bankB;for(int i=0;i<ParameterCapacity;i++)old[i]=self->values[i].load();self->activeB=!self->activeB;for(size_t i=0;i<self->spec().parameters.size();i++)self->set((uint32_t)i,next[i],true);}else if(item==1){auto&next=self->activeB?self->bankA:self->bankB;for(int i=0;i<ParameterCapacity;i++)next[i]=self->values[i].load();self->edited=true;}else{HMENU menu=CreatePopupMenu();for(auto row:std::array<std::pair<int,const wchar_t*>,4>{{{1,L"Default"},{2,L"Parallel / 35%"},{3,L"Save preset…"},{4,L"Load preset…"}}})if(row.first!=2||self->kind!=31)AppendMenuW(menu,MF_STRING,row.first,ui::translate(row.second).c_str());POINT pt;GetCursorPos(&pt);int command=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,h,nullptr);DestroyMenu(menu);if(command==1||command==2){for(size_t i=0;i<self->spec().parameters.size();i++){auto&p=self->spec().parameters[i];self->set((uint32_t)i,p.normalized(command==2&&self->kind!=31&&i==(self->kind==0?18:self->spec().parameters.size()-2)?35:p.initial),true);}}if(command==3||command==4){auto path=presetFile(h,command==3);if(!path.empty())try{if(command==3){std::ofstream file(path);file<<self->state().dump(2);file.flush();file.close();if(!file)throw std::runtime_error("Cannot save preset");}else{std::ifstream file(path);Json data;file>>data;normalizeNativeState(data);if(data.value("native","")!=self->spec().id)throw std::runtime_error("This preset belongs to a different effect");self->restore(data);self->edited=true;}}catch(const std::exception&e){std::string reason=e.what();if(reason=="Cannot save preset"||reason=="This preset belongs to a different effect")ui::messageBox(h,wide(reason).c_str(),L"Pluto",MB_OK);else MessageBoxW(h,ui::language?(command==3?L"Не удалось сохранить пресет.":L"Не удалось прочитать пресет. Проверьте файл."):(command==3?L"Could not save the preset.":L"Could not read the preset. Check the file."),L"Pluto",MB_OK);}}}refresh();return 0;}
            if(y>=z.h-33&&x>=z.w-155&&self->kind>=11&&self->kind<=14){self->quality=(self->quality.load()+1)%3;self->edited=true;refresh();return 0;}
            int index=hit(x,y);if(index>=0){
                auto&s=self->spec().parameters[index];
                if(s.stepped&&s.low==0&&s.high==1){self->set(index,self->values[index].load()>.5?0:1,true);refresh();return 0;}
                self->drag=index;self->dragX=(float)x;self->deckDragY=(float)y;self->dragValue=self->values[index].load();SetCapture(h);refresh();
            }return 0;
        }
        case WM_MOUSEMOVE:if(self->drag>=0&&GetCapture()==h){float x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
            const float dx=x-self->dragX,dy=self->deckDragY-y,travel=std::abs(dy)>=std::abs(dx)?dy:dx;
            self->dragValue=clamp(self->dragValue+travel*((GetKeyState(VK_CONTROL)&0x8000)?.00045:.005),0,1);
            self->set(self->drag,self->dragValue,true);self->dragX=x;self->deckDragY=y;refresh();}return 0;
        case WM_LBUTTONUP:self->drag=-1;ReleaseCapture();return 0;
        case WM_CAPTURECHANGED:self->drag=-1;return 0;
    }return DefWindowProcW(h,message,w,l);
}
void NativeEffect::editor(HWND parent){if(window){ShowWindow(window,SW_SHOW);SetForegroundWindow(window);return;}static bool registered=false;if(!registered){WNDCLASSW c{};c.style=CS_DBLCLKS;c.lpfnWndProc=windowProc;c.hInstance=pluginUiModule();c.lpszClassName=nativeEffectClass;c.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&c);registered=true;}auto title=wide(spec().name)+L" — Pluto";window=CreateWindowExW(0,nativeEffectClass,title.c_str(),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|(kind==0||kind==46?0:WS_VSCROLL),CW_USEDEFAULT,CW_USEDEFAULT,1000,kind==0?740:kind==46?760:kind>=3&&kind<=5?585:spec().parameters.size()>7?636:518,parent,nullptr,pluginUiModule(),this);if(window){ui::watchHoverWindow(window);ui::styleNativePanel(window);installPanelEscape(window);BOOL dark=TRUE;DwmSetWindowAttribute(window,20,&dark,sizeof dark);SetTimer(window,1,kind==0?16:33,nullptr);ShowWindow(window,SW_SHOW);}}
}
