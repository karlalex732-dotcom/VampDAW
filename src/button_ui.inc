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
        p.text(localize?ui::actionCaption(ui::translate(value)):value,r,size,ink,false,align,false);
    }
    void button(Painter&p,const std::wstring&label,Rect r,Action action,bool active=false,int index=0,Color accent=crimson){
        auto state=buttonState(r,active,action==StartExport);
        float offset=state.pressed?1.f:0.f;
        if(action==Play||action==Stop||(action==Record&&r.h>=28)){
            const float cx=r.x+r.w*.5f,cy=r.y+r.h*.5f,rad=std::min(r.w,r.h)*.5f-1;
            Color tone=action==Record?rgbColor(0xff7c39):action==Play?crimson:rgbColor(0xe8dac0);
            Color base=blend(panel,tone,active?.94f:action==Play?.78f:action==Record?.51f:.24f);
            p.fill({r.x+1,r.y,r.w-2,r.h},blend(bg,rgbColor(0x000000),.67f),5);
            Rect cap{r.x+3,r.y+2+offset,r.w-6,r.h-5-offset};
            GraphicsPath capShape;ui::buttonPath(capShape,cap.f(),4.f);
            LinearGradientBrush key(PointF(0,cap.y-1),PointF(0,cap.y+cap.h+1),
                blend(base,textColor,.16f+state.hover*.14f),blend(base,bg,state.pressed?.58f:.21f));
            p.g.FillPath(&key,&capShape);
            Pen bevel(blend(base,tone,.72f),1.1f);p.g.DrawPath(&bevel,&capShape);
            p.line(cap.x+4,cap.y+1,cap.x+cap.w-4,cap.y+1,alpha(textColor,135));
            p.line(cap.x+4,cap.y+cap.h-1,cap.x+cap.w-4,cap.y+cap.h-1,alpha(tone,128));
            Color symbol=action==Play||active?rgbColor(0x082127):tone;
            if(action==Record)p.circle(cx,cy+offset,rad*.44f,symbol);
            else ui::drawPreviewIcon(p.g,{r.x+(action==Play&&!active?1.f:0.f),r.y+offset,r.w,r.h},actionIcon(action,index),RGB(symbol.GetR(),symbol.GetG(),symbol.GetB()),action==Play?20.f:17.f);
            addHit(action,r,index,0,label);return;
        }
        // Only compact tools collapse to a glyph. Full-width form actions retain their verbs.
        const bool verb=(r.w>=86&&action==DeskCommand&&index>=1100&&index<1110)||
            (r.w>=126&&(action==Devices||action==PlaylistCustomize||action==ReplayIntro||
             action==DiscoverPluginFolders||action==AddSoundFolder||action==AddPluginFolder));
        const bool iconAlone=!verb&&iconOnly(action,label);
        if(!active&&r.w>=64&&r.h>=23&&!iconAlone&&action!=PatternPlayback&&action!=StartExport){
            p.fill(r,alpha(blend(raised,textColor,.025f),182),std::min(8.f,r.h*.25f));
        }
        auto ink=buttonSurface(p,r,active,action==StartExport,accent,buttonActionTone(action,index));
        if(!active&&action!=StartExport&&iconAlone){
            ink=action==Record||action==ArmAudio?rgbColor(0xff89aa):action==OpenDesk?crimson:blend(textColor,muted,.56f*(1-state.hover));
        }
        auto nativeInk=RGB(ink.GetR(),ink.GetG(),ink.GetB());
        if(action==PianoTool&&index>=0&&index<=6){ui::drawEditorTool(p.g,{r.x,r.y+offset,r.w,r.h},index,nativeInk);addHit(action,r,index,0,label);return;}
        auto symbol=actionIcon(action,index);
        if(symbol!=ui::ButtonIcon::None&&iconAlone){ui::drawPreviewIcon(p.g,{r.x,r.y+offset,r.w,r.h},symbol,nativeInk,r.h>=29?21:r.h>=24?18:15);addHit(action,r,index,0,label);return;}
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
        else if(action==SidechainLinkMenu||action==WorkflowTools||action==PianoToolbarMenu)icon=ui::ButtonIcon::Settings2;
        for(const auto&prefix:{std::wstring(L"↻ "),std::wstring(L"● "),std::wstring(L"↔ ")})if(text.rfind(prefix,0)==0)text.erase(0,prefix.size());
        if(action==Loop)text=L"Loop";

        if(action==SidechainLinkMenu||action==WorkflowTools||action==PianoToolbarMenu)text.clear();
        if(action==PianoSnap&&text.rfind(L"Snap: ",0)==0)text.erase(0,6);
        if(action==BrowserSearch&&text.rfind(L"⌕ ",0)==0)text.erase(0,2);
        const float font=r.h<=22?11.f:r.h<29?12.f:13.f;
        const float pad=r.w>=120?9.f:r.w>=86?6.f:3.f;
        const bool literal=(action==BrowserRoots&&!browserPath.filename().empty()&&browserPath!=root/L"User Sounds")||
            (action==BrowserSearch&&!browserSearch.empty())||
            (action==InstrumentSlot&&index!=MasterChannel&&pluginExists(index,0)&&
             text==pluto::wide(plugins[index][0]->info.name))||
            (action==AutoTarget&&!tempoAutomation&&channel(selected).automationTarget==2)||
            (action==AutoLaneSelect&&index>=0&&index<(int)channel(selected).automationLanes.size()&&channel(selected).automationLanes[index].target==2)||
            (action==ThemeChoice&&index==7);
        auto caption=literal?text:ui::actionCaption(ui::translate(text));
        if(action==Route&&index!=MasterChannel&&channel(index).output!=MasterChannel)
            caption=d(L"Output",L"Выход")+L"  ·  "+pluto::wide(channel(channel(index).output).name);
        constexpr float gap=5,iconSize=15,caretSize=11;
        const float available=std::max(0.f,r.w-2*pad);
        const float measured=p.labelWidth(caption,font);
        float prefix=icon!=ui::ButtonIcon::None?iconSize+gap:0;
        const float suffix=caret?caretSize+gap:0;
        if(!caption.empty()&&prefix>0&&measured+prefix+suffix>available)prefix=0;
        const float captionWidth=std::min(measured+2,std::max(0.f,available-prefix-suffix));
        if(caption.empty()&&icon!=ui::ButtonIcon::None)
            ui::drawPreviewIcon(p.g,{r.x,r.y+offset,r.w,r.h},icon,nativeInk);
        else{
            float x=r.x+(r.w-prefix-suffix-captionWidth)*.5f;
            if(prefix>0){
                ui::drawPreviewIcon(p.g,{x,r.y+offset,iconSize,r.h},icon,nativeInk,iconSize);
                x+=prefix;
            }
            buttonLabel(p,caption,{x,r.y+offset,captionWidth,r.h},font,ink,1,false);
            if(caret)ui::drawPreviewIcon(p.g,{x+captionWidth+gap,r.y+offset,caretSize,r.h},ui::ButtonIcon::ChevronDown,nativeInk,caretSize);
        }
        addHit(action,r,index,0,label);
    }
