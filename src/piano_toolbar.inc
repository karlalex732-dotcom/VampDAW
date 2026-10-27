    bool pianoToolbarCollapsed=false,pianoExpressionVisible=false;
    struct PianoToolbarItem{Action action;std::wstring label;float width;bool active=false;int index=0;};
    std::vector<PianoToolbarItem>pianoToolbarOverflow;
    float pianoGridInset()const{return pianoToolbarCollapsed?26.f:52.f;}
    float pianoChromeHeight()const{return pianoGridInset()+(pianoExpressionVisible?79:54);}
    double pianoTimelineLength()const{return std::min(256.,std::max({64.,pianoSpan,selected==MasterChannel?0.:std::ceil(editLength(channel(selected))/64)*64}));}
    void paintPianoToolbar(Painter&p){
        pianoToolbarOverflow.clear();if(pianoToolbarCollapsed||selected==MasterChannel)return;auto&t=channel(selected);
        const float y=work.y,h=24,gap=3;float x=work.x,end=work.x+work.w-222;
        auto item=[&](Action a,const std::wstring&label,float w,bool active=false,int index=0){if(x+w<=end+.1f){button(p,label,{x,y,w,h},a,active,index);x+=w+gap;}else pianoToolbarOverflow.push_back({a,label,w,active,index});};
        for(int i=0;i<7;i++){button(p,L"",{x,y,23,h},PianoTool,tool==i,i);x+=25;}
        std::wstring snap=pianoSnapLabel();if(snap.rfind(L"Snap: ",0)==0)snap.erase(0,6);
        item(PianoSnap,snap+L" ▾",60,pianoSnapping);
        // Octave buttons stay inside the same strip, clear of the ruler and keys.
        item(OctDown,L"− oct",39);item(OctUp,L"+ oct",39);
        item(PianoScale,L"Scale",43,scaleHelpers);item(OpenGenerator,L"",24,false,1);
        item(PianoTools,L"Tools ▾",70);item(PianoStamp,L"Stamp",62,chordStamp>=0);item(PianoGhost,ui::language?L"Гост":L"Ghost",43,ghosts);
        item(PianoChannel,L"MIDI "+number(noteChannel+1),56);item(PianoZoomOut,L"−",23);item(PianoZoomIn,L"+",23);
        
        button(p,L"PAT "+number(t.activePattern+1)+L" ▾",{work.x+work.w-214,y,74,h},PatternMenu);button(p,L"+",{work.x+work.w-136,y,24,h},NewPattern);
    }
    void showPianoToolbarMenu(Rect anchor){
        openMenu=9;menuSelection=0;openCommands.clear();
        auto add=[&](int id,const wchar_t*text,const wchar_t*shortcut=L""){openCommands.push_back({id,text,shortcut});};
        add(120,L"Note tools…",L"Alt+Q / R / S");add(121,L"Stamp / chords…");add(122,L"Scale highlighting…");add(123,ghosts?L"✓ Ghost notes":L"Ghost notes");add(124,L"Note colour / MIDI channel…");
        add(125,L"Zoom in",L"Page Up");add(126,L"Zoom out",L"Page Down");add(128,L"Chord generator…");add(129,L"Melody / bass generator…");
        add(130,L"Octave down");add(131,L"Octave up");add(132,L"Snap to grid…");add(133,L"Note expression / Velocity");
        menuDrop={std::max(12.f,std::min(anchor.x,width-384)),anchor.y+anchor.h+4,370,12.f+openCommands.size()*32};InvalidateRect(window,nullptr,FALSE);
    }
    bool pianoToolbarCommand(int id){
        switch(id){case 120:pianoToolsMenu();break;case 121:stampMenu();break;case 122:scaleMenu();break;case 123:ghosts=!ghosts;saveSettings();break;case 124:action({PianoChannel,{}});break;case 125:pianoSpan=std::max(1.,pianoSpan*.5);break;case 126:pianoSpan=std::min(256.,pianoSpan*2);break;case 127:pianoOctavesMenu();break;case 128:openGenerator(1);break;case 129:openGenerator(2);break;case 130:octave=std::max(0,octave-12);break;case 131:octave=std::min(128-pianoKeys,octave+12);break;case 132:snapMenu();break;case 133:pianoExpressionVisible=!pianoExpressionVisible;saveSettings();break;default:return false;}InvalidateRect(window,nullptr,FALSE);return true;
    }
    void pianoHorizontalNav(Painter&p){
        float y=piano.y+piano.h+3;button(p,L"Params",{work.x,y,58,20},PianoExpressionToggle,pianoExpressionVisible);button(p,L"‹",{piano.x,y,22,20},PianoTimeStep,false,-1);
        scalar(p,{piano.x+piano.w-123,y-8,97,30},0,(std::max(4.f,pianoKeyHeight>0?pianoKeyHeight:pianoRow)-4)/32,L"Key size");navBar(p,{piano.x+26,y,piano.w-178,20},2,pianoStart,pianoTimelineLength(),pianoSpan);
        button(p,L"›",{piano.x+piano.w-22,y,22,20},PianoTimeStep,false,1);
        if(piano.w>160){auto&rail=navBars.back();float thumb=std::min(rail.rail.w,std::max(24.f,rail.rail.w*(float)(rail.page/rail.total))),offset=rail.total>rail.page?(rail.rail.w-thumb)*(float)(rail.value/(rail.total-rail.page)):0;float cx=rail.rail.x+offset+thumb/2;for(int n=-1;n<=1;n++)p.line(cx+n*3,y+6,cx+n*3,y+14,alpha(textColor,125));}
    }
