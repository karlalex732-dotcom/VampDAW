    Rect pressedButton{};bool buttonPointerDown=false;
    ui::ButtonPalette buttonPalette(Color accent=crimson)const{auto native=[](Color c){return RGB(c.GetR(),c.GetG(),c.GetB());};return{native(panel),native(raised),native(lineColor),native(textColor),native(muted),native(accent)};}
    ui::ButtonState buttonState(Rect r,bool active=false,bool primary=false)const{
        r.y+=headerHitOffset;auto same=[&](Rect q){return std::abs(q.x-r.x)<.1f&&std::abs(q.y-r.y)<.1f&&std::abs(q.w-r.w)<.1f&&std::abs(q.h-r.h)<.1f;};
        ui::ButtonState s;s.selected=active;s.primary=primary;s.pressed=buttonPointerDown&&same(pressedButton);
        if(hoverGlowEnabled&&animationLevel>0)for(auto&t:hoverTrails)if(same(t.rect))s.hover=std::max(s.hover,t.envelope.value);
        return s;
    }
    ui::ButtonTone buttonActionTone(Action action,int index=0)const{
        using T=ui::ButtonTone;
        switch(action){
            case Play:case AudioPlay:case BrowserPreview:case AutoEnable:case ChannelAutomation:return T::Positive;
            case MixerFreeze:return T::Freeze;
            case Record:case ArmAudio:return T::Record;
            case Mute:case BypassPlugin:case PlaylistStretch:return T::Warning;
            case Solo:case BrowserStar:return T::Solo;
            case MonitorAudio:case PianoGhost:case SidechainAdd:case SidechainMode:case SidechainLinkMenu:return T::Monitor;
            case Loop:case Snap:case PianoSnap:case MixerInput:case Route:case PianoScale:case ClickMenu:case CountInLength:return T::Blue;
            case MixerSource:return index>=0&&index<(int)project.tracks.size()&&project.tracks[index].frozen?T::Freeze:T::Accent;
            case SettingToggle:return index==1||index==2?T::Blue:index==3?T::Monitor:T::Positive;
            case PianoExpressionToggle:case AutoOverlay:case AutoQuantize:return T::Blue;case AutoTempo:return T::Warning;case ChannelEq:return T::Monitor;case ToggleFx:return T::Purple;
            case Motion:return T::Purple;
            default:return T::Accent;
        }
    }
    Color buttonSurface(Painter&p,Rect r,bool active=false,bool primary=false,Color accent=crimson,ui::ButtonTone tone=ui::ButtonTone::Accent){auto palette=buttonPalette(accent);auto state=buttonState(r,active,primary);state.tone=tone;ui::drawButtonChrome(p.g,r.f(),palette,state);return ui::nativeColor(ui::buttonInk(palette,state));}
    void buttonLabel(Painter&p,const std::wstring&value,Rect r,float size,Color ink,int align=1,bool localize=true){
        int key=(int)(size*10)*2;auto&font=p.fonts[key];if(!font)font=std::make_unique<Font>(L"Segoe UI",size,FontStyleRegular,UnitPixel);
        auto text=localize?ui::translate(value):value;if(p.resources){auto box=r.f();p.g.DrawString(text.c_str(),-1,font.get(),box,p.resources->format(align,true),p.resources->brush(ink));return;}SolidBrush brush(ink);StringFormat format(StringFormat::GenericTypographic());format.SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);format.SetLineAlignment(StringAlignmentCenter);format.SetFormatFlags(StringFormatFlagsNoWrap);format.SetTrimming(StringTrimmingEllipsisCharacter);auto box=r.f();p.g.DrawString(text.c_str(),-1,font.get(),box,&format,&brush);
    }
    void button(Painter&p,const std::wstring&label,Rect r,Action action,bool active=false,int index=0,Color accent=crimson){
        auto ink=buttonSurface(p,r,active,action==StartExport,accent,buttonActionTone(action,index));auto nativeInk=RGB(ink.GetR(),ink.GetG(),ink.GetB());float offset=buttonState(r).pressed?1.f:0.f;
        if(action==PianoTool&&index>=0&&index<=6){ui::drawEditorTool(p.g,{r.x,r.y+offset,r.w,r.h},index,nativeInk);addHit(action,r,index,0,label);return;}
        auto symbol=actionIcon(action,index);
        if(symbol!=ui::ButtonIcon::None&&iconOnly(action,label)){ui::drawPreviewIcon(p.g,{r.x,r.y+offset,r.w,r.h},symbol,nativeInk,r.h>=32?17:15);addHit(action,r,index,0,label);return;}
        if(ui::drawButtonSymbol(p.g,{r.x,r.y+offset,r.w,r.h},label,nativeInk)){addHit(action,r,index,0,label);return;}
        auto text=label;ui::ButtonIcon icon=symbol;bool caret=false;
        if(!text.empty()&&(text.back()==L'▾'||text.back()==L'▼')){caret=true;text.pop_back();while(!text.empty()&&text.back()==L' ')text.pop_back();}
        if(action==Save)icon=ui::ButtonIcon::Save;else if(action==Open)icon=ui::ButtonIcon::FolderOpen;else if(action==Loop)icon=ui::ButtonIcon::Repeat2;
        else if(action==Record)icon=ui::ButtonIcon::Circle;else if(action==PlaylistStretch)icon=ui::ButtonIcon::MoveHorizontal;else if(action==PianoSnap)icon=ui::ButtonIcon::Magnet;else if(action==StartExport)icon=ui::ButtonIcon::ArrowUpRight;
        else if(action==Tab){switch(index){case 0:icon=ui::ButtonIcon::ListMusic;break;case 1:icon=ui::ButtonIcon::Piano;break;case 2:icon=ui::ButtonIcon::Grid3x3;break;case 3:icon=ui::ButtonIcon::SlidersHorizontal;break;case 4:icon=ui::ButtonIcon::AudioLines;break;default:icon=ui::ButtonIcon::Waypoints;break;}}
        else if(action==PianoToolbarToggle)icon=pianoToolbarCollapsed?ui::ButtonIcon::ChevronDown:ui::ButtonIcon::ChevronUp;
        else if(action==OpenGenerator)icon=ui::ButtonIcon::Waypoints;
        else if(action==HeaderFold)icon=transportCompact?ui::ButtonIcon::ChevronDown:ui::ButtonIcon::ChevronUp;
        else if(action==StudioMenu)icon=ui::ButtonIcon::AudioLines;
        else if(action==OpenDesk)icon=ui::ButtonIcon::Settings2;
        else if(action==MixerFreeze)icon=ui::ButtonIcon::Snowflake;
        else if(action==SidechainLinkMenu||action==WorkflowTools||action==PianoToolbarMenu)icon=ui::ButtonIcon::Ellipsis;
        for(const auto&prefix:{std::wstring(L"↻ "),std::wstring(L"● "),std::wstring(L"↔ ")})if(text.rfind(prefix,0)==0)text.erase(0,prefix.size());
        if(action==Loop)text=L"Loop";
        if(action==SidechainLinkMenu||action==WorkflowTools||action==PianoToolbarMenu)text.clear();
        if(action==PianoSnap&&text.rfind(L"Snap: ",0)==0)text.erase(0,6);
        if(action==BrowserSearch&&text.rfind(L"⌕ ",0)==0)text.erase(0,2);
        float font=r.h<=22?9.f:r.h<32?11.f:13.f,pad=r.w>=100?12.f:r.w>=54?8.f:4.f;
        Rect body{r.x+pad,r.y+offset,std::max(0.f,r.w-pad*2),r.h};
        if(caret){ui::drawPreviewIcon(p.g,{r.x+r.w-23,r.y+offset,15,r.h},ui::ButtonIcon::ChevronDown,nativeInk);body.w=std::max(0.f,r.x+r.w-27-body.x);}
        if(icon!=ui::ButtonIcon::None){
            if(text.empty()){ui::drawPreviewIcon(p.g,{r.x,r.y+offset,r.w,r.h},icon,nativeInk);addHit(action,r,index,0,label);return;}
            auto localized=ui::translate(text);int key=(int)(font*10)*2;auto&face=p.fonts[key];if(!face)face=std::make_unique<Font>(L"Segoe UI",font,FontStyleRegular,UnitPixel);StringFormat format(StringFormat::GenericTypographic());RectF measured;p.g.MeasureString(localized.c_str(),-1,face.get(),PointF(0,0),&format,&measured);float group=measured.Width+22;
            if(body.w>=group){float left=body.x+(body.w-group)*.5f;ui::drawPreviewIcon(p.g,{left,body.y,15,body.h},icon,nativeInk);buttonLabel(p,localized,{left+22,body.y,measured.Width+.5f,body.h},font,ink,0,false);}
            else buttonLabel(p,text,body,font,ink);
        }else buttonLabel(p,text,body,font,ink);
        addHit(action,r,index,0,label);
    }
