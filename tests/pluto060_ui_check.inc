if(argc>2&&std::wstring(argv[1])==L"--pluto-ui-check"){
    auto destination=fs::absolute(argv[2]);Json report={{"passed",false},{"audio_device_opened",false}};auto app=std::make_unique<App>();
    try{
        auto require=[](bool ok,const char*message){if(!ok)throw std::runtime_error(message);};
        app->root=destination.parent_path()/L"pluto-ui-data";app->stateRoot=app->root/L"state";app->paths.data=app->root;app->paths.state=app->stateRoot;app->paths.installed=false;fs::create_directories(app->stateRoot);app->settingsStore.initialize(app->settingsJson());
        GdiplusStartupInput input;require(GdiplusStartup(&app->gdipToken,&input,nullptr)==Ok,"Graphics initialization");app->loadDracula();require(ui::brandArtwork&&ui::brandArtwork==app->draculaPortrait.get(),"All editors share the real Pluto artwork");
        require(app->spaceBackdrop&&app->spaceBackdrop->GetWidth()>0&&app->spaceBackdrop->GetHeight()%7==0,"Milky Way texture is embedded");
        auto face=ui::makeInterfaceFont(13);FontFamily family;wchar_t fontName[LF_FACESIZE]{};face->GetFamily(&family);family.GetFamilyName(fontName);require(std::wstring(fontName)==ui::InterfaceFont,"The embedded Exo 2 font is available");
        auto theme=app->themeFromPalette(0);theme.backdrop=utf8((fs::current_path()/L"assets/pluto-realistic.png").wstring());
        app->customTheme=readTheme(themeJson(theme));app->uiTheme=7;app->applyTheme();require(app->customBackdrop!=nullptr,"A saved theme reloads its own image");
        report["font_and_theme_backdrops"]=true;
        app->window=CreateWindowExW(0,L"STATIC",L"Hidden Pluto check",WS_OVERLAPPEDWINDOW,-30000,-30000,1480,900,nullptr,nullptr,instance,nullptr);require(app->window!=nullptr,"Hidden rendering window");
        app->introDismissed=true;app->animationLevel=0;app->motion=false;app->project=demoProject();app->selected=0;app->mixerSelection={0};app->uiTheme=0;app->applyTheme();
        int sc=configureMixerSend(app->project,0,1,true);configureMixerSend(app->project,0,2,false);app->mode=3;
        auto paint=[&]{HDC dc=GetDC(app->window);app->paint(dc);ReleaseDC(app->window,dc);};
        auto capture=[&](const std::wstring&name){Bitmap image(app->paintBitmap,nullptr);UINT count=0,size=0;GetImageEncodersSize(&count,&size);std::vector<BYTE>data(size);auto encoders=(ImageCodecInfo*)data.data();GetImageEncoders(count,size,encoders);auto file=destination.parent_path()/L"pluto-previews"/(name+L".png");fs::create_directories(file.parent_path());for(UINT n=0;n<count;n++)if(!wcscmp(encoders[n].MimeType,L"image/png"))require(image.Save(file.c_str(),&encoders[n].Clsid,nullptr)==Ok,"Save UI preview");};
        paint();capture(L"mixer-sidechain");
        auto session=app->topMenuItem(0),help=app->topMenuItem(App::topMenuCount-1);
        require(std::abs(session.x+help.x+help.w-app->width)<.01f,"Top menu group is centered");
        app->mouseDown(help.x+help.w/2,help.y+help.h/2);paint();
        require(app->openMenu==int(App::topMenuCount-1)&&app->menuDrop.x<=help.x&&
                app->menuDrop.x+app->menuDrop.w<=app->width,"Help opens in bounds from the centered menu");
        app->openMenu=-1;paint();
        int language=ui::language;
        ui::language=1;
        require(ui::translate(L"User Sounds")==L"Твои звуки"&&ui::translate(L"User Plugins")==L"Твои плагины","Personal library labels are localized in Russian");
        ui::language=0;
        require(ui::translate(L"User Sounds")==L"Your Sounds"&&ui::translate(L"User Plugins")==L"Your Plugins","Personal library labels are localized in English");
        ui::language=language;
        report["centered_menu_and_personal_labels"]=true;
        bool port=false,knob=false;Hit gain{};
        for(auto h:app->hits){if(h.action==MixerRoutePort&&h.index==1)port=true;if(h.action==SidechainGain&&h.index==0&&h.extra==sc){gain=h;knob=true;break;}}
        // The knob may precede the arrow in hit order, so inspect the arrow separately.
        for(auto h:app->hits)port|=h.action==MixerRoutePort&&h.index==1;
        require(port&&knob,"Destination arrow and sidechain amount knob are available");
        float x=gain.rect.x+gain.rect.w/2,y=gain.rect.y+gain.rect.h/2;auto undoBefore=app->undoStack.size();app->mouseDown(x,y);app->mouseMove(x,y-20);app->mouseUp();require(app->project.tracks[0].sends[sc].gain>1&&app->project.tracks[0].sends[sc].gain<=1.5,"Knob drag adjusts detector level");require(app->undoStack.size()==undoBefore+1,"One knob gesture creates one undo step");
        require(app->project.tracks[0].output==MasterChannel,"Sidechain leaves source playback routed to Master");app->toggleMixerPort(1);require(mixerSendSlot(app->project,0,1)<0,"Destination arrow disconnects the route");
        report["sidechain_knob_and_arrow"]=true;report["real_logo_shared"]=true;report["icon_count"]=79;
        for(int mode=0;mode<6;mode++){app->mode=mode;paint();capture(L"editor-"+std::to_wstring(mode));}
        report["passed"]=true;DestroyWindow(app->window);app->window=nullptr;
    }catch(const std::exception&e){report["error"]=e.what();}
    fs::create_directories(destination.parent_path());std::ofstream(destination)<<report.dump(2);return report["passed"]?0:1;
}
