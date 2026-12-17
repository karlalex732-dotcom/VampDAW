    // Include inside App after library_folders.inc, device_layout.inc,
    // controller_ui.inc and themes.inc. Call on a disposable App with no
    // windows or audio started and GDI+ already initialized on Windows.
    // Only the language global is restored; folder lists and paint hits are
    // deliberately replaced on this disposable instance. No explicit file I/O.
    void checkPanels608(){
        auto require=[](bool pass,const char*reason){if(!pass)throw std::runtime_error(reason);};
        struct RestoreLanguage{int old;~RestoreLanguage(){ui::language=old;}} restore{ui::language};
        require(!window&&!themeWindow&&!deviceWindow&&!aggregateWindow&&!controllerWindow,
                "Panels check requires a disposable App without windows");

        for(int count=0;count<=32;count++){
            int last=std::max(0,count-6);
            for(int offset=0;offset<=last;offset++){
                int next=folderPageOffset(offset,1,count,6),prev=folderPageOffset(offset,-1,count,6);
                require(next==std::min(last,offset+6),"Folder next page clamps at the end");
                require(prev==std::max(0,offset-6),"Folder previous page clamps at the start");
            }
        }
        auto shortPath=folderPathLines(L"abc",4);
        require(shortPath[0]==L"abc"&&shortPath[1].empty(),"Short path stays intact");
        auto empty=folderPathLines(L"",4);
        require(empty[0].empty()&&empty[1].empty(),"Empty path stays empty");
        auto exact=folderPathLines(L"abcdefgh",4);
        require(exact[0]==L"abcd"&&exact[1]==L"efgh","Two full path lines need no ellipsis");
        auto clipped=folderPathLines(L"abcdefghi",4);
        require(clipped[0]==L"abcd"&&clipped[1]==L"efg…","Truncated path has an ellipsis");
        std::wstring pair{wchar_t(0xD83D),wchar_t(0xDE80)};
        auto boundary=folderPathLines(std::wstring(L"abc")+pair+L"de",4);
        require(boundary[0]==L"abc"&&boundary[1]==pair+L"de","Path break preserves a UTF-16 pair");
        auto tail=folderPathLines(std::wstring(L"abcdef")+pair+L"x",4);
        require(tail[0]==L"abcd"&&tail[1]==L"ef…","Ellipsis does not split a UTF-16 pair");

        const auto&columns=asioColumns();
        require(columns.size()==4,"Device panel has four ASIO columns");
        for(size_t i=0;i<columns.size();i++){
            require(columns[i].w>0,"ASIO column has positive width");
            if(i)require(columns[i-1].x+columns[i-1].w<=columns[i].x,"ASIO columns do not overlap");
        }
        require(columns.back().x+columns.back().w==561,"ASIO columns fit their design width");
        auto aurora=themeFromPalette(3),roundTrip=readTheme(themeJson(aurora));
        require(aurora.colors==roundTrip.colors&&aurora.name==roundTrip.name,"Aurora palette round-trips");
        require(themeColor(themeHex(aurora.colors[3]))==aurora.colors[3],"Accent HEX round-trips");
        std::set<std::pair<int,int>> targets;int pluginTargets=0;
        for(const auto&entry:controllerTargets()){
            require(targets.insert({(int)entry.second.action,entry.second.index}).second,"Controller targets are unique");
            if(entry.second.action==ControlAction::Plugin){
                require(entry.second.index>=0&&entry.second.index<8,"Plugin target index is in range");pluginTargets++;
            }
        }
        require(targets.size()==67&&pluginTargets==8,"Controller target set contains all expected actions");
        std::vector<MidiBinding> sample={{0xb0,2,71,2,ControlAction::Plugin,3}};
        auto restored=readBindings(bindingsJson(sample));
        require(restored.size()==1&&restored[0].status==0xb0&&restored[0].channel==2&&
                restored[0].number==71&&restored[0].mode==2&&restored[0].action==ControlAction::Plugin&&restored[0].index==3,
                "Controller binding retains every field");

        soundRoots.clear();pluginRoots.clear();
        for(int i=0;i<13;i++){
            soundRoots.push_back(fs::path(L"sound")/(L"Folder"+std::to_wstring(i)));
            pluginRoots.push_back(fs::path(L"plugin")/(L"Folder"+std::to_wstring(i)));
        }
        headerHitOffset=0;folderSelected={0,0};folderScroll={6,6};
        for(int language:{0,1}){
            ui::language=language;hits.clear();navBars.clear();
            Bitmap bitmap(800,520,PixelFormat32bppPARGB);
            require(bitmap.GetLastStatus()==Ok,"Offscreen bitmap allocation");
            Graphics graphics(&bitmap);Painter painter(graphics,fonts);
            folderSettings(painter,20,20,740);
            require(navBars.size()==2&&navBars[0].id==8&&navBars[1].id==9,"Each long folder list has its own scrollbar");
            auto hitAt=[&](float x,float y)->const Hit*{
                for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->rect.contains(x,y))return &*it;
                return nullptr;
            };
            const float xs[2][2]={{309.7f,357.9f},{689.7f,737.9f}};
            for(int kind=0;kind<2;kind++)for(int direction=0;direction<2;direction++){
                const Hit*hit=hitAt(xs[kind][direction],297);
                require(hit&&hit->action==FolderPage&&hit->index==kind&&hit->extra==(direction?1:-1),
                        "Folder page hit selects the correct list and direction");
                require(folderPageOffset(6,hit->extra,13,6)==(direction?7:0),"Folder page hit moves to the correct boundary");
            }
            for(float x:{370.5f,750.5f}){
                const Hit*hit=hitAt(x,72);
                require(hit&&hit->action==NavScrollbar,"Scrollbar takes precedence over its overlapping row");
            }
        }
    }
