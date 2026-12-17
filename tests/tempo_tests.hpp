static void tempoTests(){
    for(double bpm:{10.,29.5,138.375,300.5,522.,999.}){Project p;p.tracks.resize(1);p.loop=false;p.bars=1;p.bpm=bpm;p.tracks[0].notes={{0,1,60,.8f}};p.tracks[0].clips={{0,4}};auto restored=projectFromJson(projectJson(p,L"work/test-results/tempo.pluto"),L"work/test-results/tempo.pluto");check(restored.bpm==bpm,"expanded tempo survives project persistence without clamping");auto plan=compile(restored);check(plan->bpm==bpm,"audio plan keeps the imported tempo");auto player=std::make_unique<Renderer>();std::array<float,1024>audio{};double energy=0;for(int block=0;block<8;block++){player->render(*plan,audio.data(),512,true);for(float sample:audio){check(std::isfinite(sample),"expanded tempo renders finite audio");energy+=sample*sample;}}check(energy>.01,"expanded tempo plays note audio");writeMidi(restored,L"work/test-results/tempo-roundtrip.mid");auto midi=readMidi(L"work/test-results/tempo-roundtrip.mid");check(std::abs(midi.bpm-bpm)<.01,"expanded tempo survives MIDI microsecond rounding");}
    {
        std::vector<Point> points={{0,0},{16384,1}};
        for(double step:{10./60./48000.,1e-20})for(double loop:{0.,16384.}){
            std::vector<std::pair<int,float>> values;
            visitAutomationBlock(points,0,step,128,loop,[&](int offset,float value){values.push_back({offset,value});});
            check(values.size()==2&&values[0].first==0&&values[1].first==127&&std::isfinite(values[1].second),"distant automation points and loop boundaries do not overflow sample offsets");
        }
    }
    {
        std::vector<Point> points={{0,0},{.125,.1f},{.375,.5f},{.625,.9f},{1,1}};
        std::vector<std::pair<int,float>> values;
        visitAutomationBlock(points,0,.25,4,0,[&](int offset,float value){values.push_back({offset,value});});
        check(values.size()==4&&values[0].first==0&&values[1].first==1&&values[1].second==.1f&&values[2].first==2&&values[2].second==.5f&&values[3].first==3&&std::abs(values[3].second-automationAt(points,.75))<1e-6,"automation rounds half-sample points and interpolates the last sample");
    }
    {
        std::vector<Point> points={{0,0},{.5,1}};
        std::vector<std::pair<int,float>> values;
        visitAutomationBlock(points,.75,.25,4,1,[&](int offset,float value){values.push_back({offset,value});});
        check(values.size()==3&&values[0].first==0&&values[0].second==1&&values[1].first==1&&values[1].second==0&&values[2].first==3&&values[2].second==1,"automation wraps at the correct sample inside a block");
    }
    std::ofstream(L"work/test-results/tempo.json")<<Json({{"passed",true},{"min_bpm",MinTempo},{"max_bpm",MaxTempo},{"tempos_tested",6},{"persistence_render_midi",true}}).dump(2);
}
