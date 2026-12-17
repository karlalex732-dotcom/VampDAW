    // One directory of the existing menu commands, production tools and live project.
    // Rebuild only on opening or changing the query, never on a playback repaint.
    enum class QuickKind { Command, Production, Track, Marker };
    struct QuickEntry {
        QuickKind kind;
        int id;
        std::wstring name,group,key,words;
        ui::ButtonIcon symbol;
    };
    bool quickOpen=false;
    int quickIndex=0,quickTop=0;
    static constexpr int quickRows=9;
    Rect quickBox{};
    std::wstring quickQuery;
    std::vector<QuickEntry> quickList;
    std::vector<int> quickResults;
    std::vector<std::pair<QuickKind,int>> quickRecent;
    uint64_t quickGeneration=0;
    static std::wstring quickFold(std::wstring text){
        for(auto& c:text){
            if(c>=L'А'&&c<=L'Я')c+=L'а'-L'А';
            if(c==L'ё'||c==L'Ё')c=L'е';
            if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';
            if(c==L'-'||c==L'–'||c==L'/'||c==L'_')c=L' ';
        }
        return text;
    }
    void quickFilter(){
        quickIndex=quickTop=0;
        quickResults.clear();
        std::wistringstream stream(quickFold(quickQuery));
        std::vector<std::wstring> terms;
        for(std::wstring word;stream>>word;)terms.push_back(word);
        std::vector<std::pair<int,int>> ranked;
        for(int i=0;i<int(quickList.size());i++){
            auto&e=quickList[i];
            int score=0;bool matches=true;
            for(auto&word:terms){
                const auto at=e.words.find(word);
                if(at==e.words.npos){matches=false;break;}
                score+=at==0?(word.size()==e.name.size()?100:55):at<e.name.size()?30:5;
            }
            if(!matches)continue;
            auto last=std::find(quickRecent.begin(),quickRecent.end(),std::make_pair(e.kind,e.id));
            if(last!=quickRecent.end())score+=int(quickRecent.end()-last);
            ranked.emplace_back(-score,i);
        }
        std::sort(ranked.begin(),ranked.end());
        for(auto&item:ranked)quickResults.push_back(item.second);
        InvalidateRect(window,nullptr,FALSE);
    }
    void openQuickFind(){
        if(editGesture||recording||audioRecording||exportBusy||exportSettingsOpen||settingsOpen||deskOpen||
           generatorOpen||colorPaletteOpen||projectImporter.busy||warpBusy||sampleBusy)return;
        using I=ui::ButtonIcon;
        introDismissed=true;openMenu=-1;quickOpen=true;quickQuery.clear();quickList.clear();
        quickGeneration=importGeneration;hoverVisible=false;hoverTool=-1;buttonPointerDown=false;
        auto add=[&](QuickKind kind,int id,std::wstring name,std::wstring group,std::wstring key,I icon,std::wstring extra=L""){
            auto words=quickFold(name+L" "+extra+L" "+group+L" "+key);
            quickList.push_back({kind,id,name,group,ui::displayKeys(key),std::move(words),icon});
        };
        const I symbols[]={I::FolderOpen,I::Pencil,I::Plug,I::Music2,I::Grid3x3,I::Settings,I::Sparkles,I::Library};
        std::set<int> used;
        // Put frequent, non-destructive destinations first.
        for(int group:{4,6,0,3,2,5,1,7})for(const auto& item:commandsFor(group)){
            if(item.id==109||item.id==12||item.id==17||item.id==18||!used.insert(item.id).second)continue;
            const auto* caption=ui::exactCaption(item.text);
            std::wstring aliases=caption?std::wstring(caption->en)+L" "+caption->ru:item.text;
            if(item.id==40)aliases+=L" arrange timeline плейлист";
            if(item.id==41)aliases+=L" piano roll миди ноты";
            if(item.id==43)aliases+=L" mixing mixer mix микшер сведение";
            if(item.id==5)aliases+=L" bounce render mp3 wav flac рендер";
            if(item.id==85)aliases+=L" envelope automation огибающая";
            add(QuickKind::Command,item.id,ui::actionCaption(ui::translate(item.text)),menuTitle(group),item.shortcut,symbols[group],aliases);
        }
        for(int i=1;i<=20;i++){
#ifndef __APPLE__
            if(i==15)continue;
#endif
            add(QuickKind::Production,i,toolName(i),d(L"Production",L"Создание музыки"),L"",I::Sparkles,
                toolName(i,0)+L" "+toolName(i,1)+(i==20?L" LUFS mastering мастеринг":L""));
        }
        for(int i=0;i<int(project.tracks.size());i++)
            add(QuickKind::Track,i,pluto::wide(channel(i).name),d(L"Track ",L"Дорожка ")+number(i+1),L"",I::AudioLines,L"track дорожка "+number(i+1));
        for(int i=0;i<int(project.markers.size());i++)
            add(QuickKind::Marker,i,pluto::wide(project.markers[i].name),d(L"Marker ",L"Маркер ")+number(i+1),L"",I::ListMusic,L"marker маркер");
        quickFilter();syncStemPanel();SetFocus(window);
    }
    void closeQuickFind(){
        quickOpen=false;quickList.clear();quickResults.clear();quickQuery.clear();hits.clear();
        hoverVisible=false;hoverTool=-1;syncStemPanel();InvalidateRect(window,nullptr,FALSE);
    }
    void quickRun(){
        if(quickIndex<0||quickIndex>=int(quickResults.size()))return;
        auto choice=quickList[quickResults[quickIndex]];
        closeQuickFind();
        if(quickGeneration!=importGeneration||recording||audioRecording||exportBusy)return;
        if(choice.kind==QuickKind::Command||choice.kind==QuickKind::Production){
            auto item=std::make_pair(choice.kind,choice.id);
            quickRecent.erase(std::remove(quickRecent.begin(),quickRecent.end(),item),quickRecent.end());
            quickRecent.insert(quickRecent.begin(),item);if(quickRecent.size()>6)quickRecent.pop_back();
        }
        switch(choice.kind){
        case QuickKind::Command:runCommand(choice.id);break;
        case QuickKind::Production:runCommand(108);if(deskOpen)selectTool(choice.id);break;
        case QuickKind::Track:
            if(choice.id<int(project.tracks.size())){
                showEditor(mode==3?3:0);select(choice.id);playlistTracksFocused=false;
                playlistSelectedTracks.clear();pendingRevealTrack=choice.id;
            }
            break;
        case QuickKind::Marker:
            if(choice.id<int(project.markers.size())){
                showEditor(0);const double at=project.markers[choice.id].beat;
                engine.seek=at;editCursorBeat=at;selectPlaylistMarker(choice.id);
                viewStart=clamp(at-visibleBars*.6,0,std::max(0.,project.bars*4.-visibleBars*4));
            }
            break;
        }
    }
    void quickStep(int delta){
        if(quickResults.empty())return;
        quickIndex=std::clamp(quickIndex+delta,0,int(quickResults.size())-1);
        quickTop=std::clamp(quickTop,std::max(0,quickIndex-quickRows+1),quickIndex);
        InvalidateRect(window,nullptr,FALSE);
    }
    void quickType(wchar_t c){
        if(c<32||c==127||c>=0xf700&&c<=0xf8ff||quickQuery.size()>=60)return;
        quickQuery.push_back(c);quickFilter();
    }
    bool quickKey(UINT k){
        const bool ctrl=GetKeyState(VK_CONTROL)&0x8000;
        if(!quickOpen){
            if(k!='K'||!ctrl||(GetKeyState(VK_MENU)&0x8000)||(GetKeyState(VK_SHIFT)&0x8000))return false;
            openQuickFind();return quickOpen;
        }
        if(k==VK_ESCAPE||k==VK_F12||(ctrl&&k=='K'))closeQuickFind();
        else if(k==VK_RETURN)quickRun();
        else if(k==VK_DOWN||k==VK_UP)quickStep(k==VK_UP?-1:1);
        else if(k==VK_PRIOR||k==VK_NEXT)quickStep(k==VK_PRIOR?-quickRows:quickRows);
        else if(k==VK_HOME||k==VK_END)quickStep(k==VK_HOME?-int(quickList.size()):int(quickList.size()));
        else if(k==VK_BACK){
            if(ctrl)quickQuery.clear();else if(!quickQuery.empty())quickQuery.pop_back();
            quickFilter();
        }
#ifdef __APPLE__
        // SWELL dispatches keyDown without a subsequent Windows WM_CHAR message.
        else if(!ctrl){
            NSEvent* event=NSApp.currentEvent;
            if(event&&event.type==NSEventTypeKeyDown&&event.characters.length&&event.characters.UTF8String){
                auto characters=pluto::wide(event.characters.UTF8String);
                for(wchar_t c:characters)quickType(c);
            }
        }
#endif
        return true;
    }
    void quickHover(float x,float y){
        for(const auto&h:hits)if(h.action==QuickItem&&h.rect.contains(x,y)&&h.index!=quickIndex){
            quickIndex=h.index;InvalidateRect(window,nullptr,FALSE);break;
        }
    }
    void quickClick(float x,float y,bool right){
        if(right||!quickBox.contains(x,y)){closeQuickFind();return;}
        for(auto h:hits)if(h.rect.contains(x,y)){
            if(h.action==QuickFind)closeQuickFind();
            else if(h.action==QuickItem){quickIndex=h.index;quickRun();}
            return;
        }
    }
    void quickOverlay(Painter&p){
        if(quickGeneration!=importGeneration){closeQuickFind();return;}
        hits.clear();navBars.clear();
        float w=std::min(712.f,width-54),h=std::clamp(int(quickResults.size()),2,quickRows)*42.f+125;
        quickBox={std::round((width-w)*.5f),std::round((height-workspaceTop()-(quickRows*42.f+125))*.43f),w,h};
        auto r=quickBox;float x=r.x,y=r.y;
        p.fill({0,-workspaceTop(),width,height+workspaceTop()},Color(163,1,5,13));
        glassCard(p,r,crimson);
        ui::drawPreviewIcon(p.g,{x+18,y+13,32,36},ui::ButtonIcon::Search,RGB(crimson.GetR(),crimson.GetG(),crimson.GetB()),23);
        auto display=quickQuery;
        while(!display.empty()&&p.labelWidth(display,18)>w-166)display.erase(display.begin());
        p.text(display.empty()?d(L"Find a command, track or marker",L"Найти команду, дорожку или маркер"):display,{x+58,y+10,w-154,42},18,display.empty()?muted:textColor,false,0,false);
        if(!display.empty()){float cx=x+61+p.labelWidth(display,18);p.line(cx,y+22,cx,y+41,crimson,1.3f);}
        p.text(L"Esc",{x+w-70,y+17,51,28},12,muted,false,1,false);addHit(QuickFind,{x+w-75,y+10,60,44});
        p.line(x+17,y+61,x+w-17,y+61,lineColor);
        for(int row=0;row<quickRows&&row+quickTop<int(quickResults.size());row++){
            int n=quickTop+row;const auto&e=quickList[quickResults[n]];
            Rect b{x+12,y+73+42*row,w-24,40};
            bool on=n==quickIndex;
            auto tone=e.kind==QuickKind::Track?trackColor(e.id):e.kind==QuickKind::Production?colors[1]:crimson;
            if(on){p.fill(b,blend(panel,tone,.14f),8);p.fill({b.x,b.y+9,3,22},tone,1);}
            auto ink=on||e.kind==QuickKind::Track?tone:muted;
            ui::drawPreviewIcon(p.g,{b.x+10,b.y+6,30,28},e.symbol,RGB(ink.GetR(),ink.GetG(),ink.GetB()),18);
            p.text(e.name,{b.x+50,b.y,b.w-320,b.h},14,textColor,on,0,false);
            p.text(e.group,{b.x+b.w-261,b.y,127,b.h},12,on?tone:muted,false,2,false);
            if(!e.key.empty()){
                p.fill({b.x+b.w-121,b.y+8,108,24},alpha(bg,170),5);
                p.text(e.key,{b.x+b.w-121,b.y+8,108,24},11,textColor,false,1,false);
            }
            addHit(QuickItem,b,n);
        }
        if(quickResults.empty())p.text(d(L"No matches. Try a shorter search.",L"Совпадений нет. Сократи запрос."),{x,y+71,w,80},16,muted,false,1,false);
        p.line(x+18,y+h-48,x+w-18,y+h-48,lineColor);
        p.text(d(L"↑ ↓   Navigate          Enter   Open          Esc   Close",L"↑ ↓   Выбор          Enter   Открыть          Esc   Закрыть"),{x+25,y+h-46,w-160,44},12,muted,false,0,false);
        p.text(number(quickResults.empty()?0:quickIndex+1)+L" / "+number(quickResults.size()),{x+w-133,y+h-46,105,44},12,crimson,true,2,false);
    }
