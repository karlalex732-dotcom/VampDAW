#import <Cocoa/Cocoa.h>
#include <iostream>
int main(int argc,char**argv){@autoreleasepool{
    try{

        if(argc>2&&!strcmp(argv[1],"--validate-project")){auto p=loadProject(fs::u8path(argv[2]));auto plan=compile(p);std::cout<<Json{{"passed",true},{"name",p.name},{"tracks",p.tracks.size()},{"events",plan->events.size()}}.dump()<<std::endl;return 0;}
        if(argc>3&&!strcmp(argv[1],"--catalog")){[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];Json result;int status=0;try{result=describePlugin(fs::u8path(argv[2]));}catch(const std::exception&e){result={{"ok",false},{"path",argv[2]},{"error",e.what()}};status=1;}std::ofstream(fs::u8path(argv[3]))<<result.dump(2);return status;}
        if(argc>1&&!strcmp(argv[1],"--platform-smoke")){auto project=demoProject();auto plan=compile(project);auto renderer=std::make_unique<Renderer>();std::array<float,512>buffer{};renderer->render(*plan,buffer.data(),256,true);std::cout<<Json{{"passed",true},{"architecture","arm64"},{"audio_backend","Core Audio"},{"midi_backend","CoreMIDI"},{"dsp_processors",availableDspProcessors()}}.dump()<<std::endl;return 0;}
        vamp::mac::initializeApplication();
        if(argc>2&&!strcmp(argv[1],"--ui-smoke")){auto directory=fs::absolute(fs::u8path(argv[2]));fs::create_directories(directory);auto app=std::make_unique<App>();auto*view=app.get();app->root=directory;app->stateRoot=directory/"state";app->paths.data=directory;app->paths.state=app->stateRoot;app->paths.installed=false;int status=1;int*result=&status;[NSTimer scheduledTimerWithTimeInterval:3 repeats:NO block:^(NSTimer*){try{view->introDismissed=true;if(!view->spaceBackdrop||view->spaceBackdrop->GetHeight()%7!=0)throw std::runtime_error("Milky Way theme atlas is missing");
        auto font=ui::makeInterfaceFont(13);
        auto family=CTFontCopyFamilyName(font->get());
        bool correctFont=family&&CFEqual(family,CFSTR("Exo 2"));if(family)CFRelease(family);
        if(!correctFont)throw std::runtime_error("Embedded Exo 2 font is unavailable");
        view->uiTheme=0;view->applyTheme();view->project=demoProject();configureMixerSend(view->project,0,1,true);configureMixerSend(view->project,0,2,false);view->publish();for(int mode=0;mode<6;mode++){view->mode=mode;RECT bounds{};GetClientRect(view->window,&bounds);HDC dc=SWELL_CreateMemContext(nullptr,std::max(1,bounds.right),std::max(1,bounds.bottom));view->paint(dc);SWELL_DeleteGfxContext(dc);Bitmap image(view->paintW,view->paintH,view->paintW*4,PixelFormat32bppPARGB,view->paintPixels);auto file=(directory/("editor-"+std::to_string(mode)+".png")).wstring();if(image.Save(file.c_str(),nullptr,nullptr)!=Ok)throw std::runtime_error("Cannot save native editor screenshot");}

        // Open real app dialogs. The buttons retain AppKit behavior and are
        // exercised both as controls and as part of the window hierarchy.
        view->devices();
        auto deviceCombo=GetDlgItem(view->deviceWindow,101);
        RECT comboBounds{};
        if(!deviceCombo || !GetClientRect(deviceCombo,&comboBounds) || comboBounds.bottom<16 || comboBounds.bottom>64)
            throw std::runtime_error("Core Audio device selector uses oversized control bounds");
        NSButton* refresh=(NSButton*)GetDlgItem(view->deviceWindow,105);
        NSButton* reconnect=(NSButton*)GetDlgItem(view->deviceWindow,107);
        if(!refresh||!reconnect)throw std::runtime_error("Core Audio dialog controls are missing");
        auto before=SendMessageW((HWND)reconnect,BM_GETCHECK,0,0);
        [reconnect performClick:nil];
        if(SendMessageW((HWND)reconnect,BM_GETCHECK,0,0)==before)
            throw std::runtime_error("MIDI reconnect checkbox did not toggle");
        [refresh performClick:nil];

        view->openControllers();
        view->openPluginPicker();
        NSTableView* plugins=(NSTableView*)GetDlgItem(view->pluginPickerWindow,205);
        if(![plugins isKindOfClass:[NSTableView class]] || plugins.rowHeight<42)
            throw std::runtime_error("Plugin browser rows clip the text and icons");
        view->openProjectPool();
        view->openThemeEditor();

        auto screenshot=[&](HWND handle,const char* name){
            NSView* panel=(NSView*)handle;
            if(!panel||NSIsEmptyRect(panel.bounds))
                throw std::runtime_error(std::string("Empty dialog: ")+name);
            [panel displayIfNeeded];
            NSBitmapImageRep* bitmap=[panel bitmapImageRepForCachingDisplayInRect:panel.bounds];
            [panel cacheDisplayInRect:panel.bounds toBitmapImageRep:bitmap];
            NSData* png=[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
            auto path=(directory/(std::string(name)+".png")).string();
            if(![png writeToFile:[NSString stringWithUTF8String:path.c_str()] atomically:YES])
                throw std::runtime_error(std::string("Cannot save dialog screenshot: ")+name);
        };
        screenshot(view->deviceWindow,"audio-midi");
        screenshot(view->controllerWindow,"controllers");
        screenshot(view->pluginPickerWindow,"plugin-browser");
        screenshot(view->poolWindow,"project-pool");
        screenshot(view->themeWindow,"theme");
        view->mode=4;
        view->createStemPanel();
        RECT mainBounds{};
        GetClientRect(view->window,&mainBounds);
        HDC sampleDC=SWELL_CreateMemContext(nullptr,mainBounds.right,mainBounds.bottom);
        view->paint(sampleDC);
        SWELL_DeleteGfxContext(sampleDC);
        screenshot(view->stemWindow,"stems");
        auto equalizer=std::make_unique<NativeEffect>(0,48000);
        equalizer->editor(view->window);
        screenshot(equalizer->window,"effect-eq");
        equalizer.reset();

        *result=0;std::cout<<"Native Pluto editor and dialog rendering passed"<<std::endl;}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;}view->modified=false;PostQuitMessage(0);}];app->run(nullptr);app.reset();return status;}
        fs::path initial;if(argc>1&&argv[1][0]!='-')initial=fs::absolute(fs::u8path(argv[1]));auto app=std::make_unique<App>();return app->run(nullptr,initial);
    }catch(const std::exception&e){MessageBoxW(nullptr,vamp::wide(e.what()).c_str(),L"Pluto",MB_OK|MB_ICONERROR);return 1;}
}}
