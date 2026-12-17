    // Run in a disposable App. No audio backend or native popup required.
    void checkSequence061(){
        auto require=[](bool pass,const char*reason){if(!pass)throw std::runtime_error(reason);};
        project=emptyProject();mode=2;selected=0;navigationFocus=0;
        editorVisible=true;mixerDockVisible=false;introDismissed=true;
        width=1180;height=820;work={230,134,500,630};
        project.tracks[0].name="Test sequence";
        project.tracks[0].notes={{.5,.1,67,.5f}};
        project.tracks[0].patterns.push_back({"Other",4,{{0,.2,35,.3f}}});
        project.tracks[0].activePattern=1;
        sequencerPage=0;sequencerBars=4;sequencerZoom=1;sequencerStepStart=0;
        undoStack.clear();redoStack.clear();
        // Clicked bar, not first visible bar. Keep expressive notes and
        // earlier patterns intact when duplicating the active bar.
        sequenceBarAction(0,21,4,36,.7f);
        auto active=[&]()->std::vector<Note>&{return editNotes(channel(0));};
        require(active().size()==5&&active().front().pitch==35&&active()[1].beat==4&&active().back().beat==7,
                "Fill targets the clicked bar of the active pattern");
        require(channel(0).notes[0].pitch==67&&channel(0).clips.size()==1&&channel(0).clips[0].length==8,
                "Creating sequence material extends only the active pattern");
        sequenceBarAction(0,16,SeqCrescendo);
        require(active()[1].velocity==.25f&&active()[4].velocity==1,"Bar-wide velocity ramp");
        active()[1].channel=4;active()[1].expression.push_back({.02,0x90});
        sequenceBarAction(0,18,SeqLeft);
        require(active()[1].beat==7.75&&active()[0].beat==0,"Rotate wraps inside the clicked bar");
        sequenceBarAction(0,24,SeqRight);
        active()[1].beat+=.04;
        size_t before=undoStack.size();
        sequenceBarAction(0,16,SeqRepeat);
        require(active().size()==13&&std::abs(active()[9].beat-12.04)<1e-6&&active()[9].channel==4
                &&active()[9].expression.size()==1&&editLength(channel(0))==16,"Copy preserves microtiming and expression");
        require(undoStack.size()==before+1,"Repeat to page end is one undo operation");
        undo(false);require(active().size()==5&&editLength(channel(0))==8,"Undo restores events and pattern extent");
        sequenceBarAction(0,56,SeqClear);
        require(undoStack.size()==before&&!redoStack.empty(),"Empty edit leaves redo intact");
        undo(true);require(active().size()==13,"Redo restores all copied bars");
        sequenceBarAction(0,36,SeqClear);
        require(active().size()==9&&std::abs(active()[5].beat-12.04)<1e-6,"Only third bar cleared");
        sequenceBarAction(0,16,SeqDuplicate);
        require(active().size()==13&&std::abs(active()[9].beat-8.04)<1e-6,"Copy over the next bar");
        before=undoStack.size();sequenceStrokeSaved=false;
        strokeSteps(0,16,28,.2f,.8f);
        strokeSteps(0,28,16,.9f,.3f);
        require(undoStack.size()==before+1&&std::abs(active()[1].velocity-.3f)<1e-6&&
                std::abs(active()[2].velocity-.5f)<1e-6&&std::abs(active()[4].velocity-.9f)<1e-6&&
                active()[0].velocity==.3f,"A bidirectional velocity stroke covers skipped steps in a single undo");
        undo(false);require(active()[1].velocity==.25f,"Undo restores velocity");
        auto count=active().size();toggleSequenceStep({None,{},0,116});
        require(active().size()==count-1&&sequenceVoice(active(),16)<0,"A swung hit can be toggled without layering");
        undo(false);channel(0).frozen=true;before=undoStack.size();
        toggleSequenceStep({None,{},0,116});sequenceBarAction(0,16,SeqClear);
        require(active().size()==count&&undoStack.size()==before,"Frozen source remains unchanged");
        channel(0).frozen=false;
        drag={SequenceMap,{10,0,640,20},0,97};dragIndex=0;
        dragSequenceMap(649);require(sequencerPage==60,"Page map clamps at the last full block");
        dragSequenceMap(11);require(sequencerPage==0,"Page map reaches first bar");
        drag={};dragIndex=-1;
        auto&clip=channel(0).clips[0];clip.beat=8;clip.patternOffset=2;clip.length=32;
        engine.playing=true;
        require(sequencerPlayBeat(channel(0),0,3)<0&&sequencerPlayBeat(channel(0),0,26.5)==4.5,
                "Sequencer playhead accounts for clip start, trim offset and pattern repetition");
        engine.playing=false;
        for(int bars:{1,4,16})for(double zoom:{.5,1.,2.}){
            sequencerBars=bars;sequencerZoom=zoom;hits.clear();navBars.clear();
            Bitmap bitmap(1180,820,PixelFormat32bppPARGB);Graphics g(&bitmap);Painter p(g,fonts);
            sequencer(p);navigationChrome(p);
            auto grid=sequencerGrid();int cells=0;
            std::vector<Rect> controls;
            for(const auto&h:hits){
                auto r=h.rect;
                if(h.action==None&&h.extra>=100){
                    require(r.x>=grid.x&&r.w>0&&r.x+r.w<=grid.x+grid.w+.01f&&r.y>=grid.y&&r.y+r.h<=grid.y+grid.h,
                            "Narrow sequencer uses bounded, nonempty steps");
                    cells++;
                }
                if(r.x>=work.x&&r.x<work.x+work.w&&r.y>=work.y&&r.y<grid.y){
                    for(auto b:controls)require(b.x+b.w<=r.x||b.x>=r.x+r.w||b.y+b.h<=r.y||b.y>=r.y+r.h,
                                               "Sequencer header controls do not overlap");
                    controls.push_back(r);
                }
            }
            require(cells==int(16*bars/std::max(1.,zoom)),"Correct number of visible steps at every zoom");
            if(bars==4&&zoom==1.){
                auto map=std::find_if(hits.begin(),hits.end(),[](auto&h){return h.action==SequenceMap;});
                require(map!=hits.end(),"Sequence overview is available in narrow windows");
                Rect b=map->rect;
                before=undoStack.size();
                mouseDown(b.x+1,b.y+5);mouseMove(b.x+b.w-1,b.y+5);mouseUp();
                require(sequencerPage==60&&undoStack.size()==before,"Map drag reaches last page without modifying notes");
                sequencerPage=0;
                auto pad=std::find_if(hits.begin(),hits.end(),[](auto&h){return h.action==None&&h.extra==116;});
                require(pad!=hits.end(),"Velocity start pad visible");
                Rect s=pad->rect;
                beginStepVelocity(*pad,s.x+s.w*.5f,s.y+1);
                mouseMove(s.x+s.w*12.5f,s.y+s.h-1);mouseUp();
                require(!editGesture&&undoStack.size()==before+1&&active()[1].velocity>.99f&&active()[4].velocity<.02f,
                        "Velocity mouse-up commits exactly one interpolated edit");
                undo(false);
            }
        }
    }
