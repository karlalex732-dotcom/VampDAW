    std::array<int,2>folderSelected{-1,-1},folderScroll{0,0};
    std::array<Rect,2>folderLists{};int folderVisible=6,folderFocus=0;
    static std::array<std::wstring,2> folderPathLines(const std::wstring&value,size_t chars){
        std::array<std::wstring,2> lines{};size_t start=0;chars=std::max<size_t>(2,chars);
        for(int line=0;line<2&&start<value.size();line++){
            size_t end=start+std::min(chars,value.size()-start);if(line==1&&end<value.size()&&end>start)end--;
            if(end<value.size()&&end>start&&value[end-1]>=0xD800&&value[end-1]<=0xDBFF&&value[end]>=0xDC00&&value[end]<=0xDFFF)end--;
            lines[line]=value.substr(start,end-start);if(line==1&&end<value.size())lines[line]+=L"…";start=end;
        }
        return lines;
    }
    void folderSettings(Painter&p,float x,float y,float w){
        float column=(w-20)/2;folderVisible=6;
        for(int kind=0;kind<2;kind++){
            auto&roots=kind?pluginRoots:soundRoots;if(folderSelected[kind]>=(int)roots.size())folderSelected[kind]=(int)roots.size()-1;if(folderSelected[kind]<0&&!roots.empty())folderSelected[kind]=0;float xx=x+kind*(column+20);
            p.text(kind?d(L"User Plugins",L"Плагины пользователя"):d(L"User Sounds",L"Звуки пользователя"),{xx,y,column-80,28},15,textColor,true);
            p.text(number(roots.size()),{xx+column-75,y,32,28},11,muted,false,2,false);
            button(p,L"+",{xx+column-34,y,34,27},kind?AddPluginFolder:AddSoundFolder);
            folderScroll[kind]=(int)clamp(folderScroll[kind],0,std::max(0,(int)roots.size()-folderVisible));
            folderLists[kind]={xx,y+38,column,folderVisible*35.f};p.fill(folderLists[kind],bg,5);
            if(roots.empty())p.text(d(L"No folders added",L"Папки не добавлены"),{xx+12,y+108,column-24,28},12,muted,false,1,false);
            for(int row=0;row<folderVisible;row++){int index=folderScroll[kind]+row;if(index>=(int)roots.size())break;Rect r{xx+4,y+42+row*35,column-8,31};
                bool selected=index==folderSelected[kind];if(selected){p.fill(r,raised,3);p.fill({r.x,r.y+4,3,r.h-8},crimson,1);}
                auto name=roots[index].filename().wstring();if(name.empty())name=roots[index].wstring();
                p.text(name,{r.x+9,r.y+1,r.w-30,15},11,selected?textColor:blend(textColor,muted,.25f),selected,0,false);
                p.text(roots[index].wstring(),{r.x+9,r.y+16,r.w-30,14},9,muted,false,0,false);addHit(FolderSelect,r,kind,index);
            }
            if((int)roots.size()>folderVisible)navBar(p,{xx+column-15,y+42,11,folderVisible*35.f-8},8+kind,folderScroll[kind],(int)roots.size(),folderVisible,true);
            float by=y+262,available=column-20,bx=xx;float widths[]={available*.25f,available*.23f,available*.13f,available*.13f,available*.13f,available*.13f};
            const wchar_t* labels[]={L"Edit…",L"Remove",L"↑",L"↓",L"‹",L"›"};Action actions[]={FolderEdit,FolderRemove,FolderUp,FolderDown,FolderPage,FolderPage};
            for(int i=0;i<6;i++){Rect b{bx,by,widths[i],30};button(p,labels[i],b,actions[i],false,kind);if(i>=4)addHit(FolderPage,b,kind,i==4?-1:1);bx+=widths[i]+4;}
            int index=folderSelected[kind];if(index>=0&&index<(int)roots.size()){p.text(d(L"SELECTED FOLDER",L"ВЫБРАННАЯ ПАПКА"),{xx,y+302,column,19},10,muted,true,0,false);auto value=roots[index].wstring();size_t chars=(size_t)std::max(18.f,column/5.7f);auto lines=folderPathLines(value,chars);for(int line=0;line<2;line++)p.text(lines[line],{xx,y+324+line*21,column,21},10,textColor,false,0,false);}
        }
        p.text(d(L"Remove only disconnects the folder. Files stay on disk.",L"Удаление отключает папку из списка, файлы остаются на диске."),{x,y+384,w,25},10,muted,false,0,false);
        button(p,L"Rescan plugins",{x,y+420,240,32},RescanCatalog);button(p,L"Find DAW folders",{x+252,y+420,std::min(230.f,w-252),32},DiscoverPluginFolders);
    }
    static int folderPageOffset(int current,int direction,int count,int page){return (int)clamp(current+direction*page,0,std::max(0,count-page));}
    void folderAction(Action action,int kind,int row=-1){
        if(kind<0||kind>1)return;auto&roots=kind?pluginRoots:soundRoots;auto&selectedFolder=folderSelected[kind];
        if(action==FolderSelect){folderFocus=kind;selectedFolder=row;InvalidateRect(window,nullptr,FALSE);return;}
        if(action==FolderPage){folderFocus=kind;folderScroll[kind]=folderPageOffset(folderScroll[kind],row,(int)roots.size(),folderVisible);InvalidateRect(window,nullptr,FALSE);return;}
        if(selectedFolder<0||selectedFolder>=(int)roots.size()){notify(L"Select a folder in the list first");return;}
        if(action==FolderEdit){auto value=TextPrompt::show(window,ui::translate(L"Folder path"),roots[selectedFolder].wstring());if(!value)return;std::error_code ec;fs::path path=fs::absolute(fs::path(*value),ec).lexically_normal();if(!fs::is_directory(path,ec)){notify(L"Folder not found");return;}for(size_t i=0;i<roots.size();i++)if((int)i!=selectedFolder&&lower(roots[i].lexically_normal().wstring())==lower(path.lexically_normal().wstring())){notify(L"This folder is already in the list");return;}roots[selectedFolder]=path;}
        else if(action==FolderRemove){roots.erase(roots.begin()+selectedFolder);selectedFolder=std::min(selectedFolder,(int)roots.size()-1);}
        else if(action==FolderUp||action==FolderDown){int to=selectedFolder+(action==FolderUp?-1:1);if(to<0||to>=(int)roots.size())return;std::swap(roots[selectedFolder],roots[to]);selectedFolder=to;}
        if(!kind){browserRoot=(int)clamp(browserRoot,0,std::max(0,(int)soundRoots.size()-1));browserPath=soundRoots.empty()?fs::path{}:soundRoots[browserRoot];}
        folderScroll[kind]=(int)clamp(folderScroll[kind],std::max(0,selectedFolder-folderVisible+1),std::max(0,selectedFolder));saveSettings();refreshBrowser();InvalidateRect(window,nullptr,FALSE);
    }
