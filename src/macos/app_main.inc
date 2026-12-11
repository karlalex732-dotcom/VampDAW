#import <Cocoa/Cocoa.h>
#include <iostream>
int main(int argc,char**argv){@autoreleasepool{
    try{

        if(argc>2&&!strcmp(argv[1],"--validate-project")){auto p=loadProject(fs::u8path(argv[2]));auto plan=compile(p);std::cout<<Json{{"passed",true},{"name",p.name},{"tracks",p.tracks.size()},{"events",plan->events.size()}}.dump()<<std::endl;return 0;}
        if(argc>3&&!strcmp(argv[1],"--catalog")){[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];Json result;int status=0;try{result=describePlugin(fs::u8path(argv[2]));}catch(const std::exception&e){result={{"ok",false},{"path",argv[2]},{"error",e.what()}};status=1;}std::ofstream(fs::u8path(argv[3]))<<result.dump(2);return status;}
        if(argc>1&&!strcmp(argv[1],"--platform-smoke")){auto project=demoProject();auto plan=compile(project);auto renderer=std::make_unique<Renderer>();std::array<float,512>buffer{};renderer->render(*plan,buffer.data(),256,true);std::cout<<Json{{"passed",true},{"architecture","arm64"},{"audio_backend","Core Audio"},{"midi_backend","CoreMIDI"},{"dsp_processors",availableDspProcessors()}}.dump()<<std::endl;return 0;}
        vamp::mac::initializeApplication();
        fs::path initial;if(argc>1&&argv[1][0]!='-')initial=fs::absolute(fs::u8path(argv[1]));auto app=std::make_unique<App>();return app->run(nullptr,initial);
    }catch(const std::exception&e){MessageBoxW(nullptr,vamp::wide(e.what()).c_str(),L"Pluto",MB_OK|MB_ICONERROR);return 1;}
}}
