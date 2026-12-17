namespace {
int assistantScenario(NativeEffect&fx){return(int)fx.spec().parameters[0].value(fx.values[0].load());}
double assistantStrength(NativeEffect&fx){return fx.spec().parameters[1].value(fx.values[1].load());}
int assistantSeconds(NativeEffect&fx){return(int)fx.spec().parameters[2].value(fx.values[2].load());}
void assistantPreview(NativeEffect&fx){
    auto&previous=fx.assistantPlan;
    auto plan=makeAssistantPlan(assistantScenario(fx),assistantStrength(fx),previous.analyzed?&previous.analysis:nullptr);
    fx.assistantPlan=fx.assistantResolve?fx.assistantResolve(plan):std::move(plan);
    fx.assistantApplied=false;fx.assistantReport=Json::array();
}
// Quasar's plate and hit targets share a single layout, including the scrollable rack.
struct QuasarLayout {
    int w,h,split,rail,top=330,bottom,page,content,maxScroll;
    static constexpr int pitch=61;
    RECT profile,prev,next,dial,slider,source,scan;
    QuasarLayout(int width,int height,int count):w(width),h(height),split(w-297),rail(w-26) {
        bottom=h-40;page=std::max(1,bottom-top);
        content=std::max(0,count*pitch-5);maxScroll=std::max(0,content-page);
        int mid=(w-108)*53/100;
        profile={23,181,mid-66,217};prev={mid-62,181,mid-33,217};next={mid-30,181,mid-1,217};
        dial={w-95,145,w-20,220};slider={mid+20,182,w-119,218};
        source={w-302,13,w-157,46};scan={w-149,13,w-22,46};
    }
    RECT row(int i,int scroll)const{int y=top+pitch*i-scroll;return{22,y,rail-8,y+pitch-5};}
    RECT open(int y)const{return{rail-116,y+11,rail-19,y+45};}
    RECT choose(int y)const{return{rail-216,y+11,rail-122,y+45};}
    RECT thumb(int scroll)const{
        int size=std::min(page,std::max(27,page*page/std::max(1,content)));
        int y=top+scroll*(page-size)/std::max(1,maxScroll);
        return{rail-2,y,rail+8,y+size};
    }
};
RECT assistantButton(int width,int index){int gap=8,cell=(width-44-gap*3)/4;return{22+index*(cell+gap),230,22+index*(cell+gap)+cell,266};}
int assistantRowAt(NativeEffect&fx,POINT pt,const RECT&client){
    QuasarLayout z(client.right,client.bottom,(int)fx.assistantPlan.steps.size());
    if(pt.y<z.top||pt.y>=z.bottom)return -1;
    int row=(pt.y-z.top+fx.scroll)/z.pitch;
    auto r=z.row(row,fx.scroll);
    return row>=0&&row<(int)fx.assistantPlan.steps.size()&&PtInRect(&r,pt)?row:-1;
}
const COLORREF quasarBrass=deckCopper,quasarIvory=RGB(245,239,225),
    quasarMuted=RGB(168,188,203),quasarGlass=RGB(5,15,21),quasarMint=RGB(113,246,216);
const wchar_t* qLang(const wchar_t*en,const wchar_t*ru){return ui::language?ru:en;}
void quasarLamp(HDC dc,int x,int y,COLORREF c){
    Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::SolidBrush back(ui::buttonColor(c,38)),dot(ui::buttonColor(c));
    Gdiplus::Pen glint(ui::buttonColor(quasarIvory,170));
    g.FillEllipse(&back,float(x-5),float(y-5),10.f,10.f);
    g.FillEllipse(&dot,float(x-3),float(y-3),6.f,6.f);
    g.DrawLine(&glint,x-2.f,y-1.5f,x-.5f,y-2.f);
}
void quasarKey(HDC dc,RECT box,const std::wstring&label,POINT mouse,bool on=false,bool enabled=true,bool primary=false){
    bool hot=enabled&&PtInRect(&box,mouse),pressed=hot&&(GetKeyState(VK_LBUTTON)&0x8000);
    COLORREF hue=primary?quasarMint:ui::buttonMix(quasarMint,accent,.2f);
    COLORREF a=on?ui::buttonMix(RGB(26,42,51),hue,.33f):RGB(44,59,76),b=on?RGB(13,44,47):RGB(13,22,32);
    if(primary&&enabled){a=RGB(126,248,219);b=RGB(37,177,163);}
    if(hot){a=ui::buttonMix(a,quasarIvory,.13f);b=ui::buttonMix(b,hue,.1f);}
    if(!enabled)a=RGB(26,38,53);
    deckPlate(dc,box,RGB(6,10,14),RGB(6,9,13),RGB(5,10,14));
    box.top+=pressed?3:1;box.bottom-=pressed?1:3;box.left++;box.right--;
    deckPlate(dc,box,a,b,hot||on?hue:enabled?RGB(86,105,124):RGB(50,63,76),5);
    fillFx(dc,{box.left+6,box.bottom-1,box.right-6,box.bottom},on||primary?hue:RGB(135,99,70));
    if(!label.empty())textFx(dc,label,{box.left+4,box.top,box.right-4,box.bottom},
        !enabled?quasarMuted:primary?RGB(5,32,31):on?hue:quasarIvory,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
}
// Preview the proposed native filters only. External processors are not measured
// here and captured audio is never read until AssistantCapture publishes it.
void quasarDisplay(NativeEffect&fx,HDC dc,const QuasarLayout&z,bool listening){
    int w=z.w,x0=43,x1=z.split-16;
    deckPlate(dc,{20,60,w-20,144},RGB(7,14,20),RGB(12,30,36),RGB(100,115,126),12);
    std::array<NativeBiquad,4> filter{};int count=0;
    double rate=std::max(8000.,fx.rate);
    for(auto&step:fx.assistantPlan.steps){
        if(step.bypass||!step.path.empty()||count>=4)continue;
        auto get=[&](int index,double other){for(auto&item:step.settings)if(item.first==index)return item.second;return other;};
        if(step.kind==2&&count<=2){
            filter[count++].set(2,get(0,30),.707,0,rate);
            filter[count++].set(1,get(1,20000),.707,0,rate);
        }else if(step.kind==0&&count<=2){
            filter[count++].set(0,get(3,320),get(5,.8),get(4,0),rate);
            filter[count++].set(4,get(15,11000),get(17,.7),get(16,0),rate);
        }
    }
    auto&analysis=fx.assistantPlan.analysis;
    const bool ready=fx.assistantPlan.analyzed&&!listening;
    {
        Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen grid(ui::buttonColor(quasarMint,34)),zero(ui::buttonColor(quasarMint,75));
        for(int i=0;i<=30;i++){float x=x0+(x1-x0)*i/30.f;g.DrawLine(i%10?&grid:&zero,x,82.f,x,122.f);}
        for(int i=0;i<5;i++)g.DrawLine(i==2?&zero:&grid,float(x0),82.f+10*i,float(x1),82.f+10*i);
        std::array<Gdiplus::PointF,168> points;
        for(int i=0;i<(int)points.size();i++){
            double t=i/double(points.size()-1),f=20*std::pow(1000.,t),gain=1;
            for(int j=0;j<count;j++)gain*=std::abs(filter[j].response(std::min(f,.48*rate),rate));
            double db=20*std::log10(std::max(1e-5,gain));
            points[i]={float(x0+t*(x1-x0)),float(102-2.9*clamp(db,-6.8,6.8))};
        }
        Gdiplus::Pen glow(ui::buttonColor(quasarMint,35),6.f),line(ui::buttonColor(quasarMint),1.8f);
        if(count){g.DrawLines(&glow,points.data(),(int)points.size());g.DrawLines(&line,points.data(),(int)points.size());}
    }
    textFx(dc,qLang(L"FILTER PREVIEW",L"ФИЛЬТРЫ PLUTO"),{x0,60,x1-114,81},quasarMint);
    textFx(dc,L"± 7 dB",{x1-94,60,x1,81},quasarMuted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    if(!count)textFx(dc,qLang(L"External effects",L"Внешние эффекты"),{x0,82,x1,122},quasarIvory,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
    const wchar_t*hz[]={L"20",L"200",L"2k",L"20k"};
    for(int i=0;i<4;i++){int x=x0+(x1-x0)*i/3;textFx(dc,hz[i],{x-19,122,x+19,141},quasarMuted,DT_CENTER|DT_SINGLELINE|DT_VCENTER);}
    fillFx(dc,{z.split+7,68,z.split+8,132},RGB(49,83,86));
    double peak=fx.assistantStandalone?(ready?analysis.peak:-120.):20*std::log10(std::max(1e-6f,fx.inputPeak.load()));
    int X=z.split+23;
    textFx(dc,fx.assistantStandalone?qLang(L"CAPTURE PEAK",L"ПИК ЗАПИСИ"):qLang(L"INPUT",L"ВХОД"),{X,61,w-155,82},quasarIvory);
    textFx(dc,peak<-99?L"— dBFS":numberFx(peak)+L" dBFS",{w-150,61,w-39,82},peak>-.1?RGB(255,132,80):quasarMint,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    for(int i=0;i<35;i++){
        int x=X+(w-39-X)*i/35,end=X+(w-39-X)*(i+1)/35-1;
        COLORREF c=i<28?quasarMint:i<33?quasarBrass:RGB(248,105,61);
        fillFx(dc,{x,84,end,92},i<(peak+60)*35/60?c:ui::buttonMix(quasarGlass,c,.15f));
    }
    const wchar_t*names[]={L"PEAK",L"RMS",L"CREST",L"CORR"};
    for(int i=0;i<4;i++){
        int x=X+((w-31-X)*i)/4;
        double v=i==0?analysis.peak:i==1?analysis.rms:i==2?analysis.crest:analysis.correlation;
        textFx(dc,names[i],{x,95,x+55,115},quasarMuted);
        textFx(dc,ready?numberFx(v,i==3?2:1):L"—",{x,114,x+55,136},ready&&((i==0&&v>=0)||(i==3&&v<0))?quasarBrass:quasarMint);
    }
}
void drawAssistant(NativeEffect&fx,HDC dc,int w,int h){
    if(w<1||h<1)return;
    const auto&plan=fx.assistantPlan;
    QuasarLayout z(w,h,(int)plan.steps.size());POINT mouse{-999,-999};
    if(IsWindowVisible(fx.window)){GetCursorPos(&mouse);ScreenToClient(fx.window,&mouse);}
    int state=fx.assistantCapture?fx.assistantCapture->state.load(std::memory_order_acquire):0;
    bool listening=state!=0;
    double progress=0;
    if(listening){size_t total=fx.assistantCapture->targetFrames.load();if(total)progress=clamp(fx.assistantCapture->progress.load()/double(total),0.,1.);}
    auto makeFace=[](int size,int weight){return CreateFontW(size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,ui::InterfaceFont);};
    auto title=makeFace(w>700?26:22,FW_SEMIBOLD),bold=makeFace(17,FW_SEMIBOLD),body=makeFace(15,FW_NORMAL),label=makeFace(13,FW_SEMIBOLD);
    auto old=SelectObject(dc,title);
    fillFx(dc,{0,0,w,h},RGB(5,9,15));
    COLORREF metal=deckMix(RGB(32,47,65),panelColor,.35f);
    deckPlate(dc,{1,1,w-1,h-1},metal,deckMix(RGB(14,24,36),background,.35f),deckMix(ui::nativePalette.line,deckCopper,.54f),10);
    deckPlate(dc,{5,5,w-5,56},deckMix(metal,quasarIvory,.07f),RGB(14,23,36),deckMix(metal,quasarIvory,.16f),7);
    for(float x:{14.f,w-14.f})for(float y:{14.f,h-15.f})deckScrew(dc,x,y);
    {Gdiplus::Graphics g(dc);ui::drawBrandArtwork(g,{23,12,36,36});}
    textFx(dc,L"PLUTO",{67,6,164,54},deckIvory);
    fillFx(dc,{165,17,166,45},deckCopper);
    textFx(dc,fx.assistantStandalone?L"Quasar Rack":L"Quasar Assist",{184,6,w-308,54},quasarIvory);
    SelectObject(dc,body);
    quasarKey(dc,z.source,fx.assistantAnyPlugins?qLang(L"All plug-ins",L"Все плагины"):qLang(L"Pluto only",L"Только Pluto"),mouse,fx.assistantAnyPlugins,!fx.assistantStandalone);
    quasarKey(dc,z.scan,qLang(L"Scan plug-ins",L"Поиск плагинов"),mouse,false,bool(fx.assistantLibrary));
    SelectObject(dc,label);
    quasarDisplay(fx,dc,z,listening);
    int preset=assistantScenario(fx);
    auto two=[](int i){return (i<10?L"0":L"")+std::to_wstring(i);};
    textFx(dc,qLang(L"PROFILE",L"ПРОФИЛЬ"),{25,153,z.profile.right-76,177},quasarMuted);
    textFx(dc,two(preset+1)+L" / "+two((int)assistantPresets().size()),{z.profile.right-75,153,z.profile.right-5,177},quasarMint,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    quasarKey(dc,z.profile,L"",mouse);
    SelectObject(dc,body);
    textFx(dc,wide(assistantPresets()[preset].name),{z.profile.left+10,181,z.profile.right-22,215},quasarIvory);
    quasarKey(dc,z.prev,L"",mouse);quasarKey(dc,z.next,L"",mouse);
    {
        Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen p(ui::buttonColor(quasarIvory),1.6f);
        float x=float(z.profile.right-14);
        g.DrawLine(&p,x-4.f,196.f,x,200.f);g.DrawLine(&p,x,200.f,x+4.f,196.f);
        for(int i:{-1,1}){
            RECT b=i<0?z.prev:z.next;
            float m=(b.left+b.right)*.5f;
            g.DrawLine(&p,m-2*i,193.f,m+2*i,198.f);g.DrawLine(&p,m+2*i,198.f,m-2*i,203.f);
        }
    }
    int left=z.slider.left,right=z.slider.right;
    SelectObject(dc,label);textFx(dc,qLang(L"LISTEN TIME",L"ДЛИТЕЛЬНОСТЬ"),{left,153,right-47,177},quasarMuted);
    SelectObject(dc,bold);textFx(dc,std::to_wstring(assistantSeconds(fx))+qLang(L" s",L" с"),{right-49,152,right,177},quasarMint,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    int a=left+7,b=right-7,px=a+int((b-a)*(assistantSeconds(fx)-1)/29.+.5);
    for(int i=1;i<=30;i++){
        int x=a+int((b-a)*(i-1)/29.+.5);
        fillFx(dc,{x,207,x+1,i==1||i%5==0?215:210},i==1||i%5==0?quasarIvory:RGB(95,115,130));
    }
    deckPlate(dc,{a-3,192,b+4,201},RGB(3,10,15),RGB(16,25,32),RGB(67,83,98),4);
    fillFx(dc,{a,195,px+1,198},listening?quasarMuted:quasarMint);
    deckPlate(dc,{px-6,186,px+7,207},quasarIvory,RGB(154,133,109),PtInRect(&z.slider,mouse)?quasarMint:RGB(66,56,48),4);
    fillFx(dc,{px-4,195,px+5,197},RGB(89,65,41));
    fillFx(dc,{right+11,159,right+12,212},RGB(126,90,64));
    orbitDial(dc,z.dial,fx.values[1].load(),quasarMint,false,fx.drag==1||PtInRect(&z.dial,mouse));
    SelectObject(dc,body);
    const std::wstring labels[]={
        listening?qLang(L"Listening",L"Слушаю"):qLang(L"Analyze",L"Анализ"),
        fx.assistantAuto?qLang(L"Auto profile",L"Автоподбор"):qLang(L"Manual profile",L"Ручной выбор"),
        std::wstring(qLang(L"Amount  ",L"Сила  "))+numberFx(assistantStrength(fx),0)+L"%",
        fx.assistantApplied?qLang(L"Applied",L"Применено"):fx.assistantStandalone?qLang(L"Replace rack",L"Заменить"):qLang(L"Apply chain",L"Применить")};
    for(int i=0;i<4;i++){
        bool enabled=i==0?fx.assistantCapture&&!listening:i==3?!fx.assistantApplied&&!listening&&!plan.steps.empty()&&bool(fx.assistantApply):true;
        quasarKey(dc,assistantButton(w,i),labels[i],mouse,i==1&&fx.assistantAuto,enabled,i==3);
    }
    deckPlate(dc,{22,273,w-22,302},quasarGlass,RGB(11,26,34),RGB(60,79,94),5);
    quasarLamp(dc,36,287,listening?quasarBrass:quasarMint);
    std::wstring status=fx.assistantStatus;
    if(listening)status=progress>0?std::wstring(qLang(L"Listening  ",L"Слушаю  "))+numberFx(progress*assistantSeconds(fx),1)+L" / "+std::to_wstring(assistantSeconds(fx))+qLang(L" s",L" с"):qLang(L"Play audio through this slot to begin.",L"Запусти воспроизведение, чтобы начать анализ.");
    if(status.empty()&&plan.analyzed)status=qLang(L"Analysis ready. Check each effect before applying.",L"Анализ завершён. Проверь параметры перед применением.");
    if(status.empty())status=qLang(L"Select a profile or analyze audio to match the chain to your track.",L"Выбери профиль или запусти анализ для подбора эффектов по звуку.");
    textFx(dc,status,{49,273,w-32,302},quasarMint);
    if(listening)fillFx(dc,{25,299,25+int(progress*(w-50)),301},quasarMint);
    SelectObject(dc,label);
    textFx(dc,std::wstring(qLang(L"SIGNAL CHAIN   /   ",L"ЦЕПОЧКА   /   "))+two((int)plan.steps.size()),{25,304,250,329},quasarIvory);
    textFx(dc,fx.assistantApplied?qLang(L"APPLIED",L"ПРИМЕНЕНО"):plan.analyzed?qLang(L"ANALYZED",L"ПО АНАЛИЗУ"):qLang(L"PREVIEW",L"ПРОФИЛЬ"),{w-221,304,w-34,329},fx.assistantApplied?quasarMint:quasarBrass,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    int saved=SaveDC(dc);IntersectClipRect(dc,17,z.top,w-16,z.bottom);
    if(plan.steps.empty())textFx(dc,qLang(L"No effects selected",L"Нет выбранных эффектов"),{23,z.top,w-23,z.bottom},quasarMuted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    for(int i=0;i<(int)plan.steps.size();i++){
        auto r=z.row(i,fx.scroll);int y=r.top;
        if(r.bottom<=z.top||y>=z.bottom)continue;
        auto&step=plan.steps[i];bool local=step.path.empty();
        auto c=step.bypass?quasarMuted:local?quasarMint:quasarBrass;
        bool hot=mouse.y>=z.top&&mouse.y<z.bottom&&PtInRect(&r,mouse);
        deckPlate(dc,r,hot?RGB(46,66,79):RGB(37,52,68),RGB(19,31,45),hot?c:RGB(63,80,96),7);
        deckPlate(dc,{31,y+10,71,y+46},RGB(4,12,18),RGB(8,24,30),RGB(64,84,93),5);
        SelectObject(dc,bold);textFx(dc,two(i+1),{31,y+10,71,y+46},c,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        auto pick=z.choose(y),details=z.open(y);int edge=(fx.assistantAnyPlugins?pick.left:details.left)-9;
        std::wstring summary=step.bypass?L"BYPASS":local?L"PLUTO":L"VST";
        if(i<(int)fx.assistantReport.size()&&fx.assistantReport[i].is_object()){
            const auto&report=fx.assistantReport[i];
            auto value=[&](const char*key,double fallback){
                auto it=report.find(key);
                return it!=report.end()&&it->is_number()?it->get<double>():fallback;
            };
            summary+=L"   "+numberFx(value("mapped",0),0)+L"/"+numberFx(value("suggested",0),0);
            if(report.contains("measured")&&report["measured"]==true&&w>=830)
                summary+=L"   "+numberFx(value("input_rms",-120.))+L" → "+numberFx(value("output_rms",-120.))+L" dBFS";
        }else if(!step.settings.empty()&&local&&size_t(step.settings.front().first)<nativeSpecs()[step.kind].parameters.size()){
            auto&entry=step.settings.front();auto&param=nativeSpecs()[step.kind].parameters[entry.first];
            summary+=L"   "+numberFx(entry.second,param.stepped||std::abs(entry.second)>=10?0:1)+L" "+wide(param.unit);
        }
        int cut=edge-(w>=830&&fx.assistantReport.size()?224:128);
        // Preserve the registered plug-in name, including ampersands and names
        // which contain ordinary words that the UI translator would replace.
        auto moduleName=wide(local?nativeSpecs()[step.kind].name:step.name);
        RECT nameBounds{84,y+2,cut,y+29};
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,step.bypass?quasarMuted:quasarIvory);
        DrawTextW(dc,moduleName.c_str(),-1,&nameBounds,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
        SelectObject(dc,label);textFx(dc,summary,{cut,y+3,edge,y+29},c,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        SelectObject(dc,body);textFx(dc,wide(step.reason),{84,y+27,edge,y+51},quasarMuted);
        if(fx.assistantAnyPlugins)quasarKey(dc,pick,qLang(L"Choose",L"Выбрать"),mouse,false,bool(fx.assistantChoose));
        quasarKey(dc,details,fx.assistantApplied?qLang(L"Open",L"Открыть"):qLang(L"Details",L"Детали"),mouse,fx.assistantApplied);
    }
    RestoreDC(dc,saved);
    if(z.maxScroll){auto thumb=z.thumb(fx.scroll);fillFx(dc,{z.rail+1,z.top,z.rail+5,z.bottom},quasarGlass);
        thumb.left+=2;thumb.right-=2;deckPlate(dc,thumb,quasarMint,RGB(56,131,129),RGB(56,131,129),3);}
    SelectObject(dc,label);
    std::wstring hint=fx.assistantStandalone?qLang(L"Apply replaces the rack. Use host Undo to restore it.",L"Применение заменит цепочку. Отмена доступна в DAW."):qLang(L"Effects are inserted after Quasar. Existing effects stay in place.",L"Эффекты добавятся после Quasar. Остальные сохранятся.");
    if(PtInRect(&z.dial,mouse)||fx.drag==1)hint=qLang(L"Drag or scroll to adjust. Right-click for an exact value. Double-click to reset.",L"Тяни или крути колесо. ПКМ для ввода числа, двойной щелчок для сброса.");
    else if(PtInRect(&z.profile,mouse))hint=qLang(L"Scroll to switch profiles. F4 opens all 30 profiles.",L"Колесо меняет профиль. F4 открывает все 30 профилей.");
    else if(PtInRect(&z.slider,mouse)||fx.drag==2)hint=qLang(L"Drag or use the arrow keys to set 1–30 seconds. Right-click for exact input.",L"Тяни или используй стрелки для выбора от 1 до 30 с. ПКМ для ввода числа.");
    else if(PtInRect(&z.source,mouse)&&!fx.assistantStandalone)hint=qLang(L"Switch between Pluto only and all compatible VST2 / VST3 effects.",L"Переключайся между эффектами Pluto и всеми совместимыми VST2 / VST3.");
    textFx(dc,hint,{29,h-37,w-29,h-7},quasarMuted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    paintFxHover(fx,dc);SelectObject(dc,old);DeleteObject(label);DeleteObject(body);DeleteObject(bold);DeleteObject(title);
}
void paintAssistant(NativeEffect&fx){PAINTSTRUCT ps;HDC target=BeginPaint(fx.window,&ps);RECT r;GetClientRect(fx.window,&r);int w=r.right,h=r.bottom;
#ifdef __APPLE__
HDC dc=SWELL_CreateMemContext(nullptr,std::max(1,w),std::max(1,h));drawAssistant(fx,dc,w,h);BitBlt(target,0,0,w,h,dc,0,0,SRCCOPY);SWELL_DeleteGfxContext(dc);
#else
HDC dc=CreateCompatibleDC(target);auto bmp=CreateCompatibleBitmap(target,std::max(1,w),std::max(1,h));auto old=SelectObject(dc,bmp);drawAssistant(fx,dc,w,h);BitBlt(target,0,0,w,h,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
#endif
EndPaint(fx.window,&ps);}


LRESULT assistantWindowProc(NativeEffect&fx,HWND h,UINT message,WPARAM w,LPARAM l){
    RECT r{};GetClientRect(h,&r);
    QuasarLayout z(r.right,r.bottom,(int)fx.assistantPlan.steps.size());
    POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
    int capture=fx.assistantCapture?fx.assistantCapture->state.load(std::memory_order_acquire):0;
    auto refresh=[&]{
        QuasarLayout now(r.right,r.bottom,(int)fx.assistantPlan.steps.size());
        fx.scroll=(int)clamp(fx.scroll,0,now.maxScroll);
        InvalidateRect(h,nullptr,FALSE);
    };
    auto stopDrag=[&]{
        fx.drag=-1;
        if(GetCapture()==h)ReleaseCapture();
    };
    auto amount=[&](double value){
        double next=fx.spec().parameters[1].normalized(value);
        if(next!=fx.values[1].load()){
            fx.set(1,next,true);assistantPreview(fx);
            fx.assistantStatus=qLang(L"Amount changed. Review the new settings before applying.",L"Сила изменена. Проверь параметры перед применением.");
        }
    };
    auto duration=[&](int seconds){
        if(!capture)fx.set(2,fx.spec().parameters[2].normalized(seconds),true);
    };
    auto editNumber=[&](int id){
        auto input=TextPrompt::show(h,ui::translate(id==1?L"Processing amount / 0–100%":qLang(L"Listen time / 1–30 s",L"Длительность / 1–30 с")),
                                    numberFx(id==1?assistantStrength(fx):assistantSeconds(fx),0));
        if(!input)return;
        auto text=*input;std::replace(text.begin(),text.end(),L',',L'.');
        std::wistringstream stream(text);stream.imbue(std::locale::classic());double value=0;
        if(stream>>value){stream>>std::ws;if(stream.eof()&&std::isfinite(value)){
            if(id==1)amount(value);else duration((int)std::round(clamp(value,1.,30.)));return;
        }}
        fx.assistantStatus=qLang(L"Enter a valid number.",L"Введи число.");
    };
    auto adjust=[&]{
        if(fx.drag==1)amount(fx.dragValue+(fx.dragX-pt.y)*((GetKeyState(VK_CONTROL)&0x8000)?.08:.68));
        if(fx.drag==2)duration(1+(int)std::lround(29.*clamp((pt.x-z.slider.left-7)/double(std::max(1,int(z.slider.right-z.slider.left)-14)),0.,1.)));
        if(fx.drag==3){
            auto thumb=z.thumb(0);
            fx.scroll=(int)std::lround(fx.dragValue+(pt.y-fx.dragX)*double(z.maxScroll)/std::max(1,z.page-int(thumb.bottom-thumb.top)));
        }
        refresh();
    };
    auto selectProfile=[&](int i){
        int n=(int)assistantPresets().size();if(!n)return;
        fx.set(0,fx.spec().parameters[0].normalized((i+n)%n),true);
        fx.assistantAuto=false;fx.scroll=0;assistantPreview(fx);
        fx.assistantStatus=qLang(L"Manual profile. Analyze sound to tune this chain.",L"Профиль выбран вручную. Анализ подстроит цепочку под звук.");
        refresh();
    };
    auto profiles=[&]{
        HMENU menu=CreatePopupMenu();int current=assistantScenario(fx),i=0;
        for(auto&preset:assistantPresets()){
            auto name=ui::translate(wide(preset.name));
            AppendMenuW(menu,MF_STRING|(current==i?MF_CHECKED:0),i+1,name.c_str());i++;
        }
        POINT at{z.profile.left,z.profile.bottom};ClientToScreen(h,&at);
        int cmd=TrackPopupMenu(menu,TPM_RETURNCMD,at.x,at.y,0,h,nullptr);
        DestroyMenu(menu);if(cmd>0&&cmd<=i)selectProfile(cmd-1);
    };
    auto choose=[&](int row){
        if(fx.assistantAnyPlugins&&fx.assistantChoose&&fx.assistantChoose(row)){
            assistantPreview(fx);fx.edited=true;fx.assistantStatus=L"Effect selected · review before applying";
        }
    };
    auto open=[&](int row){
        if(!fx.assistantApplied||!fx.assistantOpen||!fx.assistantOpen(row))
            fx.assistantStatus=L"Apply the preview first, then open the effect to adjust its settings.";
    };
    auto detailsFor=[&](int row){
        if(row<0||row>=(int)fx.assistantPlan.steps.size())return;
        const auto&step=fx.assistantPlan.steps[row];
        const auto&parameters=nativeSpecs()[step.kind].parameters;
        std::wstring details=ui::translate(wide(step.reason))+L"\n\n";
        for(auto&item:step.settings){
            if(size_t(item.first)>=parameters.size())continue;
            const auto&p=parameters[item.first];
            details+=ui::translate(wide(p.name))+L"   "+deckValue(p,item.second)+L"\n";
        }
        if(row<(int)fx.assistantReport.size()&&fx.assistantReport[row].is_object()){
            const auto&report=fx.assistantReport[row];
            auto controls=report.find("controls");
            if(controls!=report.end()&&controls->is_array()){
                details+=qLang(L"\nMapped controls\n",L"\nСвязанные параметры\n");
                for(auto&control:*controls){
                    if(!control.is_object())continue;
                    auto name=[&](const char*key){
                        auto it=control.find(key);return it!=control.end()&&it->is_string()?wide(it->get<std::string>()):std::wstring{};
                    };
                    details+=name("suggested")+L"   ";
                    if(control.contains("mapped")&&control["mapped"]==true){
                        auto value=name("readout");
                        if(value.empty()&&control.contains("value")&&control["value"].is_number())
                            value=numberFx(control["value"].get<double>());
                        details+=name("parameter")+L" = "+value+L" "+name("unit");
                    }else details+=qLang(L"Unchanged",L"Без изменений");
                    details+=L"\n";
                }
            }
        }
        if(!step.path.empty())details+=qLang(L"\nOnly compatible controls are mapped.",L"\nНастроены только совместимые параметры.");
        ui::messageBox(h,details.c_str(),qLang(L"Quasar  /  Suggested settings",L"Quasar  /  Параметры"),MB_OK);
    };
    switch(message){
    case WM_CREATE:
        if(fx.assistantStandalone)ShowScrollBar(h,SB_VERT,FALSE);
        if(fx.assistantPlan.steps.empty())assistantPreview(fx);
        fx.drag=-1;refresh();return 0;
    case WM_PRINTCLIENT:drawAssistant(fx,(HDC)w,r.right,r.bottom);return 0;
    case WM_PAINT:paintAssistant(fx);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_SIZE:refresh();return 0;
    case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize={720,640};return 0;
    case WM_CLOSE:stopDrag();if(!fx.assistantStandalone)closePanelWindow(h);return 0;
    case WM_DESTROY:KillTimer(h,1);fx.drag=-1;fx.assistantCombo=fx.assistantSlider=nullptr;fx.window=nullptr;return 0;
    case WM_TIMER:{
        if(fx.assistantPoll)fx.assistantPoll();
        if(!IsWindowVisible(h))return 0;
        if(fx.assistantCapture&&fx.assistantCapture->state.load(std::memory_order_acquire)==3){
            auto&input=*fx.assistantCapture;
            auto analysis=analyzeAssistant(input.left.data(),input.right.data(),input.targetFrames.load(),input.rate);
            input.state.store(0,std::memory_order_release);
            if(analysis.valid){
                if(fx.assistantAuto)fx.set(0,fx.spec().parameters[0].normalized(detectAssistantPreset(analysis,fx.assistantMaster)),true);
                auto plan=makeAssistantPlan(assistantScenario(fx),assistantStrength(fx),&analysis);
                fx.assistantPlan=fx.assistantResolve?fx.assistantResolve(plan):plan;
                fx.assistantApplied=false;fx.assistantReport=Json::array();fx.scroll=0;
                fx.assistantStatus=qLang(L"Analysis ready. Check each effect before applying.",L"Анализ завершён. Проверь параметры перед применением.");
            }else fx.assistantStatus=L"Signal too quiet. Raise the source level and analyze again.";
        }
        refresh();return 0;
    }
    case WM_RBUTTONUP:{
        if(PtInRect(&z.dial,pt))editNumber(1);
        else if(PtInRect(&z.slider,pt)&&!capture)editNumber(2);
        else{
            int row=assistantRowAt(fx,pt,r);
            if(row>=0){
                HMENU menu=CreatePopupMenu();
                if(fx.assistantApplied)AppendMenuW(menu,MF_STRING,1,ui::translate(L"Open applied effect").c_str());
                if(fx.assistantAnyPlugins)AppendMenuW(menu,MF_STRING,2,ui::translate(L"Choose effect for this role…").c_str());
                AppendMenuW(menu,MF_STRING,3,ui::translate(L"Show suggested settings").c_str());
                POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,h,nullptr);
                DestroyMenu(menu);if(id==1)open(row);if(id==2)choose(row);if(id==3)detailsFor(row);
            }
        }
        refresh();return 0;
    }
    case WM_LBUTTONDBLCLK:
        if(PtInRect(&z.dial,pt))amount(fx.spec().parameters[1].initial);
        else if(PtInRect(&z.slider,pt))duration((int)fx.spec().parameters[2].initial);
        else if(PtInRect(&z.prev,pt)||PtInRect(&z.next,pt))selectProfile(assistantScenario(fx)+(PtInRect(&z.prev,pt)?-1:1));
        refresh();return 0;
    case WM_LBUTTONUP:if(fx.drag>=0){stopDrag();refresh();}return 0;
    case WM_CAPTURECHANGED:fx.drag=-1;return 0;
    case WM_MOUSEMOVE:if(fx.drag>=0&&GetCapture()==h)adjust();return 0;
    case WM_LBUTTONDOWN:{
        SetFocus(h);
        if(PtInRect(&z.source,pt)){
            if(!fx.assistantStandalone){
                fx.assistantAnyPlugins=!fx.assistantAnyPlugins;fx.edited=true;assistantPreview(fx);
                fx.assistantStatus=fx.assistantAnyPlugins?qLang(L"Pluto and compatible VST plug-ins are available.",L"Доступны Pluto и совместимые VST."):qLang(L"Only Pluto effects will be used.",L"Только встроенные эффекты Pluto.");
            }
        }else if(PtInRect(&z.scan,pt)){if(fx.assistantLibrary)fx.assistantLibrary();}
        else if(PtInRect(&z.profile,pt))profiles();
        else if(PtInRect(&z.prev,pt)||PtInRect(&z.next,pt))selectProfile(assistantScenario(fx)+(PtInRect(&z.prev,pt)?-1:1));
        else if(PtInRect(&z.dial,pt)){fx.drag=1;fx.dragX=(float)pt.y;fx.dragValue=assistantStrength(fx);SetCapture(h);}
        else if(PtInRect(&z.slider,pt)&&!capture){fx.drag=2;SetCapture(h);adjust();}
        else if(pt.y>=z.top&&pt.y<z.bottom&&pt.x>=z.rail-4&&pt.x<z.rail+9&&z.maxScroll){
            auto thumb=z.thumb(fx.scroll);
            if(pt.y<thumb.top)fx.scroll-=z.page;
            else if(pt.y>=thumb.bottom)fx.scroll+=z.page;
            else {fx.drag=3;fx.dragX=(float)pt.y;fx.dragValue=fx.scroll;SetCapture(h);}
        }else if(pt.y>=z.top&&pt.y<z.bottom){
            int row=assistantRowAt(fx,pt,r);
            if(row>=0){
                int y=z.row(row,fx.scroll).top;auto pick=z.choose(y),details=z.open(y);
                if(fx.assistantAnyPlugins&&PtInRect(&pick,pt))choose(row);
                else if(fx.assistantApplied&&PtInRect(&details,pt))open(row);
                else detailsFor(row);
            }
        }else{
            int button=-1;
            for(int i=0;i<4;i++){auto box=assistantButton(r.right,i);if(PtInRect(&box,pt))button=i;}
            if(button==0&&fx.assistantCapture&&!capture&&fx.assistantCapture->request(assistantSeconds(fx)))fx.assistantStatus.clear();
            if(button==1){
                fx.assistantAuto=!fx.assistantAuto;fx.edited=true;
                fx.assistantStatus=fx.assistantAuto?qLang(L"Next analysis will choose a profile from the sound.",L"При следующем анализе профиль будет выбран по звуку."):qLang(L"Next analysis will keep the selected profile.",L"При следующем анализе выбранный профиль сохранится.");
            }
            if(button==2)editNumber(1);
            if(button==3&&fx.assistantApply&&!capture&&!fx.assistantApplied&&!fx.assistantPlan.steps.empty()){
                fx.assistantStatus.clear();
                if(fx.assistantApply(fx.assistantPlan)){
                    fx.assistantApplied=true;
                    if(fx.assistantStatus.empty())fx.assistantStatus=fx.assistantStandalone
                        ?L"Rack applied. Open each effect to review its settings."
                        :L"Chain added. Use Undo to restore the previous rack.";
                }else if(fx.assistantStatus.empty())fx.assistantStatus=qLang(
                    L"Cannot apply. Check track freeze and active recording or export.",
                    L"Не удалось применить. Проверь заморозку дорожки, запись и экспорт.");
            }
        }
        refresh();return 0;
    }
    case WM_MOUSEWHEEL:{
        ScreenToClient(h,&pt);
        int delta=GET_WHEEL_DELTA_WPARAM(w);if(!delta)return 0;
        int direction=delta>0?1:-1;
        if(PtInRect(&z.dial,pt))amount(assistantStrength(fx)+delta/120.*((GetKeyState(VK_CONTROL)&0x8000)?.2:2.));
        else if(PtInRect(&z.slider,pt))duration(assistantSeconds(fx)+direction);
        else if(PtInRect(&z.profile,pt))selectProfile(assistantScenario(fx)-direction);
        else{int distance=delta*48/WHEEL_DELTA;fx.scroll-=distance?distance:direction;}
        refresh();return 0;
    }
    case WM_KEYDOWN:
        if(w==VK_ESCAPE){SendMessageW(h,WM_CLOSE,0,0);return 0;}
        if(w==VK_F4){profiles();return 0;}
        if(w==VK_LEFT||w==VK_RIGHT){
            int dir=w==VK_LEFT?-1:1;
            if(GetKeyState(VK_SHIFT)&0x8000)amount(assistantStrength(fx)+dir);
            else duration(assistantSeconds(fx)+dir);
            refresh();return 0;
        }
        if(w==VK_HOME||w==VK_END||w==VK_UP||w==VK_DOWN||w==VK_PRIOR||w==VK_NEXT){
            if(w==VK_HOME||w==VK_END)fx.scroll=w==VK_HOME?0:z.maxScroll;
            else fx.scroll+=w==VK_UP?-z.pitch:w==VK_DOWN?z.pitch:w==VK_PRIOR?-z.page:z.page;
            refresh();return 0;
        }
        break;
    }
    return DefWindowProcW(h,message,w,l);
}
}
