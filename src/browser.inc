    Json seenAutoPluginRoots=Json::array();
    void loadCachedPluginCatalog(){
        catalog=Json::array();
        try{std::ifstream cache(stateRoot/L"plugin-catalog.json");Json saved;if(cache){cache>>saved;if(saved.is_array())catalog=std::move(saved);}}catch(...){}
    }
    size_t importDawPluginFolders(bool restore=false){if(restore)seenAutoPluginRoots=Json::array();std::set<std::wstring>seen,existing;for(auto&value:seenAutoPluginRoots)if(value.is_string())seen.insert(pluginPathKey(vamp::wide(value.get<std::string>())));for(auto&root:pluginRoots)existing.insert(pluginPathKey(root));size_t count=0;for(auto&folder:discoverPluginFolders()){auto key=pluginPathKey(folder.path);if(seen.insert(key).second){seenAutoPluginRoots.push_back(utf8(folder.path.wstring()));if(existing.insert(key).second){pluginRoots.push_back(folder.path);count++;}}}if(count){folderSelected[1]=(int)pluginRoots.size()-1;folderScroll[1]=std::max(0,(int)pluginRoots.size()-folderVisible);}return count;}
#ifdef __APPLE__
    fs::path chooseFolder(){return mac::chooseFolder(window);}
#else
    fs::path chooseFolder(){IFileOpenDialog*dialog=nullptr;fs::path result;if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog)))){DWORD flags=0;dialog->GetOptions(&flags);dialog->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_NOCHANGEDIR);dialog->SetTitle(ui::language?L"Выбрать папку":L"Choose Folder");if(SUCCEEDED(dialog->Show(window))){IShellItem*item=nullptr;if(SUCCEEDED(dialog->GetResult(&item))){PWSTR path=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))){result=path;CoTaskMemFree(path);}item->Release();}}dialog->Release();}return result;}
#endif
    void addBrowserFolder(bool pluginsFolder){auto path=chooseFolder();if(path.empty())return;auto&roots=pluginsFolder?pluginRoots:soundRoots;if(std::none_of(roots.begin(),roots.end(),[&](auto&p){return lower(p.lexically_normal().wstring())==lower(path.lexically_normal().wstring());}))roots.push_back(path);folderSelected[pluginsFolder?1:0]=(int)roots.size()-1;folderScroll[pluginsFolder?1:0]=std::max(0,(int)roots.size()-folderVisible);if(pluginsFolder){browserTab=2;beginCatalog();}else{browserTab=0;browserRoot=(int)soundRoots.size()-1;browserPath=path;}leftPanelVisible=true;browserVisible=true;saveSettings();refreshBrowser();}
    static std::wstring lower(std::wstring s){std::transform(s.begin(),s.end(),s.begin(),[](wchar_t c){return (wchar_t)towlower(c);});return s;}
    void refreshBrowser(){browserEntries.clear();browserSelected=-1;browserScroll=0;if(browserTab==0){if(soundRoots.empty()){InvalidateRect(window,nullptr,FALSE);return;}browserRoot=(int)clamp(browserRoot,0,soundRoots.size()-1);if(browserPath.empty())browserPath=soundRoots[browserRoot];std::error_code ec;for(fs::directory_iterator i(browserPath,fs::directory_options::skip_permission_denied,ec),end;i!=end&&!ec;i.increment(ec)){bool folder=i->is_directory(ec);auto ext=lower(i->path().extension().wstring());if(!folder&&ext!=L".wav"&&ext!=L".flac"&&ext!=L".mp3")continue;auto name=i->path().filename().wstring();if(!browserSearch.empty()&&lower(name).find(lower(browserSearch))==std::wstring::npos)continue;browserEntries.push_back({i->path(),name,folder,false});if(browserEntries.size()>=10000)break;}}
        else if(browserTab==1){for(auto&entry:nativePluginCatalog())if(entry.value("instrument",false)==(vampBrowserSub==0)&&(browserSearch.empty()||lower(vamp::wide(entry.value("name",""))+L" "+vamp::wide(entry.value("category",""))).find(lower(browserSearch))!=std::wstring::npos))browserEntries.push_back({vamp::wide(entry.value("path","")),vamp::wide(entry.value("name","")),false,false});for(auto&entry:catalog)if(entry.value("ok",false)&&entry.value("vamp",false)&&entry.value("instrument",false)==(vampBrowserSub==0)&&(browserSearch.empty()||lower(vamp::wide(entry.value("name",""))).find(lower(browserSearch))!=std::wstring::npos))browserEntries.push_back({vamp::wide(entry.value("path","")),vamp::wide(entry.value("name","")),false,entry.value("instrument",false)});}
#ifdef __APPLE__
        else if(browserTab==4){for(auto&u:audioUnits())if(u.instrument==(browserSub==0)&&(browserSearch.empty()||lower(vamp::wide(u.name)).find(lower(browserSearch))!=std::wstring::npos))browserEntries.push_back({fs::u8path(u.code),vamp::wide(u.name),false,u.instrument});}
#endif
        else for(auto&entry:catalog){if(!entry.value("ok",false)||entry.value("vamp",false)||entry.value("instrument",false)!=(browserSub==0))continue;std::wstring name=vamp::wide(entry.value("name",""))+(lower(fs::path(vamp::wide(entry.value("path",""))).extension().wstring())==L".dll"?L" [VST2]":L" [VST3]"),vendor=vamp::wide(entry.value("vendor",""));if(!browserSearch.empty()&&lower(name+L" "+vendor).find(lower(browserSearch))==std::wstring::npos)continue;browserEntries.push_back({vamp::wide(entry.value("path","")),name,false,entry.value("instrument",false)});}
        std::stable_sort(browserEntries.begin(),browserEntries.end(),[](auto&a,auto&b){if(a.folder!=b.folder)return a.folder>b.folder;return lower(a.name)<lower(b.name);});InvalidateRect(window,nullptr,FALSE);
    }
    void browserPanel(Painter&p,float panelWidth){p.fill({12,144,panelWidth-12,height-178},lineColor,10);p.fill({13,145,panelWidth-14,height-180},panel,9);const wchar_t*tabs[]={L"User Sounds",L"Vamp Plugins",L"User Plugins",L"Tracks"};int count=4;
#ifdef __APPLE__
        count=5;
#endif
        float step=(panelWidth-31)/count;
        for(int i=0;i<count;i++)button(p,i<4?tabs[i]:L"Audio Units",{23+i*step,175.f,step-4,30},BrowserTab,i==browserTab,i);
        float y=214;if(browserTab==3){projectTree(p,panelWidth,y);return;}if(browserTab==1||browserTab==2||browserTab==4){int sub=browserTab==1?vampBrowserSub:browserSub;float first=(panelWidth-39)*.5f;button(p,L"Instruments",{23,y,first,27},BrowserSub,sub==0,0);button(p,L"FX",{27+first,y,panelWidth-39-first,27},BrowserSub,sub==1,1);y+=37;}
        p.fill({23,y,panelWidth-70,27},lineColor,8);p.fill({24,y+1,panelWidth-72,25},bg,7);
        button(p,browserSearch.empty()?L"⌕ Search":L"⌕ "+browserSearch,{23,y,panelWidth-70,27},BrowserSearch);button(p,L"×",{panelWidth-39,y,27,27},BrowserClear);y+=35;
        if(browserTab==0){button(p,L"↑",{23,y,28,25},BrowserParent);button(p,browserPath.filename().empty()?L"User Sounds":browserPath.filename().wstring(),{57,y,panelWidth-106,25},BrowserRoots);button(p,L"+",{panelWidth-40,y,28,25},AddSoundFolder);y+=34;}
        else{p.text(catalogDone?ui::pluginCount((int)browserEntries.size()):d(L"Scanning ",L"Поиск ")+number(catalogScanned)+L" / "+number(catalogTotal),{25,y,panelWidth-80,24},11,muted,false,0,false);button(p,L"↻",{panelWidth-42,y,30,25},RescanCatalog);y+=33;}
        float bottom=height-154;int visible=std::max(1,(int)((bottom-y)/31));browserVisibleRows=visible;browserList={21,y,panelWidth-30,std::max(20.f,bottom-y)};browserScroll=(int)clamp(browserScroll,0,std::max(0,(int)browserEntries.size()-visible));if(browserEntries.empty()){auto empty=!browserSearch.empty()?d(L"No matches.\nTry another name.",L"Ничего не найдено.\nИзмени запрос."):
                browserTab==0?(soundRoots.empty()?d(L"Add a sound folder\nwith the + button.\n\nWAV · FLAC · MP3",L"Нажми + и добавь\nпапку со звуками.\n\nWAV · FLAC · MP3"):
                    d(L"No audio files\nin this folder.",L"В этой папке\nнет аудиофайлов.")):
                browserTab==1?d(L"Choose an instrument\nin Your Plugins.",L"Выбери инструмент\nв «Твоих плагинах»."):
                catalogDone?d(L"Scan for plug-ins\nor add a folder\nin Settings.",L"Обнови список или\nдобавь папку\nв настройках."):d(L"Scanning plug-ins",L"Поиск плагинов");
            std::wistringstream lines(empty);
            std::wstring line;
            if(uiTheme==3&&auroraLimb&&bottom-y>215&&panelWidth<=340){
                float w=panelWidth-16,h=w*.315f;
                ImageAttributes opacity;ColorMatrix m{};for(int i=0;i<5;i++)m.m[i][i]=1;
                m.m[3][3]=.21f;opacity.SetColorMatrix(&m);
                float y0=y+(bottom-y)*.57f;
                auto state=p.g.Save();p.g.SetClip(RectF(14,y0,w,h),CombineModeIntersect);
                p.g.TranslateTransform(14.f,y0+h);p.g.RotateTransform(-90.f);
                p.g.DrawImage(auroraLimb.get(),RectF(0,0,h,w),500,20,196,130,UnitPixel,&opacity);
                p.g.Restore(state);
                for(bool last:{false,true}){
                    float y1=y0+(last?h*.43f:0.f),y2=y1+h*.57f;
                    LinearGradientBrush fade(PointF(0,y1),PointF(0,y2),alpha(panel,last?0:255),alpha(panel,last?255:0));
                    p.g.FillRectangle(&fade,14.f,y1,w,y2-y1);
                }
            }
            float top=y+16;
            while(std::getline(lines,line)&&top+16<=bottom){
                p.text(line,{25,top,panelWidth-49,16},12,muted,false,0,false);
                top+=17;
            }
        }
        for(int row=0;row<visible;row++){int index=browserScroll+row;if(index>=(int)browserEntries.size())break;auto&e=browserEntries[index];Rect r{21,y+row*31,panelWidth-46,29};if(index==browserSelected)p.fill(r,alpha(crimson,35),4);ui::drawPreviewIcon(p.g,{r.x+4,r.y,22,r.h},e.folder?ui::ButtonIcon::FolderOpen:browserTab==0?ui::ButtonIcon::AudioLines:pluginIsStarred(favoritePlugins,utf8(e.path.wstring()))?ui::ButtonIcon::Star:e.instrument?ui::ButtonIcon::Piano:ui::ButtonIcon::Plug,RGB(crimson.GetR(),crimson.GetG(),crimson.GetB()));p.text(e.name,{r.x+29,r.y,r.w-34,r.h},12,index==browserSelected?textColor:blend(muted,textColor,.4f),false,0,false);addHit(BrowserItem,r,index,0,e.name);}
        navBar(p,{panelWidth-23,y,12,std::max(20.f,bottom-y)},5,browserScroll,std::max(visible,(int)browserEntries.size()),visible,true);
        button(p,L"▶ Preview",{23,height-140,36,27},BrowserPreview);button(p,L"Загрузить",{63,height-140,panelWidth-75-(browserTab==1||browserTab==2||browserTab==4?35:0),27},BrowserLoad);if(browserTab==1||browserTab==2||browserTab==4)button(p,browserSelected>=0&&browserSelected<(int)browserEntries.size()&&pluginIsStarred(favoritePlugins,utf8(browserEntries[browserSelected].path.wstring()))?L"★":L"☆",{panelWidth-43,height-140,30,27},BrowserStar);button(p,L"+",{23,height-105,panelWidth-91,26},AddTrack);button(p,d(L"Add tracks",L"Добавить дорожки"),{panelWidth-60,height-105,48,26},AddTrackCount);button(p,L"Import / MIDI ▾",{23,height-72,panelWidth-35,26},Import);
    }
    void previewSound(const std::shared_ptr<Sample>&sample,double start=0,double end=-1){if(!sample||engine.state!=1)return;engine.stopAudition();Project preview;preview.tracks.resize(1);preview.loop=false;preview.bpm=120;preview.master.volume=.65f;preview.tracks[0].volume=.85f;preview.tracks[0].sample=sample;double duration=sample->left.size()/double(sample->rate);start=clamp(start,0,duration);end=end<0?std::min(duration,start+30):clamp(end,start,duration);if(end<=start)return;preview.tracks[0].clips={{0,(end-start)*2,0,start}};preview.bars=barsForEnd((end-start)*2);auto plan=compile(preview);plan->length=(end-start)*2;engine.audition(std::move(plan));}
    void browserChoose(int index,bool load){if(index<0||index>=(int)browserEntries.size())return;browserSelected=index;auto entry=browserEntries[index];if(entry.folder){if(load){browserPath=entry.path;refreshBrowser();}return;}if(browserTab==0){try{if(load)importAudioFile(entry.path,true);else if(browserAutoPreview){LoadingOperation loading(*this,L"Loading preview",entry.path.filename().wstring());previewSound(readAudio(entry.path));}}catch(const std::exception&e){error(e.what());}}else if(load){if(selected==MasterChannel&&entry.instrument){history();appendTrack(project);select((int)project.tracks.size()-1);}loadPlugin(entry.path);}}
#ifdef __APPLE__
#include "macos/catalog_mac.inc"
#else
    void beginCatalog(){LoadingOperation loading(*this,L"Finding plugins");if(!catalogDone){notify(L"A plugin scan is already running");return;}if(catalogWorker.joinable())catalogWorker.join();importDawPluginFolders();saveSettings();std::vector<fs::path>roots=pluginRoots;for(auto&path:paths.pluginDirectories())roots.push_back(path);catalog.clear();catalogScanned=0;catalogTotal=0;catalogDone=false;catalogCancel=false;wchar_t binary[32768]{};GetModuleFileNameW(nullptr,binary,32768);auto host=fs::path(binary),directory=stateRoot,bundled=paths.binaries/L"plugins";fs::create_directories(stateRoot/L"work/catalog");catalogWorker=std::thread([this,roots,host,directory,bundled]{std::vector<fs::path>files;try{files=findPlugins(roots);}catch(...){catalogDone=true;PostMessageW(window,WM_APP+8,0,0);return;}catalogTotal=(int)files.size();for(size_t i=0;i<files.size()&&!catalogCancel;i++){auto output=directory/L"work/catalog"/(std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(i)+L".json");std::wstring command=L"\""+host.wstring()+L"\" --catalog \""+files[i].wstring()+L"\" \""+output.wstring()+L"\"";STARTUPINFOW startup{sizeof startup};startup.dwFlags=STARTF_USESHOWWINDOW;startup.wShowWindow=SW_HIDE;PROCESS_INFORMATION process{};Json result={{"path",utf8(files[i].wstring())},{"ok",false},{"name",utf8(files[i].stem().wstring())}};
                if(CreateProcessW(host.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,directory.c_str(),&startup,&process)){DWORD wait=WAIT_TIMEOUT;for(int elapsed=0;elapsed<15000&&!catalogCancel;elapsed+=100){wait=WaitForSingleObject(process.hProcess,100);if(wait!=WAIT_TIMEOUT)break;}if(wait==WAIT_TIMEOUT){TerminateProcess(process.hProcess,1);WaitForSingleObject(process.hProcess,1000);result["error"]="scan timeout";}else{DWORD exit=1;GetExitCodeProcess(process.hProcess,&exit);try{std::ifstream f(output);if(f)f>>result;else result["error"]="plugin scanner exited without a result";}catch(...){result["error"]="invalid scan result";}result["exitCode"]=exit;}CloseHandle(process.hThread);CloseHandle(process.hProcess);}std::error_code ec;fs::remove(output,ec);result["vamp"]=files[i].wstring().find(bundled.wstring()+L"\\")==0;auto data=result.dump();while(!catalogCancel&&!catalogResults.push(data))Sleep(10);PostMessageW(window,WM_APP+8,0,0);}catalogDone=true;PostMessageW(window,WM_APP+8,0,0);});}
#endif
    void drainCatalog(){std::string item;bool updated=false;while(catalogResults.pop(item)){try{catalog.push_back(Json::parse(item));catalogScanned++;updated=true;}catch(...){}}if(updated){refreshBrowser();if(pluginPickerWindow)refreshPluginPicker();}if(catalogDone&&catalogWorker.joinable()){catalogWorker.join();std::ofstream(stateRoot/L"plugin-catalog.json")<<catalog.dump(2);}}
    #include "audio_import.inc"
