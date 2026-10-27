#include "automation_tools.hpp"
#include "playlist_layout.hpp"
inline void workstation050Tests(){
    std::vector<Point>drawn{{.11f,.1f},{.18f,.8f},{.49f,.4f},{.81f,.9f}};
    check(quantizeAutomation(drawn,.25,0,16).size()==drawn.size(),"zero-strength automation keeps all points");
    auto full=quantizeAutomation(drawn,.25,1,16);for(auto&p:full)check(std::abs(p.beat/.25-std::round(p.beat/.25))<1e-8,"freehand automation on grid");
    auto half=quantizeAutomation({{.11,.5f}},.25,.5,16);check(std::abs(half[0].beat-.055)<1e-8,"automation quantize strength interpolation");
    auto collisions=quantizeAutomation({{.23,.2f},{.26,.8f}},.25,1,16);check(collisions.size()==1&&collisions[0].value==.8f,"quantized point collision is deterministic");
    auto invalid=quantizeAutomation(drawn,0,1,16);check(invalid.size()==drawn.size(),"invalid automation grid safe");
    TempoMap ramp(120,{{0,60,true},{8,180,false},{12,90,false}});check(std::abs(ramp.bpmAt(4)-120)<1e-9,"continuous tempo automation midpoint");for(double beat=0;beat<24;beat+=.013)check(std::abs(ramp.beat(ramp.seconds(beat))-beat)<1e-9,"ramp tempo clock inverse");
    check(std::abs(ramp.seconds(8)-4*std::log(3.))<1e-9,"tempo ramp integral");
    TempoMap old(120,{{0,60},{8,180}});check(old.bpmAt(4)==60&&old.seconds(8)==8,"old stepped tempo remains exact");
    Project p;p.tracks.resize(2);p.bars=8;p.tempoMap={{0,80,true},{16,160,false}};p.rangeEnabled=false;p.loopStart=4;p.loopEnd=8;auto&t=p.tracks[0];t.bus=true;t.fxCollapsed=true;t.channelMode=1;t.automationRead=false;t.channelEqEnabled=true;NativeEffect eq(0,96000);eq.set(1,.8);t.channelEqState=eq.state();
    for(int i=0;i<48;i++){t.pluginPaths.push_back(i==17?"":"test-"+std::to_string(i)+".vst3");t.pluginStates.push_back(i==17?Json():Json{{"slot",i}});}auto round=projectFromJson(projectJson(p,L"work/new.vamp"),L"work/new.vamp");check(round.tracks[0].pluginPaths.size()==48&&round.tracks[0].pluginPaths[17].empty()&&round.tracks[0].pluginStates[18]["slot"]==18,"dynamic sparse inserts persist without reindexing");check(round.tempoMap[0].ramp&&!round.rangeEnabled&&round.tracks[0].bus&&!round.tracks[0].automationRead,"new track/range/tempo metadata roundtrip");
    auto plan=compile(p,{},nullptr,96000);check(plan->tracks[0].channelEq&&plan->tracks[0].channelEq->rate==96000,"channel EQ created at actual engine rate");check(plan->loopStart==0&&plan->loopEnd==32,"disabled range uses full song");check(!plan->tracks[0].volumeAutomation,"channel automation read off gates envelope");
    Json legacy=projectJson(Project{},L"work/legacy.vamp");legacy["version"]=8;legacy["tempoMap"]={{0,100},{8,120}};auto migrated=projectFromJson(legacy,L"work/legacy.vamp");check(!migrated.tempoMap[0].ramp&&migrated.rangeEnabled,"legacy tempo format migrated");
    PlaylistLayout layout;layout.reset({64,100,80,90},120);double offset=.375;check(std::abs(layout.y(1,offset)-40)<1e-6,"fractional playlist scroll");check(std::abs(layout.row(40,offset)-1)<1e-6,"fractional playlist hit matches paint");check(layout.y(layout.count(),layout.maxOffset())==layout.viewport,"scroll end has no empty tail");
    auto warpSource=std::make_shared<Sample>();warpSource->left.resize(32);warpSource->right.resize(32);Clip wc;wc.warp=true;wc.length=4;check(warpSignature(*warpSource,wc,TempoMap(120,{{0,120,true},{8,180}}))!=warpSignature(*warpSource,wc,TempoMap(120,{{0,120,true},{8,240}})),"ramp slope invalidates audio Warp cache");
    check(!TempoMap(120,{{0,120,true},{8,180}}).sameTiming(TempoMap(120,{{0,120},{8,180}})),"ramp changes require transport relocalisation");
    Json report={{"passed",true},{"sparse_slots",48},{"tempo_clock_round_trips",1847},{"legacy_version",8},{"quantize_strength",true},{"continuous_scroll",true}};fs::create_directories(L"work/test-results");std::ofstream(L"work/test-results/workstation-050-core.json")<<report.dump(2);
}
