    struct Palette{const wchar_t*name;Color background,panel,accent,secondary;};
    Palette palette(int index)const{switch(index){
        case 1:return{L"Nebula",Color(255,16,13,25),Color(255,28,22,41),Color(255,177,118,239),Color(255,221,134,182)};
        case 2:return{L"Deep Space",Color(255,9,11,14),Color(255,19,23,28),Color(255,184,193,211),Color(255,159,65,92)};
        case 3:return{L"Aurora",Color(255,6,14,30),Color(255,16,28,52),Color(255,110,245,222),Color(255,190,145,255)};
        case 4:return{L"Solar Flare",Color(255,19,16,12),Color(255,33,27,22),Color(255,218,170,93),Color(255,164,77,104)};
        case 5:return{L"Europa",Color(255,11,17,25),Color(255,21,29,41),Color(255,118,180,224),Color(255,178,133,211)};
        case 6:return{L"Supernova",Color(255,24,9,17),Color(255,41,18,30),Color(255,239,99,139),Color(255,199,149,102)};
        default:return{L"Pluto",Color(255,7,10,22),Color(255,14,20,39),Color(255,103,206,244),Color(255,157,129,247)};
    }}
    static Color blend(Color a,Color b,float amount){return Color(255,(BYTE)(a.GetR()+(b.GetR()-a.GetR())*amount),(BYTE)(a.GetG()+(b.GetG()-a.GetG())*amount),(BYTE)(a.GetB()+(b.GetB()-a.GetB())*amount));}
    ThemeData customTheme,themeDraft,themeBefore;int themeBeforeIndex=0;HWND themeWindow=nullptr;HFONT themeFont=nullptr;HBRUSH themeBrush=nullptr;
    static Color rgbColor(uint32_t value){return Color(255,(BYTE)(value>>16),(BYTE)(value>>8),(BYTE)value);}
    static uint32_t colorRgb(Color value){return (value.GetR()<<16)|(value.GetG()<<8)|value.GetB();}
    ThemeData themeFromPalette(int index){auto t=palette(index);ThemeData d;d.name=utf8(t.name);
        if(index==3){d.colors={0x060e1e,0x101c34,0x182a46,0x6ef5de,0xbe91ff,0xf0f8ff,0x9eb9da,0x2b4461,0x446184};return d;}
        d.colors={colorRgb(t.background),colorRgb(t.panel),colorRgb(blend(t.panel,t.accent,.08f)),colorRgb(t.accent),colorRgb(t.secondary),colorRgb(blend(Color(255,241,234,244),t.accent,.04f)),colorRgb(blend(Color(255,143,138,154),t.accent,.10f)),colorRgb(blend(t.panel,t.accent,.18f)),colorRgb(blend(t.panel,t.accent,.30f))};return d;}
    void applyTheme(){auto d=uiTheme==7?customTheme:themeFromPalette(uiTheme);
        if(d.backdrop!=loadedBackdrop){
            loadedBackdrop=d.backdrop;customBackdrop.reset();
            if(!d.backdrop.empty()){
                auto file=vamp::wide(d.backdrop);
                auto image=std::make_unique<Bitmap>(file.c_str());
                if(image->GetLastStatus()==Ok&&image->GetWidth()&&image->GetHeight())customBackdrop=std::move(image);
            }
        }
        bg=rgbColor(d.colors[0]);panel=rgbColor(d.colors[1]);raised=rgbColor(d.colors[2]);crimson=rgbColor(d.colors[3]);colors[1]=rgbColor(d.colors[4]);textColor=rgbColor(d.colors[5]);muted=rgbColor(d.colors[6]);lineColor=rgbColor(d.colors[7]);barGridColor=rgbColor(d.colors[8]);colors[0]=crimson;colors[2]=Color(255,205,151,94);colors[3]=Color(255,95,166,157);colors[4]=Color(255,123,143,206);
        if(uiTheme==3){colors[0]=rgbColor(0x64f0e2);colors[2]=rgbColor(0xff8ecf);colors[3]=rgbColor(0x68b1ff);colors[4]=rgbColor(0x92abff);}
        auto native=[](Color c){return RGB(c.GetR(),c.GetG(),c.GetB());};ui::nativePalette={native(panel),native(raised),native(lineColor),native(textColor),native(muted),native(crimson)};for(HWND h:{themeWindow,poolWindow,deviceWindow,aggregateWindow,controllerWindow,pluginPickerWindow})if(h)ui::styleNativePanel(h);EnumThreadWindows(GetCurrentThreadId(),[](HWND h,LPARAM)->BOOL{wchar_t cls[64]{};GetClassNameW(h,cls,64);if(!wcscmp(cls,L"VampDAW.NativeEffect"))ui::styleNativePanel(h);return TRUE;},0);if(themeBrush)DeleteObject(themeBrush);themeBrush=CreateSolidBrush(RGB(panel.GetR(),panel.GetG(),panel.GetB()));for(HWND h:{window,themeWindow,stemWindow,poolWindow,deviceWindow,aggregateWindow,controllerWindow})if(h){COLORREF caption=RGB(panel.GetR(),panel.GetG(),panel.GetB());DwmSetWindowAttribute(h,35,&caption,sizeof caption);RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);}if(poolWindow){auto list=GetDlgItem(poolWindow,803);ListView_SetBkColor(list,RGB(panel.GetR(),panel.GetG(),panel.GetB()));ListView_SetTextBkColor(list,RGB(panel.GetR(),panel.GetG(),panel.GetB()));ListView_SetTextColor(list,RGB(textColor.GetR(),textColor.GetG(),textColor.GetB()));}}
    void themeSettings(Painter&p,float x,float y,float w){p.text(L"Палитры ночи",{x,y,w,29},19,textColor,true);p.text(L"Тема сохраняется для следующих запусков. Анимации настраиваются отдельно.",{x,y+36,w,28},11,muted);for(int i=0;i<7;i++){auto theme=palette(i);Rect r{x+(i%3)*248.f,y+86+(i/3)*109.f,234,94};p.fill(r,theme.panel,7);p.fill({r.x+9,r.y+10,7,r.h-20},theme.accent,2);p.text(theme.name,{r.x+26,r.y+8,r.w-36,26},13,blend(Color(255,240,230,240),theme.accent,.05f),true);p.fill({r.x+27,r.y+46,27,17},theme.background,3);p.fill({r.x+62,r.y+46,27,17},theme.accent,3);p.fill({r.x+97,r.y+46,27,17},theme.secondary,3);p.text(i==uiTheme?d(L"Selected",L"Выбрана"):L"Выбрать",{r.x+139,r.y+42,83,26},11,i==uiTheme?theme.accent:muted,i==uiTheme);if(i==uiTheme){p.line(r.x+4,r.y,r.x+r.w-4,r.y,theme.accent,2);p.line(r.x+4,r.y+r.h,r.x+r.w-4,r.y+r.h,theme.accent,2);}addHit(ThemeChoice,r,i);}button(p,vamp::wide(customTheme.name),{x+248,y+304,234,42},ThemeChoice,uiTheme==7,7);button(p,L"Customize theme…",{x+248,y+356,482,42},MenuCommand,false,91);p.text(L"Frame rate limit / FPS",{x,y+407,w,21},11,muted);for(size_t i=0;i<UiFrameLimits.size();i++){int fps=UiFrameLimits[i];button(p,number(fps),{x+i*(w/8),y+432,w/8-6,27},FrameLimitChoice,frameLimit==fps,fps);}}
