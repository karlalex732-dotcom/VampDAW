// The native controls keep AppKit tracking and keyboard behavior. Their faces
// use the same palette and icon paths as the workstation.
HDC SWELL_CreateGfxContext(void*);

// AppKit can override the font and background of a standard header at draw time.
// Keep the native table's tracking, sorting, accessibility and resize behavior.
@interface PlutoTableHeaderCell : NSTableHeaderCell
@end

@interface PlutoButtonCell : NSButtonCell {
@public
    BOOL check;
    BOOL primary;
}
@end
@interface PlutoPopupCell : NSPopUpButtonCell
@end

namespace {
NSColor* themeColor(COLORREF color) {
    return [NSColor colorWithRed:GetRValue(color)/255.0 green:GetGValue(color)/255.0
        blue:GetBValue(color)/255.0 alpha:1];
}

void drawControlFace(NSView* view, NSRect bounds, NSString* title, bool enabled,
                     bool pressed, bool primary, bool check, bool checked, bool popup) {
    using namespace pluto::ui;
    if (NSIsEmptyRect(bounds)) return;
    NSGraphicsContext* context = [NSGraphicsContext currentContext];
    HDC dc = SWELL_CreateGfxContext(context);
    if (!dc) return;
    CGContextRef canvas = static_cast<CGContextRef>(SWELL_GetCtxGC(dc));
    CGContextSaveGState(canvas);
    CGContextTranslateCTM(canvas, NSMinX(bounds), view.flipped ? NSMinY(bounds) : NSMaxY(bounds));
    if (!view.flipped) CGContextScaleCTM(canvas, 1, -1);
    {
        Gdiplus::Graphics graphics(dc);
        const auto& palette = nativePalette;
        const float width = bounds.size.width;
        const float height = bounds.size.height;
        const Gdiplus::RectF face{0, 0, width, height};
        const auto caption = actionCaption(plutoWide(title.UTF8String ?: ""));
        ButtonState state;
        state.enabled = enabled;
        state.primary = primary;
        state.pressed = pressed;
        state.focus = view.window.firstResponder == view;
        state.selected = !check && GetPropW((HWND)view,L"Pluto.Selected") != nullptr;
        auto ink = buttonInk(palette, state);
        Gdiplus::SolidBrush fill(buttonColor(palette.panel));
        graphics.FillRectangle(&fill, face);
        if (popup) {
            Gdiplus::GraphicsPath path;
            buttonPath(path, face, buttonRadius(face));
            Gdiplus::SolidBrush field(buttonColor(palette.field));
            graphics.FillPath(&field, &path);
        }
        if (!check) drawButtonChrome(graphics, face, palette, state);
        if (popup && !state.focus && width>24 && height>12) {
            Gdiplus::Pen rim(buttonColor(buttonMix(palette.field,palette.text,.16f)));
            graphics.DrawLine(&rim,8.f,2.f,width-8.f,2.f);
        }
        auto textBounds = Gdiplus::RectF{8, 0, std::max(0.f,width-16), height};
        bool iconOnly = !popup && !check && drawButtonSymbol(graphics, face, caption, ink);
        if (popup) {
            drawPreviewIcon(graphics, {width-24,0,20,height}, ButtonIcon::ChevronDown, ink, 12);
            textBounds.Width = std::max(0.f,width-36);
        } else if (check) {
            Gdiplus::GraphicsPath path;
            Gdiplus::RectF mark{2,(height-15)/2,15,15};
            buttonPath(path,mark,3);
            Gdiplus::SolidBrush field(buttonColor(palette.field));
            Gdiplus::Pen outline(buttonColor(checked?palette.accent:palette.line));
            graphics.FillPath(&field,&path);
            graphics.DrawPath(&outline,&path);
            if (checked) {
                ButtonState selected;
                selected.tone = ButtonTone::Positive;
                Gdiplus::Pen tick(buttonColor(buttonStateAccent(palette,selected)),1.6f);
                graphics.DrawLine(&tick,5,mark.Y+8,8,mark.Y+11);
                graphics.DrawLine(&tick,8,mark.Y+11,14,mark.Y+4);
            }
            textBounds.X=24;
            textBounds.Width=std::max(0.f,width-29);
        }
        if (!iconOnly && textBounds.Width>0) {
            auto font=makeInterfaceFont(13);
            Gdiplus::RectF measured{};
            graphics.MeasureString(caption.c_str(),-1,font.get(),{0,0},&measured);
            if(!check&&!popup){
                auto icon=nativeActionIcon(caption);
                constexpr float iconSize=15,gap=5;
                const float labelWidth=measured.Width+2;
                if(icon!=ButtonIcon::None&&labelWidth+iconSize+gap<=textBounds.Width){
                    const float x=(width-labelWidth-iconSize-gap)*.5f;
                    drawPreviewIcon(graphics,{x,0,iconSize,height},icon,ink);
                    textBounds={x+iconSize+gap,0,labelWidth,height};
                }
            }
            if(measured.Width>textBounds.Width)font=makeInterfaceFont(std::max(10.f,13*textBounds.Width/measured.Width));
            Gdiplus::SolidBrush pen(buttonColor(ink));
            Gdiplus::StringFormat format;
            format.SetAlignment(popup||check?Gdiplus::StringAlignmentNear:Gdiplus::StringAlignmentCenter);
            format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            format.SetTrimming(Gdiplus::StringTrimmingNone);
            graphics.DrawString(caption.c_str(),-1,font.get(),textBounds,&format,&pen);
        }
    }
    CGContextRestoreGState(canvas);
    SWELL_DeleteGfxContext(dc);
}

void applyButtonFace(NSButton* button, DWORD style) {
    if ((style & 0x0f) == BS_OWNERDRAW || (style & BS_BITMAP)) return;
    NSString* title = [[button title] copy];
    auto action = button.action;
    auto target = button.target;
    auto value = button.state;
    auto cell = [[PlutoButtonCell alloc] initTextCell:title];
    cell->check = (style & 0x0f) == BS_AUTOCHECKBOX || (style & 0x0f) == BS_AUTO3STATE;
    cell->primary = (style & BS_DEFPUSHBUTTON) != 0;
    cell.bordered = NO;
    cell.enabled = button.enabled;
    [cell setButtonType:cell->check ? NSSwitchButton : NSMomentaryPushInButton];
    cell.allowsMixedState = (style & 0x0f) == BS_AUTO3STATE;
    cell.state = value;
    button.cell = cell;
    button.target = target;
    button.action = action;
    if (cell->primary) {
        button.keyEquivalent = @"\r";
        button.window.defaultButtonCell = cell;
    }
    [title release];
    [cell release];
}

void applyPopupFace(NSPopUpButton* button) {
    auto action = button.action;
    auto target = button.target;
    auto cell = [[PlutoPopupCell alloc] initTextCell:@"" pullsDown:NO];
    button.cell = cell;
    button.target = target;
    button.action = action;
    button.autoenablesItems = NO;
    [cell release];
}

void invalidatePopupFace(HWND handle) {
    id view = (id)handle;
    if ([view isKindOfClass:[NSPopUpButton class]]) [(NSView*)view setNeedsDisplay:YES];
}
}

@implementation PlutoTableHeaderCell
-(void)drawWithFrame:(NSRect)frame inView:(NSView*)view {
    if(NSIsEmptyRect(frame))return;
    const auto& palette=pluto::ui::nativePalette;
    NSFont* face=self.font;
    if(!face)return;
    [NSGraphicsContext saveGraphicsState];
    NSRectClip(frame);
    COLORREF surface=self.highlighted?palette.field:palette.panel;
    [themeColor(surface) setFill];
    NSRectFill(frame);
    CGFloat scale=view.window.backingScaleFactor;
    CGFloat pixel=1.0/(scale>0?scale:1.0);
    CGFloat top=view.isFlipped?NSMinY(frame):NSMaxY(frame)-pixel;
    CGFloat bottom=view.isFlipped?NSMaxY(frame)-pixel:NSMinY(frame);
    [themeColor(pluto::ui::buttonMix(surface,palette.text,.13f)) setFill];
    NSRectFill(NSMakeRect(NSMinX(frame),top,NSWidth(frame),pixel));
    [themeColor(pluto::ui::buttonMix(surface,palette.line,.8f)) setFill];
    NSRectFill(NSMakeRect(NSMinX(frame),bottom,NSWidth(frame),pixel));
    NSRectFill(NSMakeRect(NSMaxX(frame)-pixel,NSMinY(frame),pixel,NSHeight(frame)));
    NSString* label=self.stringValue;
    NSDictionary* attrs=@{ NSFontAttributeName:face, NSForegroundColorAttributeName:themeColor(palette.text) };
    NSSize size=[label sizeWithAttributes:attrs];
    CGFloat x=NSMinX(frame)+5;
    if(self.alignment==NSTextAlignmentCenter)x=NSMidX(frame)-size.width/2;
    if(self.alignment==NSTextAlignmentRight)x=NSMaxX(frame)-size.width-5;
    [label drawAtPoint:NSMakePoint(round(x),round(NSMidY(frame)-size.height/2)) withAttributes:attrs];
    [NSGraphicsContext restoreGraphicsState];
}
@end

@implementation PlutoButtonCell
-(void)drawWithFrame:(NSRect)bounds inView:(NSView*)view {
    drawControlFace(view,bounds,self.title,self.enabled,[self isHighlighted],primary,
                    check,self.state!=NSControlStateValueOff,false);
}
@end

@implementation PlutoPopupCell
-(void)drawWithFrame:(NSRect)bounds inView:(NSView*)view {
    auto button = (NSPopUpButton*)view;
    drawControlFace(view,bounds,button.titleOfSelectedItem,self.enabled,
                    [self isHighlighted],false,false,false,true);
}
@end
