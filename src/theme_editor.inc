    void themeNameFromControl(){wchar_t name[65]{};GetDlgItemTextW(themeWindow,940,name,65);themeDraft.name=utf8(name);if(themeDraft.name.empty())themeDraft.name="My theme";}
    void previewTheme(){themeNameFromControl();customTheme=themeDraft;uiTheme=7;applyTheme();}
    void closeThemeEditor(bool save){if(!themeWindow)return;if(save){previewTheme();}else{uiTheme=themeBeforeIndex;customTheme=themeBefore;applyTheme();}saveSettings();closePanelWindow(themeWindow,true);}
    void themeFile(bool save){try{themeNameFromControl();auto folder=root/L"themes";fs::create_directories(folder);auto path=fileDialog(save,save?L"Pluto Theme (*.plutotheme)\0*.plutotheme\0\0":L"Pluto Theme\0*.plutotheme;*.vamptheme\0\0",L"plutotheme",folder);if(path.empty())return;if(save){std::ofstream file(path,std::ios::binary);file<<themeJson(themeDraft).dump(2);file.flush();if(!file)throw std::runtime_error("Cannot save theme file");}else{if(fs::file_size(path)>65536)throw std::runtime_error("Theme file exceeds 64 KB");Json j;std::ifstream file(path);file>>j;auto imported=readTheme(j);themeDraft=std::move(imported);SendDlgItemMessageW(themeWindow,941,CB_SETCURSEL,(WPARAM)-1,0);ui::setItemTextRaw(themeWindow,940,pluto::wide(themeDraft.name).c_str());previewTheme();}}catch(const std::exception&e){error(e.what());}}
    void chooseThemeBackdrop(){
        auto path=fileDialog(false,L"Images (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0\0",L"png",root);
        if(path.empty())return;
        auto file=path.wstring();
        auto image=std::make_unique<Bitmap>(file.c_str());
        if(image->GetLastStatus()!=Ok||!image->GetWidth()||!image->GetHeight()){
            notify(d(L"Could not open the background image",L"Не удалось открыть изображение фона"));return;
        }
        themeDraft.backdrop=utf8(file);
        previewTheme();
    }
    void pickThemeColor(int index,bool exact){if(index<0||index>=9)return;try{if(exact){auto value=TextPrompt::show(themeWindow,ui::translate(L"Color / #RRGGBB"),pluto::wide(themeHex(themeDraft.colors[index])));if(!value)return;themeDraft.colors[index]=themeColor(utf8(*value));}else{static COLORREF recent[16]{};auto c=rgbColor(themeDraft.colors[index]);CHOOSECOLORW choice{sizeof choice};choice.hwndOwner=themeWindow;choice.rgbResult=RGB(c.GetR(),c.GetG(),c.GetB());choice.lpCustColors=recent;choice.Flags=CC_RGBINIT|CC_FULLOPEN;if(!ChooseColorW(&choice))return;themeDraft.colors[index]=(GetRValue(choice.rgbResult)<<16)|(GetGValue(choice.rgbResult)<<8)|GetBValue(choice.rgbResult);}SendDlgItemMessageW(themeWindow,941,CB_SETCURSEL,(WPARAM)-1,0);previewTheme();}catch(const std::exception&e){error(e.what());}}
    void layoutThemeEditor(){
        if(!themeWindow)return;
        RECT r{};GetClientRect(themeWindow,&r);int w=r.right,h=r.bottom;
        int half=(w-56)/2;
        MoveWindow(GetDlgItem(themeWindow,940),24,75,half,30,FALSE);
        MoveWindow(GetDlgItem(themeWindow,941),32+half,75,w-56-half,150,FALSE);
        int cell=(w-64)/3;
        for(int i=0;i<9;i++)MoveWindow(GetDlgItem(themeWindow,950+i),24+(i%3)*(cell+8),140+(i/3)*78,cell,68,FALSE);
        MoveWindow(GetDlgItem(themeWindow,960),24,392,180,32,FALSE);
        MoveWindow(GetDlgItem(themeWindow,961),216,392,180,32,FALSE);
        MoveWindow(GetDlgItem(themeWindow,964),24,434,180,32,FALSE);
        MoveWindow(GetDlgItem(themeWindow,965),216,434,180,32,FALSE);
        MoveWindow(GetDlgItem(themeWindow,962),w-332,h-50,180,32,FALSE);
        MoveWindow(GetDlgItem(themeWindow,963),w-140,h-50,116,32,FALSE);
        RedrawWindow(themeWindow,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
    static LRESULT CALLBACK themeProc(HWND h,UINT msg,WPARAM w,LPARAM l){auto*a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);if(msg==WM_NCCREATE){a=(App*)((CREATESTRUCTW*)l)->lpCreateParams;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}if(!a)return DefWindowProcW(h,msg,w,l);
        if(msg==WM_CLOSE){a->closeThemeEditor(false);return 0;}if(msg==WM_ERASEBKGND)return 1;if(msg==WM_GETMINMAXINFO){((MINMAXINFO*)l)->ptMinTrackSize={720,640};return 0;}if(msg==WM_SIZE){a->layoutThemeEditor();return 0;}
        if(msg==WM_COMMAND){int id=LOWORD(w);if(id>=950&&id<=958)a->pickThemeColor(id-950,false);else if(id==941&&HIWORD(w)==CBN_SELCHANGE){int index=(int)SendDlgItemMessageW(h,941,CB_GETCURSEL,0,0);if(index>=0&&index<7){auto name=a->themeDraft.name;a->themeDraft=a->themeFromPalette(index);a->themeDraft.name=name;a->previewTheme();}}else if(id==960)a->themeFile(false);else if(id==961)a->themeFile(true);else if(id==962)a->closeThemeEditor(true);else if(id==963)a->closeThemeEditor(false);else if(id==964)a->chooseThemeBackdrop();else if(id==965){a->themeDraft.backdrop.clear();a->previewTheme();}return 0;}
        if(msg==WM_CONTEXTMENU){int id=GetDlgCtrlID((HWND)w);if(id>=950&&id<=958){a->pickThemeColor(id-950,true);return 0;}}
        if(msg==WM_DRAWITEM){
            auto*item=(DRAWITEMSTRUCT*)l;int i=(int)item->CtlID-950;
            if(i>=0&&i<9){
                Graphics g(item->hDC);Painter p(g,a->fonts);
                float x=(float)item->rcItem.left,y=(float)item->rcItem.top;
                float width=(float)(item->rcItem.right-item->rcItem.left),height=(float)(item->rcItem.bottom-item->rcItem.top);
                const auto& pal=ui::nativePalette;bool focused=(item->itemState&ODS_FOCUS)||GetFocus()==item->hwndItem;
                auto border=ui::nativeColor(focused?pal.accent:pal.line);
                auto surface=ui::nativeColor((item->itemState&ODS_SELECTED)?ui::buttonMix(pal.field,pal.accent,.14f):pal.field);
                p.fill({x,y,width,height},border,7);
                p.fill({x+1,y+1,width-2,height-2},surface,6);
                p.fill({x+10,y+10,46,height-20},ui::nativeColor(pal.line),5);
                p.fill({x+11,y+11,44,height-22},rgbColor(a->themeDraft.colors[i]),4);
                const wchar_t* en[]={L"Background",L"Panel",L"Raised surface",L"Accent",L"Secondary accent",L"Text",L"Muted text",L"Grid",L"Bar grid"};
                const wchar_t* ru[]={L"Фон",L"Панель",L"Приподнятая панель",L"Акцент",L"Второй акцент",L"Текст",L"Приглушённый текст",L"Сетка",L"Сетка тактов"};
                p.text(a->d(en[i],ru[i]),{x+66,y+10,width-76,23},11,ui::nativeColor(pal.text),true,0,false);
                p.text(pluto::wide(themeHex(a->themeDraft.colors[i])),{x+66,y+34,width-76,22},10,ui::nativeColor(pal.muted),false,0,false);
                if(focused){RECT focus=item->rcItem;focus.left+=3;focus.top+=3;focus.right-=3;focus.bottom-=3;DrawFocusRect(item->hDC,&focus);}
                return TRUE;
            }
        }
        if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORBTN){SetTextColor((HDC)w,RGB(textColor.GetR(),textColor.GetG(),textColor.GetB()));SetBkColor((HDC)w,RGB(panel.GetR(),panel.GetG(),panel.GetB()));return (LRESULT)a->themeBrush;}
        if(msg==WM_PAINT||msg==WM_PRINTCLIENT){
            WindowPaintBuffer buffer(h,msg==WM_PRINTCLIENT?(HDC)w:nullptr);Graphics g(buffer.dc);Painter p(g,a->fonts);RECT r{};GetClientRect(h,&r);
            float width=(float)r.right;float half=(width-56)/2;
            p.fill({0,0,width,(float)r.bottom},ui::nativeColor(ui::nativePalette.panel));
            p.bat(27,24,.5f,crimson);p.text(a->d(L"Theme editor",L"Редактор темы"),{48,10,width-72,28},18,textColor,true,0,false);
            p.text(a->d(L"Name",L"Название"),{24,51,half,20},11,muted,false,0,false);
            p.text(a->d(L"Base palette",L"Базовая палитра"),{32+half,51,half,20},11,muted,false,0,false);
            p.text(a->d(L"Colors",L"Цвета"),{24,112,width-48,20},11,muted,false,0,false);
            if(!a->themeDraft.backdrop.empty())p.text(fs::path(pluto::wide(a->themeDraft.backdrop)).filename().wstring(),{408,434,width-432,32},11,muted,false,0,false);
            p.text(a->d(L"Click a color to choose · right-click for HEX",L"Нажмите на цвет для выбора · правой кнопкой — HEX"),{24,480,width-48,24},11,muted,false,0,false);
            return 0;
        }
        if(msg==WM_DESTROY){if(a->themeFont)DeleteObject(a->themeFont);a->themeFont=nullptr;a->themeWindow=nullptr;return 0;}return DefWindowProcW(h,msg,w,l);
    }
    void openThemeEditor(){if(themeWindow){SetForegroundWindow(themeWindow);return;}themeBeforeIndex=uiTheme;themeBefore=customTheme;themeDraft=uiTheme==7?customTheme:themeFromPalette(uiTheme);WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=themeProc;cls.lpszClassName=L"Pluto.ThemeEditor";cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&cls);themeWindow=CreateWindowExW(WS_EX_TOOLWINDOW,cls.lpszClassName,L"Pluto / Theme Editor",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,140,80,740,655,window,nullptr,cls.hInstance,this);themeFont=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,ui::InterfaceFont);auto child=[&](int id,const wchar_t*kind,const std::wstring&text,DWORD style){HWND c=CreateWindowExW(0,kind,text.c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,100,30,themeWindow,(HMENU)(INT_PTR)id,cls.hInstance,nullptr);SendMessageW(c,WM_SETFONT,(WPARAM)themeFont,FALSE);return c;};child(940,L"EDIT",pluto::wide(themeDraft.name),ES_AUTOHSCROLL|WS_BORDER);SendDlgItemMessageW(themeWindow,940,EM_SETLIMITTEXT,64,0);auto base=child(941,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL);for(int i=0;i<7;i++)SendMessageW(base,CB_ADDSTRING,0,(LPARAM)palette(i).name);SendMessageW(base,CB_SETCURSEL,uiTheme==7?(WPARAM)-1:(WPARAM)uiTheme,0);const wchar_t* en[]={L"Background",L"Panel",L"Raised surface",L"Accent",L"Secondary accent",L"Text",L"Muted text",L"Grid",L"Bar grid"};const wchar_t* ru[]={L"Фон",L"Панель",L"Приподнятая панель",L"Акцент",L"Второй акцент",L"Текст",L"Приглушённый текст",L"Сетка",L"Сетка тактов"};for(int i=0;i<9;i++)child(950+i,L"BUTTON",d(en[i],ru[i]),BS_OWNERDRAW);child(960,L"BUTTON",ui::translate(L"Import theme…"),BS_PUSHBUTTON);child(961,L"BUTTON",ui::translate(L"Export theme…"),BS_PUSHBUTTON);child(964,L"BUTTON",d(L"Choose background",L"Выбрать фон"),BS_PUSHBUTTON);child(965,L"BUTTON",d(L"Default background",L"Стандартный фон"),BS_PUSHBUTTON);child(962,L"BUTTON",ui::translate(L"Save theme"),BS_DEFPUSHBUTTON);child(963,L"BUTTON",ui::translate(L"Cancel"),BS_PUSHBUTTON);layoutThemeEditor();BOOL dark=TRUE;DwmSetWindowAttribute(themeWindow,20,&dark,sizeof dark);ui::styleNativePanel(themeWindow);ShowWindow(themeWindow,SW_SHOW);SetFocus(GetDlgItem(themeWindow,940));}
