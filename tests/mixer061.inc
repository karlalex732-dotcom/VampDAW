    // Called by the headless Pluto UI checks after graphics startup.
    void checkMixer061(){
        auto check=[](bool pass,const char*reason){
            if(!pass)throw std::runtime_error(reason);
        };
        auto fixture=std::make_unique<App>();
        auto&m=*fixture;
        m.window=window; // Invalidate only the existing hidden test window.
        m.mode=3;
        m.project.tracks.resize(24);
        m.selected=1;
        m.mixerSelection={1,3,7};
        m.channel(1).volume=1.25f;
        m.channel(3).volume=.625f;
        m.channel(7).volume=0.f;
        float untouched=m.channel(2).volume;
        check(m.mixerBatch(MixerBatch::Up3)&&m.undoStack.size()==1,"One undo point for an entire group");
        check(m.channel(1).volume==1.5f&&m.channel(3).volume==.75f&&m.channel(7).volume==0.f,
              "Gain trim respects the ceiling without changing balances");
        check(!m.mixerBatch(MixerBatch::Up3)&&m.undoStack.size()==1,"No undo point at the ceiling");
        check(m.mixerBatch(MixerBatch::Down3)&&std::abs(m.channel(1).volume-1.5f*std::pow(10.f,-.15f))<.00001f,
              "Lower selected channels by 3 dB");
        check(m.channel(2).volume==untouched,"Unselected faders remain unchanged");
        check(m.mixerBatch(MixerBatch::SpreadHalf)&&m.channel(1).pan==-.5f&&m.channel(3).pan==0&&m.channel(7).pan==.5f,
              "Even panning uses selection order despite non-contiguous track numbers");
        check(m.mixerBatch(MixerBatch::SpreadWide)&&m.mixerBatch(MixerBatch::Mirror)&&
              m.channel(1).pan==1&&m.channel(7).pan==-1&&m.undoStack.back().tracks[1].pan==-1,
              "Mirror stores the previous stereo positions");
        m.mixerSelection={1};
        check(!m.mixerBatch(MixerBatch::SpreadHalf),"Single-channel spread is disabled");
        check(mixerMeterPosition(-96)==0&&mixerMeterPosition(6)==1&&
              mixerMeterPosition(-24)<mixerMeterPosition(-6)&&mixerMeterPosition(-6)<mixerMeterPosition(0),
              "dBFS ticks are ordered and bounded");
        check(mixerReadout(1.f)==L"0.0"&&mixerReadout(0.f)==L"−∞","Fader unity and silence labels");
        m.engine.peaksL[3]=0.f;
        m.engine.peaksR[3]=1.01f;
        m.smoothMixerMeter(3);
        check(m.meterDisplay[3][0]==-96.f&&m.meterDisplay[3][1]>0.f,"Stereo sides start at the actual levels");
        m.mixerPeakHold[23]=1.f;
        m.mixerPeakHold[MasterChannel]=1.2f;
        check(m.selectClippedChannels()&&m.selected==3&&m.mixerSelection==std::set<int>{3,23},
              "Clipping selection includes hidden channels without grouping in Master");
        m.mixerPeakHold.fill(0.f);
        check(!m.selectClippedChannels()&&m.selected==3,"Reset clears clipping without changing selection");
        m.mixerPeakHold[MasterChannel]=1.1f;
        check(m.selectClippedChannels()&&m.selected==MasterChannel,"Master-only clipping can be selected");
        m.work={18,134,626,622};
        m.height=790;
        m.mode=0;
        m.mixerDockVisible=m.editorVisible=true;
        m.mixerDockHeight=90;
        m.mixerPageTracks=8;
        check(m.mixerWheel(72,m.mixerDockTop()+18,-WHEEL_DELTA)&&m.mixerDockScroll>0&&
              !m.mixerWheel(72,m.mixerDockTop()-10,-WHEEL_DELTA),"Wheel stays in the mixer dock");
        m.window=nullptr;
    }
