    // Called on a disposable App with a live hidden window.
    void checkPiano061(){
        auto require=[](bool ok,const char*reason){if(!ok)throw std::runtime_error(reason);};
        project=emptyProject();
        mode=1;selected=0;navigationFocus=0;editorVisible=true;
        octave=48;pianoKeys=24;pianoRow=12;pianoSpan=4;pianoStart=0;
        work={10,144,883,560};piano={75,196,800,288};
        pianoExpressionVisible=true;velocity={75,531,800,110};
        scaleRoot=scaleMode=0;noteProperty=0;
        auto&notes=project.tracks[0].notes;
        notes={{0,.5,60,.75f},{1,.5,61,.65f},{2,.25,60,.55f},{3,.25,67,.45f}};
        notes[0].fine=33;notes[0].pan=.25f;notes[0].expression={{.1,0x33e0}};
        noteSelection.clear();selectedNote=-1;
        auto before=undoStack.size();
        auto keyRect=pianoKeyRect(60);
        require(pianoInput(keyRect.x+52,keyRect.y+keyRect.h*.5f,true,false),"Key row right-click handled");
        require(noteSelection==std::set<int>{0,2}&&previewPitch<0,"Right-click selects the key without audition");
        choosePianoRows(67,true);
        require(noteSelection==std::set<int>{0,2,3},"Add another key row");
        choosePianoRows(60,true);
        require(noteSelection==std::set<int>{3}&&selectedNote==3,"Remove the complete key row from selection");
        choosePianoRows(-1,false);
        require(noteSelection==std::set<int>{1}&&undoStack.size()==before,"Detect chromatic notes without changing history");
        require(pianoScalePitch(61,1)==62&&pianoScalePitch(61,-1)==60,"Direction from chromatic notes");
        for(int root=0;root<12;root++)for(int scale=0;scale<ScaleCount;scale++){
            scaleRoot=root;scaleMode=scale;
            for(int pitch=0;pitch<=127;pitch++)if(scaleContains(pitch,root,scale)){
                int raised=pianoScalePitch(pitch,1);
                if(raised>=0)require(raised>pitch&&scaleContains(raised,root,scale)&&pianoScalePitch(raised,-1)==pitch,
                                     "Scale steps are reversible for every root and mode");
            }
        }
        scaleRoot=0;scaleMode=1;
        choosePianoRows(60,false);
        pianoHarmony(2,true);
        require(notes.size()==6&&notes[4].pitch==63&&notes[5].pitch==63,"Minor scale third above");
        require(noteSelection==std::set<int>{4,5}&&notes[4].fine==33&&notes[4].pan==.25f&&
                notes[4].expression.size()==1&&notes[4].expression[0].message==0x33e0,
                "Only the new voice is selected and its expression survives");
        choosePianoRows(60,false);
        pianoHarmony(2,true);
        require(notes.size()==6&&undoStack.size()==before+1,"Duplicate voice skipped with no history entry");
        pianoHarmony(-1,false);
        require(notes[0].pitch==58&&notes[2].pitch==58&&notes[1].pitch==61&&undoStack.size()==before+2,
                "Move selected notes by one degree without reordering");
        notes[2].pitch=0;
        pianoHarmony(-1,false);
        require(notes[0].pitch==58&&notes[2].pitch==0&&undoStack.size()==before+2,"MIDI boundary is atomic");
        notes[2].pitch=58;
        before=undoStack.size();
        float left=velocity.x+2,top=velocity.y+5,bottom=top+100;
        require(pianoInput(left,bottom,true,false)&&editGesture&&drag.extra==25,"Ramp drag begins in velocity lane");
        pianoGesture(left+400,top);
        require(notes[0].velocity==.01f&&notes[2].velocity==1&&notes[1].velocity==.65f&&notes[4].velocity==.75f,
                "Ramp affects only selected notes, including at a shared onset");
        pianoGesture(left+200,top);
        require(notes[2].velocity==.55f&&undoStack.size()==before+1,"Reversing the pointer restores excluded notes");
        mouseUp();
        for(int prop:{1,2,3}){
            noteProperty=prop;
            noteSelection.clear();selectedNote=-1;
            pianoInput(left+400,top,true,false);
            pianoGesture(left,bottom);mouseUp();
            require(expressionRaw(notes[0])==expressionAt(bottom)&&expressionRaw(notes[1])==expressionAt(top+50)&&
                    expressionRaw(notes[2])==expressionAt(top)&&expressionRaw(notes[4])==expressionAt(bottom),
                    "Reverse ramp handles pan, cents, MIDI channel and stacked notes");
        }
        require(undoStack.size()==before+4,"Exactly one undo per expression gesture");
        undo(false);
        require(project.tracks[0].notes[2].channel==0&&project.tracks[0].notes[2].fine==200,"Undo last ramp only");
        auto redoCount=redoStack.size();before=undoStack.size();
        tool=0;pianoSnapping=true;pianoSnapStep=.25;
        auto r=pianoKeyRect(58);
        float anchor=piano.x+14,noteY=r.y+r.h*.5f;
        require(pianoInput(anchor,noteY,false,false)&&drag.extra==20,"Select a note for dragging");
        pianoGesture(anchor-1,noteY);mouseUp();
        require(redoCount==redoStack.size()&&before==undoStack.size()&&project.tracks[0].notes[0].beat==0,
                "Selecting a note with pointer jitter preserves history");
        undo(true);
        require(project.tracks[0].notes[2].channel==15,"Redo restores ramp");
        noteSelection={0,2};
        nudgePianoNotes(0,12);nudgePianoNotes(0,-12);
        auto&restored=project.tracks[0].notes;
        require(restored[0].pitch==58&&restored[2].pitch==58&&restored[1].pitch==61&&restored[4].pitch==63,
                "Octave up/down retains original note order and selection");
        before=undoStack.size();
        nudgePianoNotes(-.25,0);
        require(restored[2].beat==2&&undoStack.size()==before,"Group nudge at pattern start preserves timing");
        pianoInput(anchor,noteY,false,false);
        pianoGesture(anchor+50,noteY);pianoGesture(anchor+100,noteY);mouseUp();
        require(restored[0].beat==.5&&restored[2].beat==2.5&&undoStack.size()==before+1,
                "One drag moves the whole selection in one undo step");
    }
