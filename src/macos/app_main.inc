#import <Cocoa/Cocoa.h>
#include <iostream>

static void capturePlutoWindow(HWND handle,const fs::path& file){
    NSView* panel=(NSView*)handle;
    if(!panel||panel.hiddenOrHasHiddenAncestor||!panel.window.visible||NSIsEmptyRect(panel.bounds))
        throw std::runtime_error("Window is hidden or empty: "+file.string());
    [panel setNeedsDisplay:YES];
    [panel displayIfNeeded];
    NSBitmapImageRep* bitmap=[panel bitmapImageRepForCachingDisplayInRect:panel.bounds];
    if(!bitmap)throw std::runtime_error("Cannot capture "+file.string());
    [panel cacheDisplayInRect:panel.bounds toBitmapImageRep:bitmap];
    NSData* png=[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    if(![png writeToFile:[NSString stringWithUTF8String:file.string().c_str()] atomically:YES])
        throw std::runtime_error("Cannot save "+file.string());
}

int main(int argc,char**argv){@autoreleasepool{
    try{

        if(argc==3&&!strcmp(argv[1],"--pluto-worker")){[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];return runBridge(fs::u8path(argv[2]));}
        if(argc>2&&!strcmp(argv[1],"--validate-project")){auto p=loadProject(fs::u8path(argv[2]));auto plan=compile(p);std::cout<<Json{{"passed",true},{"name",p.name},{"tracks",p.tracks.size()},{"events",plan->events.size()}}.dump()<<std::endl;return 0;}
        if(argc>3&&!strcmp(argv[1],"--catalog")){[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];Json result;int status=0;try{result=describePlugin(fs::u8path(argv[2]));}catch(const std::exception&e){result={{"ok",false},{"path",argv[2]},{"error",e.what()}};status=1;}std::ofstream(fs::u8path(argv[3]))<<result.dump(2);return status;}
        if(argc>1&&!strcmp(argv[1],"--platform-smoke")){auto project=demoProject();auto plan=compile(project);auto renderer=std::make_unique<Renderer>();std::array<float,512>buffer{};renderer->render(*plan,buffer.data(),256,true);std::cout<<Json{{"passed",true},{"architecture","arm64"},{"audio_backend","Core Audio"},{"midi_backend","CoreMIDI"},{"dsp_processors",availableDspProcessors()}}.dump()<<std::endl;return 0;}
        pluto::mac::initializeApplication();
        if(argc>2&&!strcmp(argv[1],"--ui-smoke")){auto directory=fs::absolute(fs::u8path(argv[2]));fs::create_directories(directory);auto app=std::make_unique<App>();auto*view=app.get();app->root=directory;app->stateRoot=directory/"state";app->paths.data=directory;app->paths.state=app->stateRoot;app->paths.installed=false;int status=1;int*result=&status;[NSTimer scheduledTimerWithTimeInterval:3 repeats:NO block:^(NSTimer*){try{
        if(!view->paintCalls){
            NSView* panel=(NSView*)view->window;
            NSLog(@"Pluto startup view: hidden=%d visible=%d bounds=%@", panel.hiddenOrHasHiddenAncestor, panel.window.visible, NSStringFromRect(panel.bounds));
            throw std::runtime_error("AppKit did not paint the startup window");
        }
        view->introDismissed=true;
        auto screenshot=[&](HWND window,const std::string& name){capturePlutoWindow(window,directory/(name+".png"));};
        screenshot(view->window,"startup");
        const auto verifyMenu=[&](int language){
            NSMenu* menu=NSApp.mainMenu;
            if(menu.numberOfItems!=App::topMenuCount+1||!NSApp.helpMenu)
                throw std::runtime_error("Missing native menu groups");
            for(size_t group=0;group<App::topMenuCount;group++){
                NSMenu* submenu=[menu itemAtIndex:group+1].submenu;
                auto commands=view->commandsFor(int(group));
                for(const auto& command:commands){
                    auto expected=ui::actionCaption(ui::translate(command.text));
                    auto* item=[submenu itemWithTag:command.id];
                    if(!item||!item.target||pluto::wide(item.title.UTF8String)!=expected)
                        throw std::runtime_error("Native menu differs from Pluto commands");
                }
            }
            NSString* session=[menu itemAtIndex:1].title;
            if(![session isEqualToString:(language?@"Сессия":@"Session")])
                throw std::runtime_error("Native menu language was not updated");
        };
        int language=ui::language;
        verifyMenu(language);
        view->workstationAction({LanguageChoice,{},1-language});
        verifyMenu(1-language);
        view->workstationAction({LanguageChoice,{},language});
        NSMenu* views=[NSApp.mainMenu itemAtIndex:5].submenu;
        NSMenuItem* mixer=[views itemWithTag:43];
        if(![NSApp sendAction:mixer.action to:mixer.target from:mixer]||view->mode!=3)
            throw std::runtime_error("Native Views menu did not activate Mixer");
        NSMenu* session=[NSApp.mainMenu itemAtIndex:1].submenu;
        NSMenuItem* save=[session itemWithTag:3];
        if(![save.keyEquivalent isEqualToString:@"s"]||save.keyEquivalentModifierMask!=NSEventModifierFlagCommand)
            throw std::runtime_error("Native Save shortcut is missing");
        auto* playlist=[views itemWithTag:40];
        [NSApp sendAction:playlist.action to:playlist.target from:playlist];
        for(bool compact:{false,true}){
            view->transportCompact=compact;
            screenshot(view->window,compact?"workspace-compact":"workspace");
            RECT client{};
            GetClientRect(view->window,&client);
            if(view->menuBarHeight()!=0||view->workspaceTop()>=0||
               std::abs((view->height+view->workspaceTop())*view->scale-client.bottom)>1)
                throw std::runtime_error("Workspace does not use all available client height");
            bool clicked=false;
            for(const auto& hit:view->hits){
                if(hit.action==MenuBar)throw std::runtime_error("An in-window menu duplicates the system menus");
                if(hit.action==Tab&&hit.index==1){
                    const float x=hit.rect.x+hit.rect.w/2,y=hit.rect.y+hit.rect.h/2;
                    SendMessageW(view->window,WM_LBUTTONDOWN,0,
                        MAKELPARAM(int(x*view->scale),int((y+view->workspaceTop())*view->scale)));
                    SendMessageW(view->window,WM_LBUTTONUP,0,0);
                    clicked=view->mode==1;
                    break;
                }
            }
            if(!clicked)throw std::runtime_error("Tab hit-testing failed after removing the in-window menu");
            [NSApp sendAction:playlist.action to:playlist.target from:playlist];
        }
        view->transportCompact=false;
        if(!view->auroraLimb)throw std::runtime_error("Aurora artwork is missing");
        if(!view->spaceBackdrop||view->spaceBackdrop->GetHeight()%7!=0)throw std::runtime_error("Milky Way theme atlas is missing");
        auto font=ui::makeInterfaceFont(13);
        auto family=CTFontCopyFamilyName(font->get());
        bool correctFont=family&&CFEqual(family,CFSTR("Manrope"));if(family)CFRelease(family);
        if(!correctFont)throw std::runtime_error("Embedded Manrope font is unavailable");
        view->uiTheme=3;view->applyTheme();view->project=demoProject();configureMixerSend(view->project,0,1,true);configureMixerSend(view->project,0,2,false);view->publish();for(int mode=0;mode<6;mode++){view->mode=mode;screenshot(view->window,"editor-"+std::to_string(mode));}
        view->mode=7;screenshot(view->window,"automation");
        view->openQuickFind();view->quickQuery=L"midi";view->quickFilter();screenshot(view->window,"quick-find");
        view->closeQuickFind();view->mode=0;
        view->runCommand(108);view->selectTool(4);screenshot(view->window,"production");
        view->selectTool(15);screenshot(view->window,"audio-units");
        for(auto&choice:audioUnits())if(choice.code=="61756678-6c706173-6170706c.plutoau"){
            Plugin unitTest;std::string reason;
            if(!unitTest.load(fs::u8path(choice.code),48000,reason))throw std::runtime_error("Apple AU low pass: "+reason);
            auto preset=unitTest.state();unitTest.restore(preset);
            float left[128]{},right[128]{};left[0]=right[0]=.5f;
            unitTest.process(left,right,128,nullptr,0,0,120,true);
            if(!std::isfinite(left[0])||!std::isfinite(right[0]))throw std::runtime_error("Invalid Audio Unit signal");
            std::cout<<"Audio Unit low pass processed and restored"<<std::endl;break;
        }
        view->closeDesk();view->selectTool(1);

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
        if(![refresh.font.familyName isEqualToString:@"Manrope"]||![reconnect.font.familyName isEqualToString:@"Manrope"])
            throw std::runtime_error("MIDI controls do not use Manrope");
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

        auto* search=(NSTextField*)GetDlgItem(view->pluginPickerWindow,204);
        if(![search.font.familyName isEqualToString:@"Manrope"])
            throw std::runtime_error("Plug-in search does not use Manrope");
        NSTableView* pool=(NSTableView*)GetDlgItem(view->poolWindow,803);
        if(![pool isKindOfClass:[NSTableView class]] || pool.tableColumns.count!=4)
            throw std::runtime_error("Missing project table columns");
        for(NSTableColumn* col in pool.tableColumns){
            NSCell* header=col.headerCell;
            if(![header.font.familyName isEqualToString:@"Manrope"] ||
               ![NSStringFromClass([header class]) isEqualToString:@"PlutoTableHeaderCell"])
                throw std::runtime_error("Project table does not use Manrope headers");
        }
        screenshot(view->deviceWindow,"audio-midi");
        screenshot(view->controllerWindow,"controllers");
        screenshot(view->pluginPickerWindow,"plugin-browser");
        screenshot(view->poolWindow,"project-pool");
        screenshot(view->themeWindow,"theme");
        view->mode=4;
        view->createStemPanel();
        screenshot(view->window,"sample-lab-with-stems");
        screenshot(view->stemWindow,"stems");
        auto equalizer=std::make_unique<NativeEffect>(0,48000);
        equalizer->editor(view->window);
        screenshot(equalizer->window,"effect-eq");
        equalizer.reset();

        *result=0;std::cout<<"Native Pluto editor and dialog rendering passed"<<std::endl;}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;}view->modified=false;PostQuitMessage(0);}];app->run(nullptr);app.reset();return status;}
        fs::path initial;if(argc>1&&argv[1][0]!='-')initial=fs::absolute(fs::u8path(argv[1]));auto app=std::make_unique<App>();return app->run(nullptr,initial);
    }catch(const std::exception&e){MessageBoxW(nullptr,pluto::wide(e.what()).c_str(),L"Pluto",MB_OK|MB_ICONERROR);return 1;}
}}
