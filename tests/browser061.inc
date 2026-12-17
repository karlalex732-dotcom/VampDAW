    void checkBrowser061(){
        auto require=[](bool pass,const char*reason){if(!pass)throw std::runtime_error(reason);};
        const auto oldTab=browserTab,oldSub=browserSub,oldRoot=browserRoot,oldSelected=browserSelected,
                   oldScroll=browserScroll,oldRows=browserVisibleRows,oldFocus=navigationFocus,oldPane=maximizedPane;
        const auto oldSearch=browserSearch;
        const auto oldPath=browserPath;
        const auto oldRoots=soundRoots;
        const auto oldCatalog=catalog,oldFavorites=favoritePlugins;
        const bool oldFilter=browserStarsOnly,oldVisible=browserVisible,oldLeft=leftPanelVisible,oldAuto=browserAutoPreview;
        Json room={{"path","fx/Room.vst3"},{"name","Bright Room"},{"ok",true},{"category","Reverb"},{"vendor","Test Labs"},{"ara",true}};
        Json tape={{"path","fx/Tape.dll"},{"name","Wide Tape"},{"ok",true},{"instrument",false}};
        Json synth={{"path","synth.vst"},{"name","Synth"},{"ok",true},{"instrument",true}};
        Json unit={{"path","61756678-6c706173-6170706c.plutoau"},{"name","Apple Low Pass"}};
        favoritePlugins=Json::array();
        for(auto&e:{room,synth,unit})togglePluginStar(favoritePlugins,e);
        require(cleanFavorites(favoritePlugins).size()==3,"VST2, VST3 and AU favorites persist");
        catalog=Json::array({nullptr,room,tape,synth,room});
        require(pluginPickerEntries(1,{},catalog,favoritePlugins,false,false,L"vSt3 LABS room reVerb ARA").size()==1,
                "A mixed-case search combines vendor, format, category, ARA and name regardless of order");
        require(pluginPickerEntries(2,{},catalog,favoritePlugins,true,false,L"Apple AU").size()==1,
                "Favorites preserve AU format without VST metadata");
        browserVisible=leftPanelVisible=true;maximizedPane=-1;navigationFocus=1;
        browserTab=2;browserSub=1;browserVisibleRows=1;browserStarsOnly=false;browserSearch.clear();refreshBrowser();
        require(browserEntries.size()==2,"Only valid unique FX appear in the sidebar");
        require(browserKey(VK_DOWN,false,false,false)&&browserSelected==0,"Down selects the first visible sound");
        require(browserKey(VK_DOWN,false,false,false)&&browserSelected==1&&browserScroll==1,"Keyboard selection follows the viewport");
        refreshBrowser(true);
        require(browserSelected==1&&browserScroll==1,"Refreshing the catalog preserves selection");
        browserStarsOnly=true;refreshBrowser(true);
        require(browserEntries.size()==1&&browserEntries.front().name==L"Bright Room"&&browserSelected==0,
                "Favorite filter respects category and keeps a valid cursor");
        browserTab=0;browserAutoPreview=true;browserStarsOnly=false;
        const auto dir=stateRoot/L"browser-061-fixtures";
        fs::create_directories(dir);
        for(auto name:{L"УДАР 01.wav",L"УДАР 02.wav"}){
            WaveWriter writer(dir/name,48000);
            float samples[512]{};samples[39]=.9f;
            writer.write(samples,samples,512);writer.finish();
        }
        soundRoots={dir};browserPath=dir;browserRoot=0;browserSearch=L"Wav   удар";refreshBrowser();
        require(browserEntries.size()==2,"Audio search folds Cyrillic case and accepts multiple terms");
        browserChoose(0,false);browserChoose(1,false);
        for(int i=0;i<2000&&browserJob.worker.joinable();++i){Sleep(1);finishBrowserPreview();}
        require(browserHasSound()&&browserSound->path.filename()==L"УДАР 02.wav"&&browserJob.task==0,
                "Rapid browsing discards stale asynchronous decodes and clears progress");
        require(browserShape[19]>.99f,"Preview waveform preserves a one-frame transient");
        browserChoose(0,false);cancelBrowserPreview();
        for(int i=0;i<2000&&browserJob.worker.joinable();++i){Sleep(1);finishBrowserPreview();}
        require(!browserHasSound()&&!browserPlaying&&browserJob.task==0,"Stopped preview cannot restart after decode");
        browserTab=oldTab;browserSub=oldSub;browserRoot=oldRoot;browserVisibleRows=oldRows;navigationFocus=oldFocus;
        maximizedPane=oldPane;browserSearch=oldSearch;browserPath=oldPath;soundRoots=oldRoots;
        catalog=oldCatalog;favoritePlugins=oldFavorites;browserStarsOnly=oldFilter;
        browserVisible=oldVisible;leftPanelVisible=oldLeft;browserAutoPreview=oldAuto;
        refreshBrowser();browserSelected=oldSelected;browserScroll=oldScroll;
    }
