    bool soundRootsConfigured=false,pluginRootsConfigured=false;
    bool undoToggleRedo=false;
    bool editorVisible=true,leftPanelVisible=true,inspectorVisible=true,automationVisible=false,mixerDockVisible=true;
    bool browserVisible=true,settingsOpen=false,typingPiano=false,ghosts=true,scaleHelpers=true,introEnabled=true,browserAutoPreview=true;
    int uiTheme=3;int animationLevel=2,settingsTab=0,browserTab=0,browserSub=0,plutoBrowserSub=1,browserScroll=0,browserSelected=-1,browserRoot=0,tool=0,noteProperty=0,noteChannel=0,chordStamp=-1,scaleRoot=0,scaleMode=0,sequencerPage=0;
    double snapStep=.25,lastNoteLength=.5,pianoStart=0,pianoSpan=8;int pianoKeys=24;
    double audioStart=0,audioSpan=0,audioSelectA=0,audioSelectB=0;Rect audioWave{};int activePad=-1,auditionPitch=-1,auditionTrack=0;
    ULONGLONG introTime=0,autosaveInterval=30000;bool introDismissed=false;
    std::shared_ptr<Sample>audioClipboard;std::string audioAnalysisText;
    struct BrowserEntry{fs::path path;std::wstring name;bool folder=false,instrument=false;};
    std::vector<BrowserEntry>browserEntries;std::vector<fs::path>soundRoots,pluginRoots;fs::path browserPath;std::wstring browserSearch;
    Json catalog=Json::array();std::thread catalogWorker;std::atomic<bool>catalogCancel{false},catalogDone{true};Spsc<std::string,512>catalogResults;int catalogScanned=0;std::atomic<int>catalogTotal{0};
    std::set<std::pair<int,int>>clipSelection;std::vector<std::tuple<int,int,Clip>>gestureClips;Rect clipSelectBox{};bool playlistSelecting=false,playlistCtrlPending=false;int playlistCtrlTrack=-1,playlistCtrlClip=-1;ClipSelection playlistCtrlBase;double playlistAnchorBeat=0,playlistAnchorRow=0;
    int sampleBusy=0;std::thread sampleWorker;std::atomic<bool>sampleDone{false};std::shared_ptr<Sample>sampleResult;std::string sampleError;int sampleTarget=-1,sampleTargetClip=-1;uint64_t sampleGeneration=0;
    struct CommandItem{int id;std::wstring text,shortcut;};std::vector<CommandItem>openCommands;int openMenu=-1,menuSelection=0;Rect menuDrop{};
    double uiZoom=1;ULONGLONG selectionScrollTime=0;float gestureX=0,gestureY=0;std::vector<Note>paintOriginal;std::set<std::pair<int,int>>paintedCells;int previewPitch=-1,previewTrack=0;
    std::shared_ptr<Sample>sampleWorkSource;bool sampleResetSlices=false;double sampleDurationRatio=1;
    std::set<std::pair<int,int>>clipSelectionBase;struct ClipCopy{int track=0;Clip clip;std::optional<Pattern>pattern;std::shared_ptr<Sample>sample;bool sampler=false,chromatic=false,oneShot=true;int rootNote=36;double sampleBpm=0;std::string sampleKey;std::vector<Slice>slices;};std::vector<ClipCopy>arrangeClipboard;int clipboardBaseTrack=0;
    bool exportSettingsOpen=false,exportBusy=false,exportResume=false;ExportOptions exportOptions;ExportControl exportControl;int exportRange=0;std::thread exportWorker;std::atomic<bool>exportDone{false};std::string exportError;fs::path exportPath;ULONGLONG exportStarted=0;

    double clipGestureDelta=0;int clipGestureTrackDelta=0;bool clipGestureCopy=false,timelineRangeDragged=false;
    static constexpr float defaultBrowserWidth=212,defaultInspectorWidth=204;
    static constexpr float minBrowserWidth=178,minInspectorWidth=178;
    void readPanelWidths(const Json& settings){
        auto panel=[&](const char* key,float initial,float oldDefault,float minimum,float maximum){
            const double saved=settings.value(key,double(initial));
            // Old settings wrote the original defaults even for untouched panels.
            if(!settings.contains("panelLayoutVersion")&&saved==oldDefault)return initial;
            return (float)clamp(saved,minimum,maximum);
        };
        browserWidth=panel("browserWidth",defaultBrowserWidth,260,minBrowserWidth,500);
        inspectorWidth=panel("inspectorWidth",defaultInspectorWidth,234,minInspectorWidth,380);
    }
    float browserWidth=defaultBrowserWidth,inspectorWidth=defaultInspectorWidth,mixerDockHeight=143,automationHeight=58,velocityHeight=77;
    std::array<Rect,5> counterNumbers{},counterLabels{};
    Rect tempoRect{};ULONGLONG tempoEditTime=0;
    Rect instrumentDrop{};fs::path browserDragPath;bool browserDragging=false;
    int hoverTool=-1;bool hoverVisible=false,tooltipsEnabled=true;ULONGLONG hoverStarted=0;Rect hoverRect{};Hit hoverHit{None,{}};std::wstring hoverTitle,hoverDetail,hoverShortcut;Rect tooltipBox{};
    int canvasScrollX=0,canvasScrollY=0;double deviceZoom=1;std::vector<HFONT>deviceFonts;
    int maximizedPane=-1,navigationFocus=0,maximizeRestoreMode=-1;int browserVisibleRows=1;Rect browserList{};
    struct NavBar{Rect rail;int id;double value,total,page;bool vertical;};std::vector<NavBar>navBars;NavBar activeNav{};float navGrab=0;
    HWND aggregateWindow=nullptr;std::wstring aggregateName=L"Pluto Aggregate";std::vector<AudioPort>aggregateOutputs,aggregateInputs;
