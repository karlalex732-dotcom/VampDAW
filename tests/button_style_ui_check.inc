if(argc>2&&std::wstring(argv[1])==L"--obsidian-ui-check"){
    auto path=fs::absolute(argv[2]);Json report={{"passed",false},{"style","Obsidian Precision"},{"audio_device_opened",false}};auto app=std::make_unique<App>();
    try{
        auto require=[](bool ok,const char*why){if(!ok)throw std::runtime_error(why);};
        app->root=path.parent_path()/L"obsidian-ui-data";app->stateRoot=app->root/L"settings";fs::create_directories(app->stateRoot);
        GdiplusStartupInput input;require(GdiplusStartup(&app->gdipToken,&input,nullptr)==Ok,"GDI+ startup");
        app->window=CreateWindowExW(0,L"STATIC",L"Hidden Obsidian regression",WS_OVERLAPPEDWINDOW,0,0,1440,960,nullptr,nullptr,instance,nullptr);require(app->window!=nullptr,"Hidden owner");
        app->introDismissed=true;app->width=1440;app->height=900;app->work={24,168,1380,698};app->project=demoProject();app->mixerDockVisible=false;app->applyTheme();
        auto save=[&](Bitmap&bitmap,const std::wstring&name){UINT n=0,bytes=0;GetImageEncodersSize(&n,&bytes);std::vector<BYTE>buffer(bytes);auto codecs=(ImageCodecInfo*)buffer.data();GetImageEncoders(n,bytes,codecs);auto file=path.parent_path()/L"obsidian-previews"/(name+L".png");fs::create_directories(file.parent_path());for(UINT i=0;i<n;i++)if(!wcscmp(codecs[i].MimeType,L"image/png")){require(bitmap.Save(file.c_str(),&codecs[i].Clsid,nullptr)==Ok,"PNG save");return utf8(file.wstring());}throw std::runtime_error("PNG codec");};
        Json images=Json::array();int stateCases=0;
        {ui::ButtonPalette reference;ui::ButtonState normal,selected;selected.selected=true;auto n=ui::buttonColours(reference,normal),s=ui::buttonColours(reference,selected);require(n.face==RGB(36,36,45)&&n.border==RGB(59,57,72)&&s.face==RGB(186,46,81)&&s.border==RGB(229,72,112),"Material colours match the approved Obsidian preview exactly");}
        for(int theme=0;theme<8;theme++){
            app->uiTheme=theme;app->applyTheme();auto palette=app->buttonPalette();Bitmap bitmap(800,240,PixelFormat32bppPARGB);
            std::array<ui::ButtonState,6>states{};states[1].hover=1;states[2].pressed=true;states[3].selected=true;states[4].enabled=false;states[5].focus=true;
            std::set<ARGB>centres;
            {Graphics g(&bitmap);Painter p(g,app->fonts);p.fill({0,0,800,240},bg);const wchar_t*names[]={L"Normal",L"Hover",L"Pressed",L"Selected",L"Disabled",L"Keyboard focus"};
                for(int i=0;i<6;i++){decltype(app->work) r{16+i*130.f,80,118,34};ui::drawButtonChrome(g,r.f(),palette,states[i]);p.text(names[i],{r.x,47,r.w,23},11,muted,false,1);app->buttonLabel(p,L"Save",r,13,ui::nativeColor(ui::buttonInk(palette,states[i])));stateCases++;}
                for(int i=0;i<6;i++){decltype(app->work) r{16+i*130.f,145,34,28};ui::drawButtonChrome(g,r.f(),palette,states[i]);require(ui::drawButtonSymbol(g,r.f(),i==0?L"▶":i==1?L"Ⅱ":i==2?L"■":i==3?L"●":i==4?L"+":L"×",ui::buttonInk(palette,states[i])),"Shared symbols render");}
            }
            for(int i=0;i<5;i++){Color pixel;bitmap.GetPixel(16+i*130+8,97,&pixel);centres.insert(pixel.GetValue());}
            require(centres.size()==5,"Normal, hover, press, selected and disabled states stay distinguishable");
            Color outer;bitmap.GetPixel(14,97,&outer);require(outer.GetValue()==bg.GetValue(),"Button chrome stays inside its hit rectangle");
            ui::ButtonState selected;selected.selected=true;auto ink=ui::buttonInk(palette,selected);Color face;bitmap.GetPixel(414,97,&face);auto faceColor=RGB(face.GetR(),face.GetG(),face.GetB());double a=ui::buttonLuminance(ink),b=ui::buttonLuminance(faceColor);require((std::max(a,b)+.05)/(std::min(a,b)+.05)>=4.5,"Selected text has accessible contrast in every theme");
            images.push_back(save(bitmap,L"states-theme-"+number(theme)));
        }
        app->uiTheme=0;app->applyTheme();
        auto before=projectJson(app->project,app->root/L"unchanged.vamp");
        for(int language:{0,1})for(int width:{1180,1440,1920})for(int mode:{0,1,2,3,4,7,9}){
            ui::language=language;app->width=width;app->height=900;app->work={24,168,(float)width-48,698};app->mode=mode;app->hits.clear();app->navBars.clear();
            Bitmap bitmap(width,900,PixelFormat32bppPARGB);{Graphics g(&bitmap);Painter p(g,app->fonts);p.fill({0,0,(float)width,900},bg);app->header(p);if(mode==0)app->playlist(p);if(mode==1)app->pianoRoll(p);if(mode==2)app->sequencer(p);if(mode==3)app->mixer(p,false);if(mode==4)app->audioEditor(p);if(mode==7)app->automationEditor(p);if(mode==9)app->arrangerView(p);}
            require(app->tempoRect.w==80&&app->tempoRect.y==13,"BPM has a fixed target regardless of digits and language");
            if(mode==0||mode==1){int tools=0;float previous=-1000;for(const auto&hit:app->hits)if(hit.action==PianoTool){require(hit.rect.w==(mode==1?23:27)&&hit.rect.h==(mode==1?24:27),"Editors retain their intended compact icon controls");require(hit.rect.x-previous>=(mode==1?25:33),"Tool buttons retain separate hit areas and consistent spacing");require(hit.rect.x>=app->work.x&&hit.rect.x+hit.rect.w<=app->work.x+app->work.w,"Tool buttons stay inside their editor");previous=hit.rect.x;tools++;}require(tools==7,"All tools retain individual hit targets");}
            if(width==1440&&language==0)images.push_back(save(bitmap,L"editor-"+number(mode)));
        }
        require(projectJson(app->project,app->root/L"unchanged.vamp")==before,"Restyling and drawing editors preserve project and audio data");
        ui::language=0;app->width=1440;app->height=900;
        for(auto example:std::array<std::pair<double,double>,4>{{{0,30},{36,125.5},{396,.999*1000},{3999.95,112}}}){
            app->project.bpm=example.second;app->engine.beat=example.first;Bitmap bitmap(1440,90,PixelFormat32bppPARGB);
            {Graphics g(&bitmap);Painter p(g,app->fonts);app->header(p);}images.push_back(save(bitmap,L"transport-"+number(example.first)));
        }
        app->engine.beat=0;app->project.bpm=112;app->project.tracks.resize(32);app->mode=2;app->sequencerBars=16;app->sequencerZoom=1;app->work={24,168,1380,698};
        {Bitmap bitmap(1440,900,PixelFormat32bppPARGB);Graphics g(&bitmap);Painter p(g,app->fonts);app->hits.clear();app->sequencer(p);
            auto start=std::chrono::steady_clock::now();DWORD handles=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
            for(int frame=0;frame<30;frame++){app->hits.clear();app->sequencer(p);}
            double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            require(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=handles+2,"Repeated button painting does not leak GDI handles");report["sequencer_16_bars_paint_ms"]=elapsed/30;
        }
        app->hits.clear();app->mode=0;app->arrangement={};app->project.markers.clear();app->project.loop=false;
        {Bitmap b(300,180,PixelFormat32bppPARGB);Graphics g(&b);Painter p(g,app->fonts);app->button(p,L"Loop",{30,100,100,32},Loop);}
        app->mouseDown(50,114);require(app->project.loop&&app->buttonState({30,100,100,32}).pressed,"Main click still dispatches and depresses the original button");app->mouseUp();require(!app->buttonPointerDown,"Main release clears pressed appearance");
        auto native=CreateWindowExW(0,L"BUTTON",L"Native Save",WS_CHILD|BS_PUSHBUTTON,0,0,150,34,app->window,nullptr,instance,nullptr);require(native!=nullptr,"Native button");ui::styleNativeControl(native);SendMessageW(native,BM_SETSTATE,TRUE,0);require((SendMessageW(native,BM_GETSTATE,0,0)&BST_PUSHED)!=0,"Native press semantics preserved");SendMessageW(native,BM_SETSTATE,FALSE,0);require(!(SendMessageW(native,BM_GETSTATE,0,0)&BST_PUSHED),"Native release semantics preserved");DestroyWindow(native);
        auto checkbox=CreateWindowExW(0,L"BUTTON",L"Monitor",WS_CHILD|BS_AUTOCHECKBOX,0,0,150,34,app->window,nullptr,instance,nullptr);ui::styleNativeControl(checkbox);SendMessageW(checkbox,BM_CLICK,0,0);require(SendMessageW(checkbox,BM_GETCHECK,0,0)==BST_CHECKED,"Native checkboxes still toggle");SendMessageW(checkbox,BM_CLICK,0,0);require(SendMessageW(checkbox,BM_GETCHECK,0,0)==BST_UNCHECKED,"Native checkboxes toggle off");DestroyWindow(checkbox);
        ui::setHoverMotion(false,0);require(!ui::hoverMotionEnabled&&!ui::hoverMotionLevel,"Animations retain a complete OFF setting");
        #include "obsidian_interaction_checks.inc"
        report["passed"]=true;report["approved_preview_material"]=true;report["approved_preview_vector_icons"]=38;report["icon_only_tools_and_spacing"]=true;report["state_cases"]=stateCases;report["themes"]=8;report["editor_layouts"]=42;report["languages"]=2;report["fixed_transport_and_tempo"]=true;report["native_button_semantics"]=true;report["project_data_unchanged_by_paint"]=true;report["images"]=images;
    }catch(const std::exception&e){report["error"]=e.what();}
    if(app->window)DestroyWindow(app->window);app->window=nullptr;app.reset();fs::create_directories(path.parent_path());std::ofstream(path)<<report.dump(2);bool passed=report.value("passed",false);LocalFree(argv);CoUninitialize();return passed?0:1;
}
