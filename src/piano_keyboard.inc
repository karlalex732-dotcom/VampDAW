    static bool pianoBlackKey(int pitch){int n=(pitch+1200)%12;return n==1||n==3||n==6||n==8||n==10;}
    Rect pianoKeyRect(int pitch)const{
        if(pitch<octave||pitch>=octave+pianoKeys||pianoRow<=0)return {};
        float y=piano.y+(octave+pianoKeys-1-pitch)*pianoRow;
        if(pianoBlackKey(pitch))return{work.x+1,y+pianoRow*.09f,38,std::max(1.f,pianoRow*.82f)};
        int above=pitch+1,below=pitch-1;while(pianoBlackKey(above))above++;while(pianoBlackKey(below))below--;
        float center=y+pianoRow*.5f,top=std::max(piano.y,center-(above-pitch)*pianoRow*.5f),bottom=std::min(piano.y+piano.h,center+(pitch-below)*pianoRow*.5f);
        return{work.x+1,top+1,62,std::max(.5f,bottom-top-1)};
    }
    int pianoKeyboardPitch(float x,float y)const{
        if(x<work.x||x>=piano.x||y<piano.y||y>=piano.y+piano.h)return -1;
        int nearestPitch=pianoPitch(y);
        for(int pitch=std::max(octave,nearestPitch-2);pitch<=std::min(octave+pianoKeys-1,nearestPitch+2);pitch++)if(pianoBlackKey(pitch)&&pianoKeyRect(pitch).contains(x,y))return pitch;
        for(int pitch=std::max(octave,nearestPitch-2);pitch<=std::min(octave+pianoKeys-1,nearestPitch+2);pitch++)if(!pianoBlackKey(pitch)){auto r=pianoKeyRect(pitch);r.y-=1;r.h+=1;if(r.contains(x,y))return pitch;}
        int closest=-1;float distance=1e9f;
        for(int pitch=std::max(octave,nearestPitch-2);pitch<=std::min(octave+pianoKeys-1,nearestPitch+2);pitch++)if(!pianoBlackKey(pitch)){auto r=pianoKeyRect(pitch);float d=std::abs(y-(r.y+r.h/2));if(d<distance){closest=pitch;distance=d;}}
        return closest;
    }
    void drawPianoKeyboard(Painter&p){
        auto saved=p.g.Save();p.g.SetClip(Rect{work.x,piano.y,65,piano.h}.f(),CombineModeIntersect);
        p.fill({work.x+1,piano.y,62,piano.h},blend(Color(255,223,227,235),crimson,.06f));
        auto down=[&](int pitch){return previewPitch==pitch||std::find(keyPitch.begin(),keyPitch.end(),pitch)!=keyPitch.end();};
        for(bool black:{false,true})for(int pitch=octave;pitch<octave+pianoKeys;pitch++){
            if(pianoBlackKey(pitch)!=black)continue;auto r=pianoKeyRect(pitch);bool root=pitch%12==0,tonic=(pitch-scaleRoot+1200)%12==0;
            Color face=black?blend(bg,Color(255,14,19,30),.65f):blend(Color(255,223,227,235),crimson,.06f);

            if(down(pitch))face=blend(face,crimson,.48f);
            p.fill(r,face,black?2.f:1.f);
            if(!black)p.line(r.x+1,r.y+r.h,r.x+r.w,r.y+r.h,lineColor,.8f);
            if(scaleHelpers&&scaleContains(pitch,scaleRoot,scaleMode))p.fill({r.x+r.w-(tonic?3.f:1.5f),r.y+1,tonic?3.f:1.5f,std::max(1.f,r.h-2)},alpha(crimson,tonic?175:75),.5f);
            if(black){p.line(r.x+3,r.y+1,r.x+r.w-3,r.y+1,barGridColor);p.line(r.x+r.w,r.y+2,r.x+r.w,r.y+r.h-1,Color(255,7,7,11));}
            if(root||pianoRow>=15){float labelHeight=std::min(r.h,14.f);if(labelHeight>=5){Rect label{r.x+4,r.y+(r.h-labelHeight)*.5f,r.w-8,labelHeight};p.text(noteName(pitch),label,pianoRow<12?8:10,black?muted:Color(255,43,36,48),root);}}
        }
        p.g.Restore(saved);
    }
