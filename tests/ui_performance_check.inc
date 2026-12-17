if(argc>2&&std::wstring(argv[1])==L"--ui-performance-check"){
    auto destination=fs::absolute(argv[2]);Json report={{"passed",false},{"audio_device_opened",false}};auto app=std::make_unique<App>();
    try{
        GdiplusStartupInput input;if(GdiplusStartup(&app->gdipToken,&input,nullptr)!=Ok)throw std::runtime_error("GDI startup");
        app->root=destination.parent_path()/L"performance-data";app->stateRoot=app->root/L"settings";fs::create_directories(app->stateRoot);app->settingsStore.initialize(app->settingsJson());
        app->window=CreateWindowExW(0,L"STATIC",L"Hidden UI performance check",WS_OVERLAPPEDWINDOW,0,0,1920,1080,nullptr,nullptr,instance,nullptr);
        app->introDismissed=true;app->animationLevel=0;app->motion=false;app->profileUi=true;app->project=demoProject();app->selected=0;app->applyTheme();ui::language=1;app->transportCompact=true;
        LARGE_INTEGER frequency;QueryPerformanceFrequency(&frequency);auto ticks=[](){LARGE_INTEGER v;QueryPerformanceCounter(&v);return v.QuadPart;};
        report["scenes"]=Json::array();for(int mode:{0,1,2,3})for(int tracks:{8,128}){
            app->project=demoProject();while((int)app->project.tracks.size()<tracks){auto t=app->project.tracks[app->project.tracks.size()%8];app->project.tracks.push_back(std::move(t));}
            app->mode=mode;app->mixerDockVisible=true;app->uiClockDirty=true;app->publish();HDC dc=GetDC(app->window);for(int i=0;i<3;i++)app->paint(dc);
            std::array<double,7>phases{};std::vector<double>frames;for(int i=0;i<20;i++){app->engine.beat=i*.03;auto start=ticks();app->paint(dc);GdiFlush();frames.push_back((ticks()-start)*1000./frequency.QuadPart);for(int j=0;j<7;j++)phases[j]+=app->paintPhases[j]/20.;}if(mode==0){
                app->paint(dc);app->paint(dc);
                if(!app->retainedRows.restores)throw std::runtime_error("Playlist rows did not reuse a surface");
                std::vector<BYTE> cached(app->paintPixels,app->paintPixels+4*app->paintW*app->paintH);
                auto cachedHits=app->hits;
                app->useTrackSurface=false;app->paint(dc);app->useTrackSurface=true;
                if(std::memcmp(cached.data(),app->paintPixels,cached.size())!=0||app->hits.size()!=cachedHits.size())
                    throw std::runtime_error("Playlist cache changed paint or hit geometry");
                for(size_t h=0;h<cachedHits.size();h++){
                    const auto&a=cachedHits[h];const auto&b=app->hits[h];
                    if(a.action!=b.action||a.index!=b.index||a.extra!=b.extra||a.label!=b.label||
                        a.rect.x!=b.rect.x||a.rect.y!=b.rect.y||a.rect.w!=b.rect.w||a.rect.h!=b.rect.h)
                        throw std::runtime_error("Playlist control changed after restore");
                }
                report["pixel_identical_cached_playlist"]=true;
            }
            ReleaseDC(app->window,dc);
            std::sort(frames.begin(),frames.end());auto start=ticks();for(int i=0;i<40;i++)app->timer();double timer=(ticks()-start)*1000./frequency.QuadPart/40;
            report["scenes"].push_back({{"mode",mode},{"tracks",tracks},{"median_ms",frames[10]},{"p95_ms",frames[18]},{"timer_ms",timer},{"phases_ms",phases}});
        }
#include "ui_responsiveness_check.inc"
#include "feedback056_ui_check.inc"
        report["passed"]=true;
    }catch(const std::exception&e){report["error"]=e.what();}
    if(app->window){DestroyWindow(app->window);app->window=nullptr;}app.reset();fs::create_directories(destination.parent_path());std::ofstream(destination)<<report.dump(2);LocalFree(argv);CoUninitialize();return report.value("passed",false)?0:1;
}
