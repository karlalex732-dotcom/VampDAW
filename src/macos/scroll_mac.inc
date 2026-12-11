// Native Cocoa scrollers for the remaining Win32 editor panels.
@interface PlutoScrollTarget:NSObject {
@public
    HWND owner;
    int bar;
    SCROLLINFO info;
    NSScroller*control;
}
-(void)changed:(NSScroller*)sender;
@end
@implementation PlutoScrollTarget
-(void)changed:(NSScroller*)sender {
    int code=SB_THUMBTRACK;
    switch(sender.hitPart){
        case NSScrollerDecrementLine:code=SB_LINEUP;break;
        case NSScrollerIncrementLine:code=SB_LINEDOWN;break;
        case NSScrollerDecrementPage:code=SB_PAGEUP;break;
        case NSScrollerIncrementPage:code=SB_PAGEDOWN;break;
        default:break;
    }
    int limit=std::max(info.nMin,info.nMax-int(info.nPage)+1);
    info.nTrackPos=info.nMin+int(std::llround(sender.doubleValue*(limit-info.nMin)));
    if(code==SB_THUMBTRACK)info.nPos=info.nTrackPos;
    SendMessage(owner,bar==SB_VERT?WM_VSCROLL:WM_HSCROLL,MAKEWPARAM(code,info.nTrackPos),0);
}
@end
namespace {
std::map<std::pair<HWND,int>,PlutoScrollTarget*>nativeScrollers;
PlutoScrollTarget*scrollTarget(HWND h,int bar,bool create){
    auto key=std::make_pair(h,bar);auto it=nativeScrollers.find(key);
    if(it!=nativeScrollers.end())return it->second;
    if(!create)return nil;
    id object=(id)h;
    NSView*view=[object isKindOfClass:[NSWindow class]]?[object contentView]:[object isKindOfClass:[NSView class]]?object:nil;
    if(!view)return nil;
    auto target=[[PlutoScrollTarget alloc]init];target->owner=h;target->bar=bar;target->info={sizeof(SCROLLINFO),SIF_ALL};
    NSRect bounds=view.bounds;CGFloat thickness=14;
    NSRect frame=bar==SB_VERT?NSMakeRect(NSMaxX(bounds)-thickness,0,thickness,bounds.size.height-thickness):NSMakeRect(0,view.flipped?NSMaxY(bounds)-thickness:0,bounds.size.width-thickness,thickness);
    target->control=[[NSScroller alloc]initWithFrame:frame];
    target->control.scrollerStyle=NSScrollerStyleLegacy;target->control.target=target;target->control.action=@selector(changed:);
    target->control.autoresizingMask=bar==SB_VERT?(NSViewMinXMargin|NSViewHeightSizable):(NSViewWidthSizable|(view.flipped?NSViewMinYMargin:NSViewMaxYMargin));
    [view addSubview:target->control];nativeScrollers[key]=target;return target;
}
void releaseScrollers(HWND h){
    for(auto it=nativeScrollers.begin();it!=nativeScrollers.end();){
        if(it->first.first!=h){++it;continue;}
        auto target=it->second;[target->control removeFromSuperview];[target->control release];[target release];it=nativeScrollers.erase(it);
    }
}
}
void ShowScrollBar(HWND h,int bar,BOOL visible){
    for(int b:{SB_HORZ,SB_VERT})if(bar==b||bar==SB_BOTH){auto target=scrollTarget(h,b,visible);if(target)target->control.hidden=!visible;}
}
int SetScrollInfo(HWND h,int bar,const SCROLLINFO*input,BOOL){
    if(!input)return 0;auto target=scrollTarget(h,bar,true);if(!target)return 0;auto&value=target->info;
    if(input->fMask&SIF_RANGE){value.nMin=input->nMin;value.nMax=input->nMax;}
    if(input->fMask&SIF_PAGE)value.nPage=input->nPage;
    if(input->fMask&SIF_POS)value.nPos=input->nPos;
    int limit=std::max(value.nMin,value.nMax-int(value.nPage)+1);value.nPos=std::clamp(value.nPos,value.nMin,limit);
    target->control.doubleValue=limit>value.nMin?double(value.nPos-value.nMin)/(limit-value.nMin):0;
    target->control.knobProportion=std::clamp(double(value.nPage)/std::max(1,value.nMax-value.nMin+1),0.,1.);
    target->control.enabled=limit>value.nMin;return value.nPos;
}
BOOL GetScrollInfo(HWND h,int bar,SCROLLINFO*out){if(!out)return FALSE;auto target=scrollTarget(h,bar,false);if(!target)return FALSE;auto mask=out->fMask;*out=target->info;out->fMask=mask;return TRUE;}
int SetScrollPos(HWND h,int bar,int position,BOOL redraw){SCROLLINFO old{sizeof old,SIF_POS};GetScrollInfo(h,bar,&old);SCROLLINFO next{sizeof next,SIF_POS};next.nPos=position;SetScrollInfo(h,bar,&next,redraw);return old.nPos;}
