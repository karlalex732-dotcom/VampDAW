    // Run with an isolated test project and a hidden HWND, no audio endpoint.
    void checkAutomation061(){
        auto require=[](bool pass,const char*reason){if(!pass)throw std::runtime_error(reason);};
        project=emptyProject();project.bars=16;mode=7;selected=0;navigationFocus=0;
        editorVisible=true;automationVisible=true;automationStart=4;automationSpan=12;
        automationPlot={200,200,720,240};tempoAutomation=false;automationGrid=.25;automationTool=0;
        project.meterMap={{0,7,8},{7,3,4},{16,5,4}};
        project.loopStart=5.125;project.loopEnd=13.625;project.rangeEnabled=true;
        const double a=project.loopStart,b=project.loopEnd;
        const std::vector<pluto::Point> input={{0,.2f},{2.5,.9f},{6.625,.3f},{7.25,.78f},{10.4,.15f},{14,.58f},{24,.61f}};
        channel(0).automationEnabled=true;
        for(auto shape:{EnvelopeShape::Linear,EnvelopeShape::Ease,EnvelopeShape::Dip,EnvelopeShape::Swell,
                        EnvelopeShape::Pump,EnvelopeShape::Smooth,EnvelopeShape::Invert,EnvelopeShape::Reverse}){
            channel(0).automation=input;
            const size_t n=undoStack.size();
            applyAutomationShape(shape);
            auto result=channel(0).automation;
            require(undoStack.size()==n+1&&!sameEnvelope(result,input),"One undo per shape");
            for(size_t i=0;i<result.size();++i)
                require(result[i].value>=0&&result[i].value<=1&&(!i||result[i].beat>result[i-1].beat),"Shape ordered and normalized");
            for(double beat:{0.,1.5,2.5,4.,a-.001,a,b,b+.001,13.89,14.,19.,23.}){
                require(std::abs(automationAt(result,beat)-automationAt(input,beat))<1e-6,"Shape preserves automation outside loop");
            }
            if(shape==EnvelopeShape::Reverse)
                require(std::abs(automationAt(result,a+b-7.25)-.78)<1e-6,"Reverse uses musical time rather than point order");
            if(shape==EnvelopeShape::Smooth){
                const double res=.5*(.78+.3+(.15-.3)*(.625/3.775));
                require(std::abs(automationAt(result,7.25)-res)<1e-6,"Smoothing respects irregularly spaced nodes");
            }
            undo(false);
            require(sameEnvelope(channel(0).automation,input),"Shape undo");
            undo(true);
            require(sameEnvelope(channel(0).automation,result),"Shape redo");
        }
        project.rangeEnabled=false;auto bounds=automationBounds();
        require(bounds.first==4&&bounds.second==16,"Inactive range falls back to viewport");
        mode=0;viewStart=7;visibleBars=2;bounds=automationBounds();
        require(bounds.first==7&&bounds.second==15,"Inline shape uses playlist viewport");

        mode=7;channel(0).automation=input;automationPoint=-1;
        auto initial=undoStack.size();
        const float x=automationPlot.x+(6.625-automationStart)*automationPlot.w/automationSpan;
        const float y=automationValueY(automationPlot,.3f);
        automationInput(x+1,y+1,false);automationDrawPoint(x+1.15f,y);mouseUp();
        require(automationPoint==2&&undoStack.size()==initial&&sameEnvelope(channel(0).automation,input),
                "Selecting a point keeps its off-grid timing and history");
        automationInput(x,y,false);automationDrawPoint(x,y-20);automationDrawPoint(x,y-40);mouseUp();
        require(undoStack.size()==initial+1&&channel(0).automation[2].beat==6.625&&channel(0).automation[2].value>.3f,
                "Vertical drag leaves off-grid timing alone and records one edit");
        undo(false);
        require(sameEnvelope(channel(0).automation,input),"Gesture undo");
        automationInput(automationPlot.x+31,y,true);mouseUp();
        require(undoStack.size()==initial&&!redoStack.empty(),"Erasing empty space preserves redo");
        project.bpm=117.123456789;project.rangeEnabled=true;
        project.tempoMap={{0,117.123456789,false},{3,104.678912345,true},{7,124,false},{9,132.25,true},{20,154.73456789,false}};
        uiClockDirty=true;tempoAutomation=true;tempoViewMin=60;tempoViewMax=210;
        const auto clock=songClock(project);
        applyAutomationShape(EnvelopeShape::Dip);
        auto after=songClock(project);
        for(double beat:{0.,.5,2.999,3.,4.75,a-.001,a,b,b+.001,15.,18.,20.,23.})
            require(std::abs(after.bpmAt(beat)-clock.bpmAt(beat))<1e-7,"Tempo shape preserves steps, ramps and precision outside range");
        require(!after.rampAt(1)&&after.rampAt(16)&&!after.rampAt(25),"Imported step and ramp modes preserved");
        undo(false);
        require(clock.sameTiming(songClock(project)),"Tempo shape undo restores all mixed step/ramp timing");
        std::swap(project.tempoMap.front(),project.tempoMap.back());uiClockDirty=true;
        auto sorted=editorEnvelope();
        require(sorted.size()==5&&sorted[0].beat==0&&sorted[1].beat==3&&project.tempoMap.front().beat==20,
                "Unordered tempo import is plotted without mutating the source or adding a duplicate zero");
        applyAutomationShape(EnvelopeShape::Swell);
        require(std::abs(songClock(project).bpmAt(18)-clock.bpmAt(18))<1e-7,"Unordered tempo edit preserves outside timing");
        undo(false);
        channel(0).frozen=true;
        initial=undoStack.size();
        applyAutomationShape(EnvelopeShape::Linear);
        require(initial==undoStack.size()&&clock.sameTiming(songClock(project)),"Frozen tempo guard");
        channel(0).frozen=false;
        tempoAutomation=false;
        // Narrow, ordinary and expanded widths across both languages.
        int originalLanguage=ui::language;
        Bitmap image(1500,900,PixelFormat32bppPARGB);Graphics graphics(&image);Painter painter(graphics,fonts);
        for(int language:{0,1})for(float w:{626.f,760.f,1190.f})for(bool compact:{false,true}){
            ui::language=language;hits.clear();automationToolbar(painter,40,44,w-(compact?190:0),compact);
            int shapes=0,strength=0;
            for(size_t i=0;i<hits.size();i++){
                auto r=hits[i].rect;
                if(hits[i].action==AutoShapes)++shapes;
                if(hits[i].action==ScalarSlider)++strength;
                require(r.x>=40&&r.x+r.w<=40+w-(compact?190:0),"Automation controls fit toolbar");
                for(size_t j=0;j<i;j++){
                    auto q=hits[j].rect;
                    require(r.x>=q.x+q.w||q.x>=r.x+r.w||r.y>=q.y+q.h||q.y>=r.y+r.h,"Automation controls have separate targets");
                }
            }
            require(shapes==1&&strength==1,"Shape menu and quantize strength accessible");
        }
        ui::language=originalLanguage;
        // A 0.25-beat loop at the project limit would otherwise visit 6.55
        // billion notes per frame. Exercise the real preview at both scales.
        auto&track=channel(0);
        track.sample.reset();track.patternLength=.25;
        track.clips={Clip{0,16384}};track.clips.front().patternOffset=.125;
        track.notes.assign(100000,Note{.125,.03125,44});
        track.notes[0]=Note{.21875,.0625,87};
        track.notes[1]=Note{0,.25,123};track.notes[1].muted=true;
        project.bars=4096;changed();
        automationReference(painter,automationPlot,0,16384);
        const auto&preview=automationPreviews.at(0);
        require(!preview.cycle.empty()&&preview.pitches.low==44&&preview.pitches.high==87,"Dense preview excludes muted notes");
        require(preview.column(0,.01).high<0&&preview.column(.25,.26).low==87,"Only repeated cycles include carried tails");
        require(preview.column(.125,.14).low==44&&preview.column(.16,.18).high<0,"Offset preserves gaps between notes");
        auto distant=preview.column(16000.125,16000.14),full=preview.column(16000.125,16384);
        require(distant.high==44&&full.low==44&&full.high==87,"Distant cycles retain phase and multi-cycle extrema");
        auto*cached=preview.cycle.data();
        automationReference(painter,automationPlot,16000,1);
        require(automationPreviews.at(0).cycle.data()==cached,"Zoom and scroll reuse MIDI preview index");
        track.notes.front().muted=true;changed();
        automationReference(painter,automationPlot,0,16384);
        require(automationPreviews.at(0).pitches.high==44,"MIDI edits invalidate cached pitches");
        track.notes.resize(4);changed();
        automationReference(painter,automationPlot,16000,1);
        require(automationPreviews.at(0).cycle.empty(),"Sparse zoomed notes use exact drawing");
    }
