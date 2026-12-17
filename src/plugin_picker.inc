    HWND pluginPickerWindow=nullptr;int pluginPickerTab=0,pluginPickerTrack=0;bool pluginPickerInstruments=false,pluginPickerAraOnly=false;std::vector<Json>pluginPickerRows;HFONT pluginPickerFont=nullptr;HBRUSH pluginPickerBrush=nullptr;
    Json favoritePlugins=Json::array();
    void drawPluginPickerRow(const DRAWITEMSTRUCT&item){
        auto&palette=ui::nativePalette;Graphics graphics(item.hDC);Painter p(graphics,fonts);Rect row{(float)item.rcItem.left,(float)item.rcItem.top,(float)(item.rcItem.right-item.rcItem.left),(float)(item.rcItem.bottom-item.rcItem.top)};bool active=item.itemState&ODS_SELECTED;auto fill=ui::nativeColor(active?ui::buttonMix(palette.field,palette.accent,.14f):palette.field);p.fill(row,fill);
        if(item.itemID>=pluginPickerRows.size())return;auto&e=pluginPickerRows[item.itemID];auto ink=ui::nativeColor(palette.text),quiet=ui::nativeColor(palette.muted),accent=ui::nativeColor(palette.accent);if(active)p.fill({row.x,row.y+6,2,row.h-12},accent,1);
        const auto format=libraryPluginFormat(e);
        const auto category=vamp::wide(e.value("category","")),vendor=vamp::wide(e.value("vendor",""));
        auto meta=ui::translate(e.value("instrument",false)?L"Instrument":L"FX");
        if(!category.empty()&&category!=L"Fx"&&category!=L"Instrument"&&category!=meta)meta+=L"  ·  "+category;
        if(!vendor.empty())meta+=L"  ·  "+vendor;
        Rect tile{row.x+8,row.y+7,32,32};p.fill(tile,alpha(active?accent:quiet,25),7);
        ui::drawPreviewIcon(graphics,tile.f(),e.value("instrument",false)?ui::ButtonIcon::Piano:ui::ButtonIcon::SlidersHorizontal,
                            active?palette.accent:palette.muted,18);
        p.text(vamp::wide(e.value("name","")),{row.x+51,row.y+2,row.w-207,23},14,ink,true,0,false);
        p.text(meta,{row.x+51,row.y+24,row.w-207,17},11,quiet,false,0,false);
        Rect badge{row.x+row.w-96,row.y+12,49,22};
        p.fill(badge,alpha(quiet,24),5);p.text(format,badge,10,active?ink:quiet,false,1,false);
        if(e.value("ara",false)){
            badge.x-=54;
            p.fill(badge,alpha(accent,25),5);p.text(L"ARA",badge,10,accent,false,1,false);
        }
        if(pickerStarSet.count(favoriteKey(e.value("path",""))))
            ui::drawPreviewIcon(graphics,{row.x+row.w-35,row.y+10,22,26},ui::ButtonIcon::Star,RGB(255,203,118),17);
    }
    void changePluginStar(Json entry){
        togglePluginStar(favoritePlugins,std::move(entry));saveSettings();
        if(pluginPickerWindow)refreshPluginPicker();
        if(browserTab==1||browserTab==2||browserTab==4)refreshBrowser(true);
        InvalidateRect(window,nullptr,FALSE);
    }
    Json browserPluginEntry(int index){auto&e=browserEntries.at(index);return{{"path",utf8(e.path.wstring())},{"name",utf8(e.name)},{"instrument",e.instrument},{"vamp",browserTab==1}};}
    void browserFavoriteMenu(int index){if(browserTab==0||browserTab==3||index<0||index>=(int)browserEntries.size())return;browserSelected=index;auto entry=browserPluginEntry(index);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,pluginIsStarred(favoritePlugins,entry.value("path",""))?L"Remove from Starred":L"Add to Starred");POINT pt;GetCursorPos(&pt);int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);if(id==1)changePluginStar(entry);}
    std::set<std::wstring> pickerStarSet;
    void layoutPluginPicker(){
        if(!pluginPickerWindow)return;
        RECT r;GetClientRect(pluginPickerWindow,&r);
        const int w=r.right,h=r.bottom;
        auto move=[&](int id,int x,int y,int width,int height){
            MoveWindow(GetDlgItem(pluginPickerWindow,id),x,y,std::max(1,width),height,TRUE);
        };
        for(int i=0;i<3;i++){
            int left=20+i*(w-32)/3,right=20+(i+1)*(w-32)/3-8;
            move(201+i,left,20,right-left,34);
        }
        move(204,20,66,w-83,32);move(211,w-55,66,35,32);
        move(205,20,110,w-40,std::max(60,h-222));move(210,20,h-102,w-40,25);
        move(206,20,h-60,148,36);move(207,178,h-60,135,36);
        move(208,w-260,h-60,110,36);move(209,w-140,h-60,120,36);
    }
    void pickerStarCaption(){
        int row=int(SendDlgItemMessageW(pluginPickerWindow,205,LB_GETCURSEL,0,0));
        bool active=row>=0&&row<int(pluginPickerRows.size())&&
            pickerStarSet.count(favoriteKey(pluginPickerRows[row].value("path","")));
        auto star=GetDlgItem(pluginPickerWindow,206);
        if(active)SetPropW(star,L"Vamp.Selected",(HANDLE)1);
        else RemovePropW(star,L"Vamp.Selected");
        auto caption=active?d(L"★  Saved",L"★  В избранном"):d(L"☆  Favorite",L"☆  В избранное");
        ui::setItemTextRaw(pluginPickerWindow,206,caption.c_str());
        InvalidateRect(star,nullptr,FALSE);
    }
    void refreshPluginPicker(bool reset=false){
        if(!pluginPickerWindow)return;
        auto list=GetDlgItem(pluginPickerWindow,205);
        int selectedRow=reset?-1:int(SendMessageW(list,LB_GETCURSEL,0,0));
        std::wstring previous=selectedRow>=0&&selectedRow<int(pluginPickerRows.size())?
            favoriteKey(pluginPickerRows[selectedRow].value("path","")):L"";
        wchar_t search[512]{};GetDlgItemTextW(pluginPickerWindow,204,search,512);
        pluginPickerRows=pluginPickerEntries(pluginPickerTab,nativePluginCatalog(),catalog,
            favoritePlugins,pluginPickerTrack==MasterChannel,pluginPickerInstruments,search);
        if(pluginPickerAraOnly)pluginPickerRows.erase(std::remove_if(pluginPickerRows.begin(),pluginPickerRows.end(),
            [](auto&e){return !e.value("ara",false);}),pluginPickerRows.end());
        pickerStarSet.clear();
        for(auto&e:favoritePlugins)if(libraryPluginValid(e))pickerStarSet.insert(favoriteKey(e.value("path","")));
        SendMessageW(list,WM_SETREDRAW,FALSE,0);
        SendMessageW(list,LB_RESETCONTENT,0,0);
        int row=0,restore=-1;
        for(auto&e:pluginPickerRows){
            auto key=favoriteKey(e.value("path",""));
            auto text=(pickerStarSet.count(key)?L"★  ":L"☆  ")+vamp::wide(e.value("name",""))+
                L"  ["+libraryPluginFormat(e)+(e.value("ara",false)?L" · ARA]   /   ":L"]   /   ")+
                ui::translate(e.value("instrument",false)?L"Instrument":L"FX");
            ui::sendRaw(list,LB_ADDSTRING,0,(LPARAM)text.c_str());
            if(key==previous)restore=row;
            row++;
        }
        if(!pluginPickerRows.empty())SendMessageW(list,LB_SETCURSEL,
            restore>=0?restore:std::clamp(selectedRow,0,int(pluginPickerRows.size())-1),0);
        SendMessageW(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,nullptr,TRUE);pickerStarCaption();
        const wchar_t*tabs[]={L"Pluto",L"User Plugins",L"Starred"};
        for(int i=0;i<3;i++){
            SetDlgItemTextW(pluginPickerWindow,201+i,tabs[i]);
            auto tab=GetDlgItem(pluginPickerWindow,201+i);
            if(i==pluginPickerTab)SetPropW(tab,L"Vamp.Selected",(HANDLE)1);
            else RemovePropW(tab,L"Vamp.Selected");
            InvalidateRect(tab,nullptr,FALSE);
        }
        auto status=ui::pluginCount((int)pluginPickerRows.size())+
            d(L"   ·   Search by name, maker, format or category",L"   ·   Поиск по названию, производителю, формату или категории");
        if(pluginPickerRows.empty()){
            if(*search)status=d(L"No matches. Try fewer words or clear the search.",L"Совпадений нет. Сократи запрос или очисти поиск.");
            else if(pluginPickerAraOnly)status=ui::translate(L"No ARA editors found. Rescan User plugins or choose an ARA VST3 file.");
            else status=ui::translate(pluginPickerTab==2?L"No favorites in this category. Star a plugin in Vamp or User.":L"No plugins found. Search User plugins with Rescan.");
        }
        ui::setItemTextRaw(pluginPickerWindow,210,status.c_str());
    }
    bool pickerKey(MSG&message){
        if(message.message!=WM_KEYDOWN)return false;
        auto key=message.wParam;
        auto field=GetDlgItem(pluginPickerWindow,204),list=GetDlgItem(pluginPickerWindow,205);
        bool control=(GetKeyState(VK_CONTROL)&0x8000)!=0;
        if(control&&key=='F'){
            SetFocus(field);SendMessageW(field,EM_SETSEL,0,-1);return true;
        }
        if(control&&key>='1'&&key<='3'){
            pluginPickerTab=int(key-'1');refreshPluginPicker(true);return true;
        }
        if(message.hwnd==field&&(key==VK_DOWN||key==VK_UP)&&!control){
            int row=int(SendMessageW(list,LB_GETCURSEL,0,0));
            if(!pluginPickerRows.empty()){
                int next=std::clamp(row+(key==VK_DOWN?1:-1),0,int(pluginPickerRows.size())-1);
                SendMessageW(list,LB_SETCURSEL,next,0);pickerStarCaption();
            }
            return true;
        }
        if(key==VK_RETURN&&message.hwnd!=list&&message.hwnd!=field){
            int id=GetDlgCtrlID(message.hwnd);
            if(id<201||id>211)return false;
            SendMessageW(pluginPickerWindow,WM_COMMAND,id,(LPARAM)message.hwnd);return true;
        }
        return false;
    }
    void pickerToggleStar(){int row=(int)SendDlgItemMessageW(pluginPickerWindow,205,LB_GETCURSEL,0,0);if(row>=0&&row<(int)pluginPickerRows.size())changePluginStar(pluginPickerRows[row]);}
    void pickerLoadPlugin(){int row=(int)SendDlgItemMessageW(pluginPickerWindow,205,LB_GETCURSEL,0,0);if(row<0||row>=(int)pluginPickerRows.size())return;auto entry=pluginPickerRows[row];if(pluginPickerTrack!=MasterChannel&&pluginPickerTrack>=(int)project.tracks.size()){notify(L"The target channel no longer exists");return;}select(pluginPickerTrack);closePanelWindow(pluginPickerWindow);loadPlugin(vamp::wide(entry.value("path","")),pluginPickerAraOnly);}
    static LRESULT CALLBACK pluginPickerProc(HWND h,UINT message,WPARAM w,LPARAM l){auto*a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);if(message==WM_NCCREATE){a=(App*)((CREATESTRUCTW*)l)->lpCreateParams;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}if(!a)return DefWindowProcW(h,message,w,l);switch(message){
        case WM_SIZE:a->layoutPluginPicker();return 0;case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize={680,480};return 0;
        case WM_MEASUREITEM:{auto*m=(MEASUREITEMSTRUCT*)l;if(m->CtlID==205){m->itemHeight=46;return TRUE;}break;}
        case WM_DRAWITEM:{auto*d=(DRAWITEMSTRUCT*)l;if(d->CtlID==205){a->drawPluginPickerRow(*d);return TRUE;}break;}
        case WM_CTLCOLORLISTBOX:case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:SetBkColor((HDC)w,ui::nativePalette.field);SetTextColor((HDC)w,ui::nativePalette.text);return(LRESULT)ui::fieldBrush.get(ui::nativePalette.field);
        case WM_ERASEBKGND:{RECT r{};GetClientRect(h,&r);FillRect((HDC)w,&r,ui::panelBrush.get(ui::nativePalette.panel));return 1;}
        case WM_PAINT:{WindowPaintBuffer buffer(h);RECT r{};GetClientRect(h,&r);FillRect(buffer.dc,&r,ui::panelBrush.get(ui::nativePalette.panel));return 0;}
        case WM_COMMAND:{int id=LOWORD(w),code=HIWORD(w);if(id>=201&&id<=203){a->pluginPickerTab=id-201;a->refreshPluginPicker(true);}if(id==204&&code==EN_CHANGE)a->refreshPluginPicker(true);if(id==205&&code==LBN_SELCHANGE)a->pickerStarCaption();if(id==211){SetDlgItemTextW(h,204,L"");a->refreshPluginPicker(true);SetFocus(GetDlgItem(h,204));}if(id==206)a->pickerToggleStar();if(id==207){auto path=a->fileDialog(false,L"VST2 / VST3 (*.dll;*.vst3)\0*.dll;*.vst3\0\0",L"vst3",a->paths.pluginDirectories().front());if(!path.empty()){a->select(a->pluginPickerTrack);closePanelWindow(h);a->loadPlugin(path,a->pluginPickerAraOnly);}}if(id==208)a->beginCatalog();if(id==209||(id==205&&code==LBN_DBLCLK))a->pickerLoadPlugin();return 0;}
        case WM_CONTEXTMENU:if((HWND)w==GetDlgItem(h,205)){POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};if(pt.x!=-1){ScreenToClient((HWND)w,&pt);DWORD hit=(DWORD)SendMessageW((HWND)w,LB_ITEMFROMPOINT,0,MAKELPARAM(pt.x,pt.y));if(HIWORD(hit))return 0;SendMessageW((HWND)w,LB_SETCURSEL,LOWORD(hit),0);}a->pickerToggleStar();return 0;}break;
        case WM_CLOSE:closePanelWindow(h);return 0;case WM_DESTROY:if(a->pluginPickerBrush)DeleteObject(a->pluginPickerBrush);a->pluginPickerBrush=nullptr;if(a->pluginPickerFont)DeleteObject(a->pluginPickerFont);a->pluginPickerFont=nullptr;a->pluginPickerWindow=nullptr;return 0;
    }return DefWindowProcW(h,message,w,l);}
    void openPluginPicker(bool instruments=false,bool araOnly=false,bool show=true){pluginPickerTrack=selected;pluginPickerInstruments=instruments;pluginPickerAraOnly=araOnly;if(instruments||araOnly)pluginPickerTab=1;if(!pluginPickerWindow){static bool registered=false;if(!registered){WNDCLASSW c{};c.lpfnWndProc=pluginPickerProc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"VampDAW.PluginPicker";c.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&c);registered=true;}pluginPickerWindow=CreateWindowExW(0,L"VampDAW.PluginPicker",L"VampDAW / Plugins",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,780,620,window,nullptr,GetModuleHandleW(nullptr),this);pluginPickerBrush=CreateSolidBrush(RGB(28,23,36));pluginPickerFont=CreateFontW(-14,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,ui::InterfaceFont);auto control=[&](const wchar_t*cls,const wchar_t*label,DWORD style,int id){auto c=CreateWindowExW(0,cls,label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,1,1,pluginPickerWindow,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);SendMessageW(c,WM_SETFONT,(WPARAM)pluginPickerFont,TRUE);};control(L"BUTTON",L"Pluto",BS_PUSHBUTTON,201);control(L"BUTTON",L"User Plugins",BS_PUSHBUTTON,202);control(L"BUTTON",L"Starred",BS_PUSHBUTTON,203);control(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,204);auto cue=ui::translate(L"Search plugins…");SendDlgItemMessageW(pluginPickerWindow,204,EM_SETCUEBANNER,TRUE,(LPARAM)cue.c_str());control(L"BUTTON",L"×",BS_PUSHBUTTON,211);control(L"LISTBOX",L"",WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS,205);control(L"BUTTON",L"☆ Star",BS_PUSHBUTTON,206);control(L"BUTTON",L"Choose VST…",BS_PUSHBUTTON,207);control(L"BUTTON",L"Rescan",BS_PUSHBUTTON,208);control(L"BUTTON",L"Load",BS_DEFPUSHBUTTON,209);control(L"STATIC",L"",SS_LEFT,210);BOOL dark=TRUE;DwmSetWindowAttribute(pluginPickerWindow,20,&dark,sizeof dark);ui::styleNativePanel(pluginPickerWindow);layoutPluginPicker();}auto title=araOnly?L"ARA editors / VampDAW":pluginPickerTrack==MasterChannel?L"Master FX / VampDAW":instruments?L"Instruments / VampDAW":L"Plugins / VampDAW";SetWindowTextW(pluginPickerWindow,title);refreshPluginPicker();RECT owner;GetWindowRect(window,&owner);MONITORINFO monitor{sizeof monitor};GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor);auto area=monitor.rcWork;RECT picker;GetWindowRect(pluginPickerWindow,&picker);int pw=std::min(picker.right-picker.left,area.right-area.left),ph=std::min(picker.bottom-picker.top,area.bottom-area.top);int px=(int)clamp(owner.left+(owner.right-owner.left-pw)/2,area.left,area.right-pw),py=(int)clamp(owner.top+(owner.bottom-owner.top-ph)/2,area.top,area.bottom-ph);SetWindowPos(pluginPickerWindow,nullptr,px,py,pw,ph,SWP_NOZORDER|SWP_NOACTIVATE);layoutPluginPicker();if(show){ShowWindow(pluginPickerWindow,SW_SHOW);SetForegroundWindow(pluginPickerWindow);SetFocus(GetDlgItem(pluginPickerWindow,204));SendDlgItemMessageW(pluginPickerWindow,204,EM_SETSEL,0,-1);}}
