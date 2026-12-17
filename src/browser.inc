    Json seenAutoPluginRoots=Json::array();
    void loadCachedPluginCatalog(){
        catalog=Json::array();
        try{std::ifstream cache(stateRoot/L"plugin-catalog.json");Json saved;if(cache){cache>>saved;if(saved.is_array()){for(auto&item:saved)normalizeNativeEntry(item);catalog=std::move(saved);}}}catch(...){}
    }
    size_t importDawPluginFolders(bool restore=false){if(restore)seenAutoPluginRoots=Json::array();std::set<std::wstring>seen,existing;for(auto&value:seenAutoPluginRoots)if(value.is_string())seen.insert(pluginPathKey(pluto::wide(value.get<std::string>())));for(auto&root:pluginRoots)existing.insert(pluginPathKey(root));size_t count=0;for(auto&folder:discoverPluginFolders()){auto key=pluginPathKey(folder.path);if(seen.insert(key).second){seenAutoPluginRoots.push_back(utf8(folder.path.wstring()));if(existing.insert(key).second){pluginRoots.push_back(folder.path);count++;}}}if(count){folderSelected[1]=(int)pluginRoots.size()-1;folderScroll[1]=std::max(0,(int)pluginRoots.size()-folderVisible);}return count;}
#ifdef __APPLE__
    fs::path chooseFolder(){return mac::chooseFolder(window);}
#else
    fs::path chooseFolder(){IFileOpenDialog*dialog=nullptr;fs::path result;if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog)))){DWORD flags=0;dialog->GetOptions(&flags);dialog->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_NOCHANGEDIR);dialog->SetTitle(ui::language?L"Выбрать папку":L"Choose Folder");if(SUCCEEDED(dialog->Show(window))){IShellItem*item=nullptr;if(SUCCEEDED(dialog->GetResult(&item))){PWSTR path=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))){result=path;CoTaskMemFree(path);}item->Release();}}dialog->Release();}return result;}
#endif
    void addBrowserFolder(bool pluginsFolder){auto path=chooseFolder();if(path.empty())return;auto&roots=pluginsFolder?pluginRoots:soundRoots;if(std::none_of(roots.begin(),roots.end(),[&](auto&p){return lower(p.lexically_normal().wstring())==lower(path.lexically_normal().wstring());}))roots.push_back(path);folderSelected[pluginsFolder?1:0]=(int)roots.size()-1;folderScroll[pluginsFolder?1:0]=std::max(0,(int)roots.size()-folderVisible);if(pluginsFolder){browserTab=2;beginCatalog();}else{browserTab=0;browserRoot=(int)soundRoots.size()-1;browserPath=path;}leftPanelVisible=true;browserVisible=true;saveSettings();refreshBrowser();}
    static std::wstring lower(std::wstring s){std::transform(s.begin(),s.end(),s.begin(),[](wchar_t c){return (wchar_t)towlower(c);});return s;}
    #include "browser_preview.inc"
    bool browserStarsOnly=false;
    std::set<std::wstring>browserStarSet;
    bool browserStarred(const BrowserEntry&e)const{
        return browserTab!=0&&browserStarSet.count(favoriteKey(utf8(e.path.wstring())))>0;
    }
    void revealBrowserRow(){
        if(!browserRowValid())return;
        browserScroll=std::clamp(browserScroll,std::max(0,browserSelected-std::max(1,browserVisibleRows)+1),browserSelected);
    }
    void refreshBrowser(bool keepSelection=false){
        const auto restore=keepSelection&&browserRowValid()?browserEntries[browserSelected].path:fs::path{};
        int previous=browserSelected;
        browserEntries.clear();browserSelected=-1;
        if(!keepSelection)browserScroll=0;
        if(browserTab!=0||!keepSelection){cancelBrowserPreview();browserSound.reset();}
        LibraryQuery query(browserSearch);
        if(browserTab==0){
            if(!soundRoots.empty()){
                browserRoot=std::clamp(browserRoot,0,int(soundRoots.size())-1);
                if(browserPath.empty())browserPath=soundRoots[browserRoot];
                std::error_code ec;
                for(fs::directory_iterator i(browserPath,fs::directory_options::skip_permission_denied,ec),end;i!=end&&!ec;i.increment(ec)){
                    std::error_code entryError;
                    bool folder=i->is_directory(entryError);
                    if(entryError)continue;
                    auto ext=lower(i->path().extension().wstring());
                    if(!folder&&ext!=L".wav"&&ext!=L".flac"&&ext!=L".mp3")continue;
                    auto name=i->path().filename().wstring();
                    if(!query.matches(name))continue;
                    browserEntries.push_back({i->path(),name,folder,false});
                    if(browserEntries.size()>=10000)break;
                }
                std::stable_sort(browserEntries.begin(),browserEntries.end(),[](auto&a,auto&b){
                    if(a.folder!=b.folder)return a.folder>b.folder;
                    return libraryLower(a.name)<libraryLower(b.name);
                });
            }
        }else if(browserTab!=3){
            browserStarSet.clear();
            for(auto&entry:favoritePlugins)if(libraryPluginValid(entry))browserStarSet.insert(favoriteKey(entry.value("path","")));
            const bool instruments=(browserTab==1?plutoBrowserSub:browserSub)==0;
            auto append=[&](const std::string&path,const std::string&name,bool instrument){
                if(browserStarsOnly&&!browserStarSet.count(favoriteKey(path)))return;
                browserEntries.push_back({pluto::wide(path),pluto::wide(name),false,instrument});
            };
#ifdef __APPLE__
            if(browserTab==4){
                for(auto&unit:audioUnits())if(unit.instrument==instruments&&query.matches(pluto::wide(unit.name)+L" AU Audio Unit"))
                    append(unit.code,unit.name,unit.instrument);
            }else
#endif
            {
                auto entries=pluginPickerEntries(browserTab==1?0:1,nativePluginCatalog(),catalog,
                    favoritePlugins,!instruments,instruments,browserSearch);
                for(auto&entry:entries)append(entry.value("path",""),entry.value("name",""),entry.value("instrument",false));
            }
        }
        if(!restore.empty()&&!browserEntries.empty()){
            auto it=std::find_if(browserEntries.begin(),browserEntries.end(),[&](const auto&e){return e.path==restore;});
            browserSelected=it==browserEntries.end()?std::min(previous,int(browserEntries.size())-1):int(it-browserEntries.begin());
            revealBrowserRow();
        }
        if(window)InvalidateRect(window,nullptr,FALSE);
    }
    bool browserKey(UINT key,bool control,bool shift,bool alt){
        if(!leftPanelVisible||!browserVisible||browserTab==3||navigationFocus!=1||
           (maximizedPane>=0&&maximizedPane!=5)||alt||shift)return false;
        if(control){
            if(key=='F'){workstationAction({BrowserSearch,{}});return true;}
            return false;
        }
        if(key==VK_RETURN&&browserRowValid()){browserChoose(browserSelected,true);return true;}
        if(key==VK_LEFT&&browserTab==0){workstationAction({BrowserParent,{}});return true;}
        if(key==VK_RIGHT&&browserTab==0){
            if(browserRowValid()){
                if(browserEntries[browserSelected].folder)browserChoose(browserSelected,true);
                else requestBrowserPreview(true);
            }
            return true;
        }
        if(key!=VK_UP&&key!=VK_DOWN&&key!=VK_NEXT&&key!=VK_PRIOR)return false;
        if(!browserEntries.empty()){
            int direction=(key==VK_UP||key==VK_PRIOR)?-1:1;
            int page=std::max(1,browserVisibleRows);
            int next=browserSelected<browserScroll||browserSelected>=browserScroll+page?
                browserScroll+(direction>0?0:page-1):
                browserSelected+direction*((key==VK_NEXT||key==VK_PRIOR)?page:1);
            next=std::clamp(next,0,int(browserEntries.size())-1);
            if(next!=browserSelected)browserChoose(next,false);
            revealBrowserRow();
            InvalidateRect(window,nullptr,FALSE);
        }
        return true;
    }
    void browserChoose(int index,bool load){
        if(index<0||index>=int(browserEntries.size()))return;
        if(index!=browserSelected||load)cancelBrowserPreview();
        browserSelected=index;
        auto entry=browserEntries[index];
        if(entry.folder){
            if(load){browserPath=entry.path;browserSearch.clear();refreshBrowser();}
            return;
        }
        if(browserTab==0){
            if(load)importAudioFile(entry.path,true);
            else if(browserAutoPreview)requestBrowserPreview();
        }else if(load){
            if(selected==MasterChannel&&entry.instrument){history();appendTrack(project);select((int)project.tracks.size()-1);}
            loadPlugin(entry.path);
        }
    }
    void browserEmpty(Painter&p,Rect r){
        const bool search=!browserSearch.empty(),sounds=browserTab==0,stars=browserStarsOnly&&!sounds;
        auto emptyState=p.g.Save();
        p.g.SetClip(r.f(),CombineModeIntersect);
        using I=ui::ButtonIcon;
        auto icon=search?I::Search:stars?I::Star:sounds?I::AudioLines:I::Plug;
        const float cx=r.x+r.w*.5f,cy=r.y+std::max(28.f,r.h*.30f);
        const auto tone=stars?rgbColor(0xffcb76):crimson;
        if(uiTheme==3){
            p.circle(cx,cy,26,alpha(tone,42));p.circle(cx,cy,24,alpha(bg,180));
            p.circle(cx,cy,20,alpha(tone,45));
        }else{p.circle(cx,cy,26,alpha(tone,20));p.circle(cx,cy,20,alpha(tone,24));}
        ui::drawPreviewIcon(p.g,{cx-16,cy-16,32,32},icon,RGB(tone.GetR(),tone.GetG(),tone.GetB()),24);
        auto title=search?d(L"No matches",L"Ничего не найдено"):
            stars?d(L"No favorites yet",L"Избранное пусто"):
            sounds?d(L"Add your sounds",L"Добавь свои звуки"):
            browserTab==1?d(L"Your instruments",L"Твои инструменты"):
            catalogDone?d(L"No plug-ins",L"Нет плагинов"):d(L"Scanning",L"Идёт поиск");
        auto detail=search?d(L"Try fewer words",L"Сократи запрос"):
            stars?d(L"Show all and star\na plug-in you like",L"Покажи все и отметь\nплагин звездой"):
            sounds?L"WAV  ·  FLAC  ·  MP3":
            browserTab==1?d(L"Open Your Plugins",L"Открой свои плагины"):
            catalogDone?d(L"Scan your folders",L"Обнови список"):d(L"Checking plug-ins",L"Проверяем плагины");
        p.text(title,{r.x+3,cy+32,r.w-6,19},13,textColor,true,1,false);
        p.text(detail,{r.x+3,cy+51,r.w-6,stars&&!search?34.f:20.f},11,muted,false,1,false);
        if(cy+117>r.y+r.h){p.g.Restore(emptyState);return;}
        auto w=std::max(0.f,std::min(uiTheme==3?174.f:154.f,r.w-10));
        Rect b{cx-w*.5f,cy+88,w,28};
        if(search||stars||sounds||browserTab==1||catalogDone){
            auto label=search?d(L"Clear search",L"Сбросить поиск"):
                stars?d(L"Show all",L"Показать все"):
                sounds?d(L"Add folder",L"Добавить папку"):
                browserTab==1?ui::translate(L"User Plugins"):d(L"Scan",L"Сканировать");
            auto ink=buttonSurface(p,b,true,uiTheme==3);
            p.text(label,b,12,ink,uiTheme==3,1,false);
            addHit(search?BrowserClear:stars?BrowserStar:sounds?AddSoundFolder:browserTab==1?BrowserTab:RescanCatalog,
                b,search?0:stars?1:!sounds&&browserTab==1?2:0,0,label);
        }
        if(uiTheme==3&&auroraLimb&&r.w>=40&&r.w<=340&&r.y+r.h>cy+176){
            const float w=r.w,h=std::min(w*.39f,r.y+r.h-cy-120),y0=r.y+r.h-h;
            p.fill({r.x,y0,w,h},rgbColor(0x080f1c),7);
            p.fill({r.x+1,y0+1,w-2,h-2},rgbColor(0x778d99),6);
            p.fill({r.x+2,y0+2,w-4,h-4},rgbColor(0x172636),5);
            const float ix=r.x+4,iy=y0+4,iw=w-8,ih=h-8;
            ImageAttributes opacity;ColorMatrix m{};for(int i=0;i<5;i++)m.m[i][i]=1;
            m.m[3][3]=.88f;opacity.SetColorMatrix(&m);
            auto state=p.g.Save();p.g.SetClip(RectF(ix,iy,iw,ih),CombineModeIntersect);
            p.g.TranslateTransform(ix,iy+ih);p.g.RotateTransform(-90.f);
            p.g.DrawImage(auroraLimb.get(),RectF(0,0,ih,iw),500,20,196,130,UnitPixel,&opacity);
            p.g.Restore(state);
            for(bool last:{false,true}){
                float y1=iy+(last?ih*.50f:0.f),y2=y1+ih*.50f;
                LinearGradientBrush fade(PointF(0,y1),PointF(0,y2),alpha(panel,last?0:95),alpha(panel,last?65:0));
                p.g.FillRectangle(&fade,ix,y1,iw,y2-y1);
            }
            p.line(r.x+8,y0+2,r.x+w-8,y0+2,alpha(textColor,65));
            p.line(r.x+8,y0+h-2,r.x+w-8,y0+h-2,alpha(rgbColor(0xd0a078),80));
        }
        p.g.Restore(emptyState);
    }
    void browserPanel(Painter&p,float panelWidth){
        glassCard(p,{12,144,panelWidth-12,height-178},crimson);
        const wchar_t*tabs[]={L"User Sounds",L"Pluto Plugins",L"User Plugins",L"Tracks",L"Audio Units"};
#ifdef __APPLE__
        const int count=5;
#else
        const int count=4;
#endif
        const float x=22,w=panelWidth-32,right=x+w;
        const float step=(w+4)/count;
        p.text(ui::translate(tabs[std::clamp(browserTab,0,count-1)]),{x+7,146,w-60,22},uiTheme==3?13:12,textColor,true,0,false);
        if(uiTheme==3)p.line(x+6,170,right-6,170,alpha(textColor,28));
        for(int i=0;i<count;i++)button(p,tabs[i],{x+i*step,175.f,step-4,30},BrowserTab,i==browserTab,i);
        float y=214;
        if(browserTab==3){projectTree(p,panelWidth,y);return;}
        const bool sounds=browserTab==0;
        if(!sounds){
            int sub=browserTab==1?plutoBrowserSub:browserSub;
            float cell=(w-8)/3;
            button(p,L"Instruments",{x,y,cell,27},BrowserSub,sub==0,0);
            button(p,L"FX",{x+4+cell,y,cell,27},BrowserSub,sub==1,1);
            button(p,L"Starred",{right-cell,y,cell,27},BrowserStar,browserStarsOnly,1);
            y+=35;
        }
        const float searchW=browserSearch.empty()?w:w-31;
        p.fill({x,y,searchW,27},lineColor,8);p.fill({x+1,y+1,searchW-2,25},bg,7);
        button(p,browserSearch.empty()?L"⌕ Search":L"⌕ "+browserSearch,{x,y,searchW,27},BrowserSearch,!browserSearch.empty());
        if(!browserSearch.empty())button(p,L"×",{right-27,y,27,27},BrowserClear);
        y+=34;
        if(sounds){
            button(p,L"↑",{x,y,27,25},BrowserParent);
            button(p,browserPath.filename().empty()?L"User Sounds":browserPath.filename().wstring(),{x+31,y,w-62,25},BrowserRoots);
            button(p,L"+",{right-27,y,27,25},AddSoundFolder);
        }else{
            auto status=catalogDone||browserTab==4?ui::pluginCount((int)browserEntries.size()):
                d(L"Scanning ",L"Поиск ")+number(catalogScanned)+L" / "+number(catalogTotal);
            p.text(status,{x+4,y,w-39,25},11,muted,false,0,false);
            button(p,L"↻",{right-27,y,27,25},RescanCatalog,false,browserTab==4?1:0);
        }
        y+=32;
        float bottom=height-150-(sounds&&!browserEntries.empty()?54:0);
        const int visible=std::max(1,int((bottom-y)/31));
        browserVisibleRows=visible;
        browserList={x,y,w,std::max(20.f,bottom-y)};
        browserScroll=std::clamp(browserScroll,0,std::max(0,int(browserEntries.size())-visible));
        if(browserEntries.empty())browserEmpty(p,browserList);
        const bool scrollable=int(browserEntries.size())>visible;
        for(int row=0;row<visible;row++){
            int index=browserScroll+row;if(index>=int(browserEntries.size()))break;
            auto&e=browserEntries[index];Rect r{x,y+row*31,w-(scrollable?14:0),29};
            const bool active=index==browserSelected,star=browserStarred(e);
            auto state=buttonState(r,active);
            if(active||state.hover>.01f)p.fill(r,alpha(crimson,active?37:16),5);
            if(active)p.fill({r.x,r.y+5,2,r.h-10},crimson,1);
            using I=ui::ButtonIcon;
            auto icon=e.folder?I::FolderOpen:sounds?I::AudioLines:star?I::Star:e.instrument?I::Piano:I::SlidersHorizontal;
            Color color=star?rgbColor(0xffcb76):active||e.folder?crimson:blend(muted,crimson,.38f);
            ui::drawPreviewIcon(p.g,{r.x+4,r.y,20,r.h},icon,RGB(color.GetR(),color.GetG(),color.GetB()),15);
            auto name=sounds&&!e.folder?e.path.stem().wstring():e.name;
            auto format=sounds?lower(e.path.extension().wstring()):libraryFormat(e.path.extension().wstring());
            if(sounds&&!format.empty())format.erase(0,1);
            bool badge=!e.folder&&browserTab!=1&&(r.w>=198||p.labelWidth(name,12)<r.w-68);
            float extra=badge?39.f:0.f;
            p.text(name,{r.x+27,r.y,r.w-30-extra,r.h},12,active?textColor:blend(muted,textColor,.65f),false,0,false);
            if(badge){
                Rect b{r.x+r.w-38,r.y+6,35,17};
                p.fill(b,alpha(muted,23),4);p.text(format,b,9,active?textColor:muted,false,1,false);
            }
            addHit(BrowserItem,r,index,0,e.name+(!sounds&&browserTab!=1?L" · "+format:L""));
        }
        if(scrollable)navBar(p,{right-10,y,10,bottom-y},5,browserScroll,browserEntries.size(),visible,true);
        if(sounds&&!browserEntries.empty()){
            Rect box{x,bottom+4,w,48};
            if(browserHasSound())browserWaveform(p,box);
            else{
                p.fill(box,alpha(muted,15),6);
                auto cue=!browserJob.pending.empty()?d(L"Loading preview",L"Загрузка звука"):
                    d(L"Select a sound\n↑ ↓  Browse",L"Выбери звук\n↑ ↓  Листать");
                p.text(cue,box,11,muted,false,1,false);
            }
        }
        p.line(x,height-146,right,height-146,lineColor);
        const float row=height-139,cell=(w-8)/3;
        if(sounds){
            button(p,L"▶ Preview",{x,row,cell,27},BrowserPreview,browserPlaying||!browserJob.pending.empty());
            button(p,L"Load",{x+4+cell,row,cell*2+4,27},BrowserLoad);
        }else{
            button(p,L"Load",{x,row,cell*2+4,27},BrowserLoad);
            button(p,L"☆",{right-cell,row,cell,27},BrowserStar,browserRowValid()&&browserStarred(browserEntries[browserSelected]));
        }
        button(p,L"+",{x,row+34,cell,27},AddTrack);
        button(p,d(L"Add tracks",L"Добавить дорожки"),{x+cell+4,row+34,cell,27},AddTrackCount);
        button(p,L"Import / MIDI ▾",{right-cell,row+34,cell,27},Import);
        auto hint=sounds?d(L"Enter  ·  Load",L"Enter  ·  Загрузить"):d(L"Right-click  ·  Favorite",L"ПКМ  ·  В избранное");
        p.text(hint,{x,row+65,w,28},10,muted,false,1,false);
    }
    void previewSound(const std::shared_ptr<Sample>&sample,double start=0,double end=-1){cancelBrowserPreview();if(!sample||engine.state!=1)return;engine.stopAudition();Project preview;preview.tracks.resize(1);preview.loop=false;preview.bpm=120;preview.master.volume=.65f;preview.tracks[0].volume=.85f;preview.tracks[0].sample=sample;double duration=sample->left.size()/double(sample->rate);start=clamp(start,0,duration);end=end<0?std::min(duration,start+30):clamp(end,start,duration);if(end<=start)return;preview.tracks[0].clips={{0,(end-start)*2,0,start}};preview.bars=barsForEnd((end-start)*2);auto plan=compile(preview);plan->length=(end-start)*2;engine.audition(std::move(plan));}
#ifdef __APPLE__
#include "macos/catalog_mac.inc"
#else
    void beginCatalog(){LoadingOperation loading(*this,L"Finding plugins");if(!catalogDone){notify(L"A plugin scan is already running");return;}if(catalogWorker.joinable())catalogWorker.join();importDawPluginFolders();saveSettings();std::vector<fs::path>roots=pluginRoots;for(auto&path:paths.pluginDirectories())roots.push_back(path);catalog.clear();catalogScanned=0;catalogTotal=0;catalogDone=false;catalogCancel=false;wchar_t binary[32768]{};GetModuleFileNameW(nullptr,binary,32768);auto host=fs::path(binary),directory=stateRoot,bundled=paths.binaries/L"plugins";fs::create_directories(stateRoot/L"work/catalog");catalogWorker=std::thread([this,roots,host,directory,bundled]{std::vector<fs::path>files;try{files=findPlugins(roots);}catch(...){catalogDone=true;PostMessageW(window,WM_APP+8,0,0);return;}catalogTotal=(int)files.size();for(size_t i=0;i<files.size()&&!catalogCancel;i++){auto output=directory/L"work/catalog"/(std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(i)+L".json");std::wstring command=L"\""+host.wstring()+L"\" --catalog \""+files[i].wstring()+L"\" \""+output.wstring()+L"\"";STARTUPINFOW startup{sizeof startup};startup.dwFlags=STARTF_USESHOWWINDOW;startup.wShowWindow=SW_HIDE;PROCESS_INFORMATION process{};Json result={{"path",utf8(files[i].wstring())},{"ok",false},{"name",utf8(files[i].stem().wstring())}};
                if(CreateProcessW(host.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,directory.c_str(),&startup,&process)){DWORD wait=WAIT_TIMEOUT;for(int elapsed=0;elapsed<15000&&!catalogCancel;elapsed+=100){wait=WaitForSingleObject(process.hProcess,100);if(wait!=WAIT_TIMEOUT)break;}if(wait==WAIT_TIMEOUT){TerminateProcess(process.hProcess,1);WaitForSingleObject(process.hProcess,1000);result["error"]="scan timeout";}else{DWORD exit=1;GetExitCodeProcess(process.hProcess,&exit);try{std::ifstream f(output);if(f)f>>result;else result["error"]="plugin scanner exited without a result";}catch(...){result["error"]="invalid scan result";}result["exitCode"]=exit;}CloseHandle(process.hThread);CloseHandle(process.hProcess);}std::error_code ec;fs::remove(output,ec);result["pluto"]=files[i].wstring().find(bundled.wstring()+L"\\")==0;auto data=result.dump();while(!catalogCancel&&!catalogResults.push(data))Sleep(10);PostMessageW(window,WM_APP+8,0,0);}catalogDone=true;PostMessageW(window,WM_APP+8,0,0);});}
#endif
    bool browserCatalogDirty=false;
    ULONGLONG browserCatalogPaintTime=0;
    void drainCatalog(){
        finishBrowserPreview();
        std::string item;
        auto consume=[&]{
            while(catalogResults.pop(item)){
                try{catalog.push_back(Json::parse(item));catalogScanned++;browserCatalogDirty=true;}
                catch(...){}
            }
        };
        consume();
        if(catalogDone&&catalogWorker.joinable()){
            catalogWorker.join();
            consume(); // Final result may have arrived after the first pop.
            browserCatalogDirty=true;
            std::ofstream(stateRoot/L"plugin-catalog.json")<<catalog.dump(2);
        }
        auto now=GetTickCount64();
        if(browserCatalogDirty&&(catalogDone||now-browserCatalogPaintTime>=180)){
            browserCatalogDirty=false;browserCatalogPaintTime=now;
            if(browserTab==1||browserTab==2)refreshBrowser(true);
            if(pluginPickerWindow&&IsWindowVisible(pluginPickerWindow))refreshPluginPicker();
        }
    }
    #include "audio_import.inc"
