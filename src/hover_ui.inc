    bool hoverGlowEnabled=true,hoverMouseInside=false;
    struct HoverTrail {Rect rect;ui::HoverEnvelope envelope;};
    std::array<HoverTrail,4>hoverTrails{};
    int hoverContext=-1;float hoverCanvasWidth=0,hoverCanvasHeight=0;
    void configureHover(){ui::setHoverMotion(hoverGlowEnabled,animationLevel);if(!hoverGlowEnabled||!animationLevel)for(auto&t:hoverTrails)t.envelope.reset();}
    bool hoverAnimating()const{for(auto&t:hoverTrails)if(t.envelope.moving)return true;return false;}
    Rect hoverTarget()const{
        if(!hoverMouseInside||!hoverGlowEnabled||animationLevel==0||exportBusy)return {};
        if(introEnabled&&!introDismissed&&introTime&&GetTickCount64()-introTime<3800)return {};
        // Modal painters replace hits, so an obscured control cannot light up.
        for(auto i=hits.rbegin();i!=hits.rend();++i){auto r=i->rect;
            if((i->action==None&&!(mode==2&&i->extra>=100))||i->action==Select||i->action==PanelSplitter||i->action==NavScrollbar||i->action==PlaylistTrackResize||r.h>88||r.w>800)continue;
            if(r.contains(gestureX,gestureY))return r;
        }
        if(!settingsOpen&&!exportSettingsOpen&&openMenu<0&&editorVisible&&mode==1&&piano.h>0&&pianoRow>0&&gestureX>=work.x+1&&gestureX<piano.x&&gestureY>=piano.y&&gestureY<piano.y+piano.h){
            int pitch=pianoKeyboardPitch(gestureX,gestureY);auto r=pianoKeyRect(pitch);if(!pianoBlackKey(pitch)){r.x=work.x+41;r.w=22;}return r;
        }return {};
    }
    void drawHover(Painter&p){
        if(!hoverGlowEnabled||animationLevel==0){for(auto&t:hoverTrails)t.envelope.reset();return;}
        int context=mode+100*(settingsOpen?settingsTab+1:0)+1000*(openMenu+1)+10000*int(exportSettingsOpen)+20000*int(editorVisible)+100000*(generatorOpen?generatorTab+1:0)+500000*int(deskOpen);
        if(context!=hoverContext||width!=hoverCanvasWidth||height!=hoverCanvasHeight){for(auto&t:hoverTrails)t.envelope.reset();hoverContext=context;hoverCanvasWidth=width;hoverCanvasHeight=height;}
        auto target=hoverTarget();auto now=GetTickCount64();int current=-1;
        auto equal=[](Rect a,Rect b){return std::abs(a.x-b.x)<.1f&&std::abs(a.y-b.y)<.1f&&std::abs(a.w-b.w)<.1f&&std::abs(a.h-b.h)<.1f;};
        for(int i=0;i<4;i++){hoverTrails[i].envelope.advance(now);if(target.w>0&&equal(target,hoverTrails[i].rect))current=i;}
        if(target.w>0&&current<0){current=0;for(int i=1;i<4;i++)if(hoverTrails[i].envelope.value<hoverTrails[current].envelope.value)current=i;hoverTrails[current].rect=target;hoverTrails[current].envelope.reset();}
        for(int i=0;i<4;i++){auto&t=hoverTrails[i];t.envelope.aim(i==current,now);if(t.envelope.value>.001f){bool borderless=false;ui::ButtonState state;for(auto hit=hits.rbegin();hit!=hits.rend();++hit)if(equal(hit->rect,t.rect)){state.tone=buttonActionTone(hit->action,hit->index);borderless=mixerBorderlessAction(hit->action)&&mixerControl(*hit);break;}if(borderless){auto r=t.rect;float len=std::min(14.f,r.w-6);auto ink=ui::nativeColor(ui::buttonStateAccent(buttonPalette(),state));p.line(r.x+(r.w-len)/2,r.y+r.h-1,r.x+(r.w+len)/2,r.y+r.h-1,alpha(ink,(int)(170*t.envelope.value)),1.5f);}else ui::drawHoverGlow(p.g,t.rect.f(),t.envelope.value,animationLevel,ui::buttonStateAccent(buttonPalette(),state));}}
    }
