#ifdef __APPLE__
#import <Cocoa/Cocoa.h>
#endif
#include "native_window_style.hpp"
#include "brand_artwork.hpp"
#include "mixer_routes.hpp"
#include "native_popup.hpp"
#include "window_lifecycle.hpp"
#include "engine.hpp"
#include "song_tools.hpp"
#include "native_fx.hpp"
#include "automation_tools.hpp"
#include "plugin_favorites.hpp"
#include "overbridge.hpp"
#include "app_paths.hpp"
#include "plugin_discovery.hpp"
#include "settings_store.hpp"
#include "window_paint.hpp"
#include "frame_pacer.hpp"
#include "ara_host.hpp"
#include "stem_separator.hpp"
#include "project_import.hpp"
#include "project_pool.hpp"
#include "project_media.hpp"
#include "freeze_group.hpp"
#include "arranger.hpp"
#include "playlist_markers.hpp"
#include "transport_display.hpp"
#include "bounce.hpp"
#include "playlist_ruler.hpp"
#include "playlist_waveform.hpp"
#include "playlist_clip_tools.hpp"
#include "midi_controller.hpp"
#include "theme_data.hpp"
#include "midi_file.hpp"
#include "note_tools.hpp"
#include "music_generators.hpp"
#include "editing.hpp"
#include "playlist_layout.hpp"
#include "sample_edit.hpp"
#ifndef __APPLE__
#include <shobjidl.h>
#else
#include "macos/platform_mac.hpp"
#endif
#include <tuple>
#include <functional>
#include <gdiplus.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>
#include <windowsx.h>
#include <deque>
#include <sstream>
#include <iomanip>
#include <map>
#include <set>
#include "localization.hpp"
#include "ui_typography.hpp"
// Translate presentation only; files, MIDI, VST parameters and project data stay unchanged.
#define AppendMenuW pluto::ui::appendMenu
#define MessageBoxW pluto::ui::messageBox
#define CreateWindowExW pluto::ui::createWindow
#define SetWindowTextW pluto::ui::setText
#define SetDlgItemTextW pluto::ui::setItemText
#define SendMessageW pluto::ui::send
#define SendDlgItemMessageW pluto::ui::sendItem
#define TrackPopupMenu pluto::ui::trackPopupMenu
#include "ui_prompt.hpp"
#include "oracle_picker.hpp"
#include "performance.hpp"
#include "link_sync.hpp"
#include "production.hpp"
#include "host_extensions.hpp"

using namespace pluto;
using namespace Gdiplus;
namespace {
using pluto::Point;using pluto::Pattern;using pluto::Marker;
Color bg(255,14,14,20), panel(255,22,21,29), raised(255,30,27,37), lineColor(255,47,41,54), textColor(255,234,225,235), muted(255,139,131,150), crimson(255,215,67,98);
Color barGridColor(255,76,46,65);
Color colors[]={Color(255,215,67,98),Color(255,153,120,215),Color(255,205,151,94),Color(255,95,166,157),Color(255,123,143,206)};
Color alpha(Color c,int a){return Color((BYTE)a,c.GetR(),c.GetG(),c.GetB());}
std::wstring number(double value,int precision=0){wchar_t out[384];int n=swprintf(out,384,L"%.*f",precision,value);return n>0?std::wstring(out,n):L"";}
struct Rect {float x=0,y=0,w=0,h=0;bool contains(float a,float b)const{return a>=x&&a<=x+w&&b>=y&&b<=y+h;}RectF f()const{return RectF(x,y,w,h);}};
enum Action{None,Play,Stop,Record,TempoDown,TempoUp,Loop,Motion,Open,Save,Export,New,Demo,Tab,Select,Mute,Solo,Volume,Pan,Devices,Plugins,Import,PluginSlot,RemovePlugin,Route,ChannelDown,ChannelUp,AutoEnable,AutoTarget,ClearAuto,ZoomOut,ZoomIn,Snap,PatternDown,PatternUp,Undo,Redo,BarsDown,BarsUp,OctDown,OctUp,AddTrack,TrackPrev,TrackNext,TrackMenu,SlotPrev,SlotNext,BypassPlugin,MovePluginUp,MovePluginDown,PatternMenu,NewPattern,SendMenu,ArmAudio,MonitorAudio,AudioParam,EditorTools,PatternPlayback,ExchangeMidi,ClickMenu,MenuBar,MenuCommand,BrowserToggle,CloseSettings,SettingsTab,AnimationChoice,AutosaveChoice,ReplayIntro,SettingToggle,BrowserTab,BrowserSub,BrowserSearch,BrowserClear,BrowserParent,BrowserRoots,BrowserItem,BrowserPreview,BrowserLoad,AddSoundFolder,AddPluginFolder,RescanCatalog,InstrumentSlot,PianoChannel,PianoTool,PianoTools,PianoSnap,PianoStamp,PianoScale,PianoGhost,PianoProperty,PianoZoomIn,PianoZoomOut,AudioTools,AudioPlay,AudioStop,AudioSlice,AudioAnalyze,AudioPitch,AudioStretch,AudioExport,AudioPad,AudioToPattern,AudioZoomIn,AudioZoomOut,SequencerPagePrev,SequencerPageNext,CloseExport,CancelExport,StartExport,ExportRange,ExportRate,ExportDepth,ExportChannels,ExportTail,ExportNormalize,ExportDither,ThemeChoice,ZoomChoice,PanelSplitter,TempoDisplay,AddTrackCount,ExportFormat,ExportQuality,MaximizePane,NavScrollbar,WorkflowTools,LanguageChoice,CountInLength,SidechainGain,SidechainLinkMenu,SidechainAdd,SidechainPage,SidechainRemove,MixerSource,MixerInput,MixerFreeze,FolderSelect,FolderEdit,FolderRemove,FolderUp,FolderDown,FolderPage,ClosePane,AutomationChannel,AutomationZoom,MixerGroup,MixerPeak,MixerFxPage,MixerExactVolume,ProjectFolderNew,ProjectFolderGroup,ProjectFolderToggle,ProjectTreeTrack,PlaylistTrackResize,BrowserStar,AudioSeparate,AudioLabEditor,ArrangerCommand,DiscoverPluginFolders,PlaylistMarker,SequencerZoom,OpenGenerator,GeneratorCommand,OpenDesk,DeskCommand,DeskRecallLength,PlaylistStretch,FrameLimitChoice,EditorResize,PianoOctaves,SequencerBars,SidechainMode,HeaderFold,StudioMenu,PianoToolbarToggle,PianoToolbarMenu,PianoTimeStep,PianoExpressionToggle,ScalarSlider,AutoTool,AutoQuantize,AutoGrid,AutoTempo,AutoOverlay,AddFx,ToggleFx,ChannelEq,ChannelMode,AddBus,PlaylistCustomize,ChannelAutomation,ClearSource,TimeSignature,PaletteChoice,PaletteClose,AutoLastTouched,AutoLaneSelect,MixerRoutePort,QuickFind,QuickItem,SongMap,PlayFollow,FitMusic,AutoShapes,LabControl,SequenceMap};
struct Hit{Action action;Rect rect;int index=0,extra=0;std::wstring label;};
struct PaintResources{
    Bitmap*planet=nullptr;
    std::map<ARGB,std::unique_ptr<SolidBrush>>brushes;std::map<std::pair<ARGB,float>,std::unique_ptr<Pen>>pens;
    SolidBrush*brush(Color c){auto&b=brushes[c.GetValue()];if(!b)b=std::make_unique<SolidBrush>(c);return b.get();}
    Pen*pen(Color c,float width){auto&p=pens[{c.GetValue(),width}];if(!p)p=std::make_unique<Pen>(c,width);return p.get();}
    std::array<std::unique_ptr<StringFormat>,7>formats;
    StringFormat*format(int align,bool typographic=false,bool mono=false){int key=mono?6:align+(typographic?3:0);auto&f=formats[key];if(!f){f=typographic?std::make_unique<StringFormat>(StringFormat::GenericTypographic()):std::make_unique<StringFormat>();f->SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);f->SetLineAlignment(StringAlignmentCenter);f->SetFormatFlags(StringFormatFlagsNoWrap);f->SetTrimming(StringTrimmingNone);}return f.get();}
    void trim(){if(brushes.size()>512)brushes.clear();if(pens.size()>512)pens.clear();}
};
struct Painter{
    Graphics&g;std::map<int,std::unique_ptr<Font>>&fonts;PaintResources*resources=nullptr;
    Painter(Graphics&graphics,std::map<int,std::unique_ptr<Font>>&f,PaintResources*cache=nullptr):g(graphics),fonts(f),resources(cache){g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(
#ifdef __APPLE__
        TextRenderingHintAntiAliasGridFit
#else
        TextRenderingHintAntiAlias
#endif
        );}
    void fill(Rect r,Color color,float radius=0){if(r.w<=0||r.h<=0||color.GetA()==0)return;auto draw=[&](SolidBrush*brush){if(radius<=0){g.FillRectangle(brush,r.f());return;}float d=std::min(radius*2,std::min(r.w,r.h));GraphicsPath path;
        path.AddArc(r.x,r.y,d,d,180,90);path.AddArc(r.x+r.w-d,r.y,d,d,270,90);path.AddArc(r.x+r.w-d,r.y+r.h-d,d,d,0,90);path.AddArc(r.x,r.y+r.h-d,d,d,90,90);path.CloseFigure();g.FillPath(brush,&path);};if(resources)draw(resources->brush(color));else{SolidBrush fallback(color);draw(&fallback);}}
    void line(float x,float y,float xx,float yy,Color c,float width=1){if(resources){g.DrawLine(resources->pen(c,width),x,y,xx,yy);return;}Pen pen(c,width);g.DrawLine(&pen,x,y,xx,yy);}
    Font* face(float size,bool bold=false){
        int key=int(std::round(size*10))*2+bold;
        auto& current=fonts[key];
        if(!current)current=ui::makeInterfaceFont(key/2/10.f,bold);
        return current.get();
    }
    float labelWidth(const std::wstring& label,float size,bool bold=false){
        struct Extent { std::wstring label;float size,width;bool bold; };
        thread_local std::unordered_multimap<size_t,Extent> widths;
        auto hash=std::hash<std::wstring>{}(label) ^ (size_t(std::round(size*10))<<3) ^ size_t(bold);
        auto items=widths.equal_range(hash);
        for(auto item=items.first;item!=items.second;++item){
            auto& e=item->second;
            if(e.label==label&&e.size==size&&e.bold==bold)return e.width;
        }
        Gdiplus::RectF bounds{};
        auto* format=Gdiplus::StringFormat::GenericTypographic();
        g.MeasureString(label.c_str(),-1,face(size,bold),PointF(0,0),format,&bounds);
        if(widths.size()>=4096)widths.clear();
        widths.emplace(hash,Extent{label,size,bounds.Width,bold});
        return bounds.Width;
    }
    void text(const std::wstring& value,Rect r,float size=12,Color color=textColor,bool bold=false,int align=0,bool localize=true){
        if(r.w<=0||r.h<=0||value.empty())return;
        auto label=localize?ui::actionCaption(ui::translate(value)):value;
        if(label.find(L'\n')!=label.npos){
            // CoreText draws a single line. Use the same baselines on both platforms.
            auto count=1+std::count(label.begin(),label.end(),L'\n');
            float step=std::min(size*1.48f,r.h/float(count));
            float y=r.y+(r.h-step*count)*.5f;
            std::wistringstream stream(label);
            for(std::wstring row;std::getline(stream,row);y+=step)
                text(row,{r.x,y,r.w,step},size,color,bold,align,false);
            return;
        }
        float measured=labelWidth(label,size,bold&&size>=11.5f);
        float fit=measured>r.w-2&&measured>0?std::max(size*.83f,size*(r.w-2)/measured):size;
        bool fitsAtMinimum=measured*fit/size<=r.w;
        if(!fitsAtMinimum)align=0;
        auto* font=face(fit,bold&&fit>=11.5f);
        if(resources){g.DrawString(label.c_str(),-1,font,r.f(),resources->format(align,true),resources->brush(color));return;}
        SolidBrush brush(color);
        StringFormat format(StringFormat::GenericTypographic());
        format.SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);
        format.SetLineAlignment(StringAlignmentCenter);
        format.SetFormatFlags(StringFormatFlagsNoWrap);
        format.SetTrimming(StringTrimmingNone);
        g.DrawString(label.c_str(),-1,font,r.f(),&format,&brush);
    }
    void mono(const std::wstring& value,Rect r,float size=21,Color color=textColor,bool bold=false){
        if(value.empty())return;
        // A shared face and fixed digit advance keep time displays stable during playback.
        auto units=[](wchar_t ch){return ch==L'.'?.30f:ch==L'/'?.46f:.68f;};
        float length=0;
        for(auto ch:value)length+=units(ch);
        size=std::min(size,(r.w-4.f)/length);
        auto* font=face(size,bold);
        float x=r.x+(r.w-size*length)*.5f;
        auto draw=[&](auto* format,auto* brush){
            for(wchar_t ch:value){
                const float advance=size*units(ch);
                const wchar_t glyph[]={ch,0};
                Rect slot{x-2,r.y,advance+4,r.h};
                g.DrawString(glyph,1,font,slot.f(),format,brush);
                x+=advance;
            }
        };
        if(resources){draw(resources->format(1,true),resources->brush(color));return;}
        SolidBrush brush(color);StringFormat format(StringFormat::GenericTypographic());
        format.SetAlignment(StringAlignmentCenter);format.SetLineAlignment(StringAlignmentCenter);
        format.SetFormatFlags(StringFormatFlagsNoWrap);format.SetTrimming(StringTrimmingNone);
        draw(&format,&brush);
    }
    void circle(float x,float y,float radius,Color c){SolidBrush b(c);g.FillEllipse(&b,x-radius,y-radius,radius*2,radius*2);}
    void bat(float x,float y,float scale,Color c){
        if(ui::drawBrandArtwork(g,RectF(x-24*scale,y-24*scale,48*scale,48*scale),c.GetA()/255.f))return;
        if(resources&&resources->planet){ImageAttributes attr;ColorMatrix matrix{};for(int i=0;i<5;i++)matrix.m[i][i]=1;matrix.m[3][3]=c.GetA()/255.f;attr.SetColorMatrix(&matrix);auto*image=resources->planet;g.DrawImage(image,RectF(x-24*scale,y-24*scale,48*scale,48*scale),0,0,image->GetWidth(),image->GetHeight(),UnitPixel,&attr);return;}

        auto state=g.Save();float r=17*scale;
        Pen atmosphere(alpha(c,int(c.GetA()*.65f)),1.0f*scale);g.DrawEllipse(&atmosphere,x-r-2*scale,y-r-2*scale,(r+2*scale)*2,(r+2*scale)*2);
        LinearGradientBrush surface(PointF(x-r,y-r),PointF(x+r,y+r),Color(c.GetA(),191,156,151),Color(c.GetA(),78,57,91));g.FillEllipse(&surface,x-r,y-r,r*2,r*2);
        SolidBrush terrain(Color(BYTE(c.GetA()*.32f),62,49,71));g.FillEllipse(&terrain,x-r*.87f,y-r*.12f,r*1.35f,r*.84f);
        GraphicsPath heart;float h=r*.91f;heart.AddBezier(x+r*.16f,y-r*.06f,x-h*.12f,y-h*.81f,x-h*.97f,y-h*.57f,x-h*.66f,y+h*.01f);
        heart.AddBezier(x-h*.66f,y+h*.01f,x-h*.47f,y+h*.43f,x+h*.02f,y+h*.66f,x+h*.16f,y+h*.88f);
        heart.AddBezier(x+h*.16f,y+h*.88f,x+h*.38f,y+h*.48f,x+h*.86f,y+h*.15f,x+h*.87f,y-h*.17f);
        heart.AddBezier(x+h*.87f,y-h*.17f,x+h*.96f,y-h*.74f,x+h*.34f,y-h*.75f,x+r*.16f,y-r*.06f);heart.CloseFigure();
        SolidBrush ice(Color(c.GetA(),255,246,226));g.FillPath(&ice,&heart);g.Restore(state);
    }
};
struct App{
    bool profileUi=false;std::array<double,7>paintPhases{};uint64_t paintCalls=0;
    PaintResources paintResources;
    FramePacer framePacer;int frameLimit=60;
    HANDLE installedMutex=nullptr;HWND window=nullptr,deviceWindow=nullptr;float width=1440,height=860,scale=1;ULONG_PTR gdipToken=0;
    Project project;Engine engine;PluginRack plugins;SettingsStore settingsStore;
    AppPaths paths=AppPaths::current();fs::path root=paths.data,stateRoot=paths.state,projectPath,recoveryPath;std::deque<Project>undoStack,redoStack;bool modified=false,pendingPublish=false,recording=false,motion=true,snapping=true,patternPreview=false,countInMidi=true,boxSelectTool=false;
    int selected=0,mode=0,octave=48,selectedNote=-1,selectedClip=-1,trackOffset=0,slotOffset=0,mixerPageTracks=9;std::atomic<int>liveTrack{0};
    bool transportCompact=false;float headerHitOffset=0;
    static constexpr float menuBarHeight(){
#ifdef __APPLE__
        return 0.f;
#else
        return 26.f;
#endif
    }
    float headerLift()const{
        const float spacingSaved=menuBarHeight()==0.f?(transportCompact?5.f:10.f):0.f;
        return (transportCompact?36.f:0.f)+spacingSaved;
    }
    float workspaceTop()const{return menuBarHeight()-headerLift();}
    std::vector<Hit>hits;std::map<int,std::unique_ptr<Font>>fonts;Rect work,arrangement,autoLane,piano,velocity;float trackHeight=38,pianoRow=18;
    double visibleBars=8,viewStart=0;Hit drag{};int dragIndex=-1;double dragStartBeat=0,oldBeat=0;float dragStartX=0,dragStartY=0,oldValue=0;Rect selectionBox{};std::set<int>selectionBase;int oldPitch=60;bool editGesture=false,resizeNote=false;
    std::set<int>noteSelection;std::vector<Note>noteClipboard;std::vector<std::pair<int,Note>>gestureNotes;std::vector<Clip>clipClipboard;std::optional<Pattern>clipPatternClipboard;std::shared_ptr<Sample>clipSampleClipboard;double editCursorBeat=0,seekPreview=-1;
    std::wstring status=L"Space: Play / Pause";ULONGLONG statusTime=0,lastAutosave=0;
    std::wstring desiredInput,desiredOutput,desiredAudio,desiredCapture,desiredInputId,desiredOutputId;bool reconnect=true,audioRecording=false;HMIDIIN midiIn=nullptr;HMIDIOUT midiOut=nullptr;
    int audioRecordTrack=-1;double audioRecordBeat=0;fs::path audioRecordPath;
    std::array<int,7>asioRates{0,44100,48000,88200,96000,176400,192000};std::array<int,8>asioBuffers{0,64,128,256,512,1024,2048,4096};
    std::vector<MidiPort>inputs,outputs;std::vector<AudioPort>audio,capturePorts;std::vector<fs::path>pluginFiles;
    struct IncomingMidi{uint32_t message;int track;double beat;};Mpsc<IncomingMidi,1024>incomingMidi;std::array<std::atomic<int>,2048>inputNoteTracks{};
    std::array<int,256>keyPitch{},keyTrack{};std::map<int,std::pair<double,float>>recordNotes;
    int countInBars=1;int lastAudioState=-99,lastCaptureState=0;std::wstring midiTopology;double preparedRate=48000;ULONGLONG lastDspUiRefresh=0;
    #include "workstation_state.inc"
    #include "workstation_upgrade.inc"
    #include "source_removal.inc"
    #include "feedback_workflow.inc"
    #include "tempo_warp_cache.inc"
    #include "library_folders.inc"
    #include "stem_ui.inc"
    #include "project_pool.inc"
    #include "project_loading.inc"
    #include "loading_ui.inc"
    #include "project_import.inc"
    #include "controller_ui.inc"
    #include "production_ui.inc"
    #include "hover_ui.inc"
    App(){project=emptyProject();recoveryPath=root/L"projects"/(L"recovery-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".pluto");for(auto&track:inputNoteTracks)track=-1;keyPitch.fill(-1);}
    ~App(){stopAudioImports();if(projectLoadWorker.joinable())projectLoadWorker.join();if(tempoWarpThread.joinable())tempoWarpThread.join();releaseBackBuffer();framePacer.stop();playlistWaveforms.stop();if(warpWorker.joinable())warpWorker.join();exportControl.cancel=true;if(exportWorker.joinable())exportWorker.join();catalogCancel=true;if(catalogWorker.joinable())catalogWorker.join();if(sampleWorker.joinable())sampleWorker.join();engine.stop();disconnectMidi();if(installedMutex)CloseHandle(installedMutex);if(ui::brandArtwork==draculaPortrait.get())ui::brandArtwork=nullptr;draculaPortrait.reset();auroraLimb.reset();spaceBackdrop.reset();customBackdrop.reset();fonts.clear();paintResources.brushes.clear();paintResources.pens.clear();for(auto&f:paintResources.formats)f.reset();if(themeBrush)DeleteObject(themeBrush);if(gdipToken)GdiplusShutdown(gdipToken);}
    Track&channel(int index){return index==MasterChannel?project.master:project.tracks.at(index);}
    const Track&channel(int index)const{return index==MasterChannel?project.master:project.tracks.at(index);}
    std::vector<int>channelIds()const{std::vector<int>ids;for(int i=0;i<(int)project.tracks.size();i++)ids.push_back(i);ids.push_back(MasterChannel);return ids;}
    std::vector<Note>&editNotes(Track&t){return patternNotes(t,t.activePattern);}
    double editLength(const Track&t)const{return patternLength(t,t.activePattern);}
    Color trackColor(int index)const{return playlistColor(channel(index).color);}
    int visibleTracks()const{return std::min(8,(int)project.tracks.size()-trackOffset);}
    void normalizeView(){liveTrack=(int)clamp(liveTrack.load(),0,project.tracks.size()-1);if(selected!=MasterChannel)selected=(int)clamp(selected,0,project.tracks.size()-1);trackOffset=(int)clamp(trackOffset,0,std::max(0,(int)project.tracks.size()-(mode==3?mixerPageTracks:1)));}
    void trackMenu(){HMENU menu=CreatePopupMenu();for(int base=0;base<(int)project.tracks.size();base+=16){HMENU group=CreatePopupMenu();for(int i=base;i<std::min(base+16,(int)project.tracks.size());i++)AppendMenuW(group,MF_STRING,1000+i,(number(i+1)+L" / "+pluto::wide(project.tracks[i].name)).c_str());AppendMenuW(menu,MF_POPUP,(UINT_PTR)group,(number(base+1)+L"–"+number(std::min(base+16,(int)project.tracks.size()))).c_str());}AppendMenuW(menu,MF_STRING,2000,L"MASTER");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==2000)select(MasterChannel);else if(id>=1000&&id<1000+(int)project.tracks.size())select(id-1000);}
    void addTracks(int count=1){int available=TrackCount-(int)project.tracks.size();if(available<=0){notify(L"Достигнут лимит: 512 дорожек");return;}if(count<1||count>available){notify(L"Можно добавить от 1 до "+number(available)+L" дорожек");return;}history();int first=(int)project.tracks.size();for(int i=0;i<count;i++)appendTrack(project);select(first);changed();}
    void promptTrackCount(){int available=TrackCount-(int)project.tracks.size();if(available<=0){notify(L"Достигнут лимит дорожек");return;}auto text=TextPrompt::show(window,L"Добавить дорожки — количество от 1 до "+number(available),L"1");if(!text)return;try{size_t read=0;int count=std::stoi(*text,&read);if(read!=text->size())throw std::runtime_error("Enter a whole number of tracks");addTracks(count);}catch(...){notify(L"Введи целое количество дорожек");}}

    void patternMenu(){if(frozenSource())return;finishMidiRecording();if(selected==MasterChannel)return;auto&t=channel(selected);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,(L"1 / "+pluto::wide(t.patternName)).c_str());for(size_t i=0;i<t.patterns.size();i++)AppendMenuW(menu,MF_STRING,2+i,(number(i+2)+L" / "+pluto::wide(t.patterns[i].name)).c_str());AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,1001,L"+ Новый паттерн");AppendMenuW(menu,MF_STRING,1002,L"Дублировать паттерн");AppendMenuW(menu,MF_STRING,1003,L"Переименовать паттерн…");HMENU lengths=CreatePopupMenu();for(int i=0;i<9;i++)AppendMenuW(lengths,MF_STRING,2000+i,(number((1<<i)/4.,2)+L" такта / "+number(1<<i)+L" долей").c_str());AppendMenuW(menu,MF_POPUP,(UINT_PTR)lengths,L"Длина паттерна");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==1001||id==1002){createPattern(id==1002);return;}if(id==1003){auto&name=t.activePattern?t.patterns[t.activePattern-1].name:t.patternName;auto value=TextPrompt::show(window,L"Название паттерна",pluto::wide(name));if(value&&!value->empty()){history();name=utf8(*value);changed();}return;}if(id>=2000&&id<2009){history();double&length=t.activePattern?t.patterns[t.activePattern-1].length:t.patternLength;length=1<<(id-2000);changed();return;}if(id>0&&id<=(int)t.patterns.size()+1){history();t.activePattern=id-1;selectedNote=-1;noteSelection.clear();changed();}}
    void createPattern(bool duplicate){if(frozenSource())return;finishMidiRecording();if(selected==MasterChannel)return;auto&t=channel(selected);if(t.patterns.size()>=255){notify(L"Максимум 256 паттернов на дорожке");return;}history();Pattern pattern;pattern.name="Pattern "+std::to_string(t.patterns.size()+2);pattern.length=editLength(t);if(duplicate)pattern.notes=editNotes(t);t.patterns.push_back(std::move(pattern));t.activePattern=(int)t.patterns.size();selectedNote=-1;noteSelection.clear();changed();}

    void notify(const std::wstring&s){if(window)updateProjectTitle();status=s;statusTime=GetTickCount64();InvalidateRect(window,nullptr,FALSE);}
    void history(){pollChannelEq(true);commitPluginEdits(true);++projectRevision;undoToggleRedo=false;undoStack.push_back(project);stripWarpCaches(undoStack.back());redoStack.clear();modified=true;}
    void changed(){++projectRevision;uiClockDirty=true;poolRevision++;modified=true;pendingPublish=true;InvalidateRect(window,nullptr,FALSE);}
    std::unique_ptr<RenderPlan>buildPlan(bool offline=false){
        if(patternPreview&&selected!=MasterChannel&&!plugins[selected].empty()&&plugins[selected][0]->araActive())patternPreview=false;
        if(!patternPreview||selected==MasterChannel||audioRecording){std::unique_ptr<RenderPlan>plan;
            if(!offline&&monitorLimit>0){
                auto copy=project;auto slots=bypassSlowEffects(copy,plugins,(int)(engine.rate*monitorLimit/1000));
                plan=compile(copy,plugins,engine.uiSnapshot(),engine.rate);plan->liveBypass=std::move(slots);
            }else plan=compile(project,plugins,engine.uiSnapshot(),engine.rate);
            if(audioRecording){plan->loop=takeMode==2;plan->length=takeMode?recordLast:16384;plan->loopEnd=plan->length;plan->loopStart=takeMode?recordFirst:0;}return plan;}
        Project preview=project;for(auto&track:preview.tracks){track.clips.clear();track.solo=false;}
        double length=editLength(channel(selected));if(editingClip()&&clipAudio(channel(selected),*editingClip())){if(auto*clip=editingClip()){preview.tracks[selected].clips={*clip};preview.tracks[selected].clips[0].beat=0;length=clip->length;}}
        else preview.tracks[selected].clips={{0,length,channel(selected).activePattern}};
        preview.loopStart=0;preview.loopEnd=length;preview.tracks[selected].solo=true;preview.bars=std::max(1,barsForEnd(length));auto plan=compile(preview,plugins,engine.uiSnapshot(),engine.rate);plan->length=length;plan->loop=true;return plan;
    }
    #include "ara_app.inc"
    void publish(){if(tempoAutomation&&editGesture){pendingPublish=false;return;}if(!ensureTempoWarpCaches()){pendingPublish=false;return;}bool restart=false,playing=engine.playing;try{syncAraTracks(restart);auto next=buildPlan();auto prior=engine.uiSnapshot();bool tempoChanged=prior&&!prior->clock.sameTiming(next->clock);double cursor=engine.beat;engine.publish(std::move(next));if(tempoChanged)engine.seek=cursor;}catch(const std::exception&e){notify(pluto::wide(e.what()));}if(restart){engine.start(desiredAudio);engine.playing=playing;}pendingPublish=false;}
    void select(int index){
        if(selectionGeneration!=importGeneration){
            selectionGeneration=importGeneration;playlistTracksFocused=false;focusedSourceTrack=-1;routingFocused=false;
            playlistSelectedTracks.clear();pendingRevealTrack=-1;focusedFxTrack=focusedFxSlot=-1;
        }
        uiClockDirty=true;selectedMarker=-1;selected=index==MasterChannel?MasterChannel:(int)clamp(index,0,project.tracks.size()-1);if(selected!=MasterChannel){liveTrack=selected;int page=mode==3?mixerPageTracks:mode==2?sequencerRows():8;if(selected<trackOffset||selected>=trackOffset+page)trackOffset=selected/page*page;if(selected<mixerDockScroll)mixerDockScroll=selected;else if(selected>=mixerDockScroll+std::max(1,mixerPageTracks))mixerDockScroll=std::max(0,selected-mixerPageTracks+1);}revealPlaylistTrack(selected);slotOffset=0;mixerSelection={selected};mixerAnchor=selected;selectedNote=selectedClip=automationPoint=-1;noteSelection.clear();clipSelection.clear();if(patternPreview){if(selected==MasterChannel)patternPreview=false;engine.panic();pendingPublish=true;}octave=selected==1?24:48;InvalidateRect(window,nullptr,FALSE);}
    void addHit(Action a,Rect r,int index=0,int extra=0,const std::wstring&label=L""){r.y+=headerHitOffset;hits.push_back({a,r,index,extra,label});}
    #include "button_icon_policy.inc"
    #include "button_ui.inc"
    #include "cinema_ui.inc"
    #include "workspace_layout.inc"
    #include "piano_toolbar.inc"
    #include "piano_keyboard.inc"
    __attribute__((noinline)) void paint(HDC dc){
        LARGE_INTEGER phaseStart{},phaseFrequency{};if(profileUi){paintPhases.fill(0);QueryPerformanceCounter(&phaseStart);QueryPerformanceFrequency(&phaseFrequency);}auto phase=[&](int i){if(profileUi){LARGE_INTEGER now;QueryPerformanceCounter(&now);paintPhases[i]+=(now.QuadPart-phaseStart.QuadPart)*1000./phaseFrequency.QuadPart;phaseStart=now;}};
        RECT client{};
        if(!dc||!GetClientRect(window,&client)||client.right<=0||client.bottom<=0)return;
        ++paintCalls;
        float minimumWidth=std::max(1180.f,browserWidth+inspectorWidth+686);scale=std::min({GetDpiForWindow(window)/96.f*float(uiZoom),client.right/minimumWidth,client.bottom/(790.f+menuBarHeight())});width=client.right/scale;height=client.bottom/scale-workspaceTop();mixerDockHeight=(float)clamp(mixerDockHeight,90,std::max(90.f,height-523));updateCanvasScroll(client);
        paintResources.trim();
        {
#ifdef __APPLE__
            Graphics graphics(dc);
#else
            ensureBackBuffer(dc,client.right,client.bottom);
            Bitmap surface(paintW,paintH,paintW*4,PixelFormat32bppPARGB,paintPixels);
            Graphics graphics(&surface);
#endif
            graphics.Clear(bg);graphics.ScaleTransform(scale,scale);graphics.TranslateTransform(-canvasScrollX/scale,menuBarHeight()-canvasScrollY/scale);Painter p(graphics,fonts,&paintResources);hits.clear();navBars.clear();mixerStrips.fill(Rect{});mixerFxAreas.fill(Rect{});
            if(uiTheme==3)paintSpaceBackdrop(p,{0,81-headerLift(),width,height-81+headerLift()-30});
            header(p);phase(0);graphics.TranslateTransform(0,-headerLift());float left=leftPanelVisible?(browserVisible?browserWidth:std::min(browserWidth,196.f)):4,right=inspectorVisible?inspectorWidth:0;arrangement=piano=velocity=autoLane=automationPlot=audioWave=instrumentDrop=browserList={};work=editorWorkArea();sizeEditorWork();
            if(uiTheme!=3&&(maximizedPane<5||maximizedPane>6))paintSpaceBackdrop(p,work);
            if(maximizedPane==5)browserPanel(p,width-24);else if(maximizedPane==6)inspector(p,12,width-24);else{
            if(maximizedPane<0){if(leftPanelVisible){if(browserVisible)browserPanel(p,left);else sidebar(p,left);}if(inspectorVisible)inspector(p,width-right-14,right);}
            phase(1);if(!editorVisible)emptyWorkspace(p);else if(mode==0)playlist(p);else if(mode==1)pianoRoll(p);else if(mode==2)sequencer(p);else if(mode==4)audioEditor(p);else if(mode==7)automationEditor(p);else if(mode==9)arrangerView(p);else mixer(p,false);phase(2);
            if(maximizedPane<0)panelSplitters(p);}cinemaPanels(p);navigationChrome(p);editorResizeChrome(p);topMenu(p);phase(3);menuOverlay(p);settingsOverlay(p);exportOverlay(p);drawLaunchOrbit(p);browserDragPreview(p);pluginDragPreview(p);generatorOverlay(p);deskOverlay(p);colorPalette(p);cinemaModals(p);drawHover(p);phase(4);footer(p);toolHint(p);if(quickOpen)quickOverlay(p);phase(5);
        }
        syncStemPanel();
#ifndef __APPLE__
        BitBlt(dc,0,0,client.right,client.bottom,paintBuffer,0,0,SRCCOPY);
#endif
        phase(6);
    }
    float transportCenter()const{return (81.f-headerLift())*.5f;}
    float transportHeight()const{return transportCompact?36.f:50.f;}
    Rect transportPlayButton()const{
        float h=transportCompact?28.f:34.f;
        return {201,transportCenter()-h*.5f,40,h};
    }
    void updateProjectTitle(){
        auto name=project.name=="Untitled"?d(L"Untitled",L"Без названия"):pluto::wide(project.name);
        ui::setTextRaw(window,(name+L" — Pluto").c_str());
    }
    void header(Painter&p){
        const float lift=headerLift(),barHeight=81-lift;
        const auto play=transportPlayButton();
        const float y=play.y,h=play.h,center=y+h*.5f;
        headerHitOffset=lift;
        orbitFinish(p,{0,0,width,barHeight},0,blend(panel,muted,.14f),blend(bg,panel,.57f),3);
        orbitFastener(p,7,8,.95f);orbitFastener(p,width-7,8,-.85f);
        if(uiTheme==3){
            float span=std::min(370.f,width-1060.f);
            if(auroraLimb&&span>=140&&!transportCompact){
                float x=width-150-span,edge=span*.17f;
                ImageAttributes opacity;ColorMatrix m{};for(int i=0;i<5;i++)m.m[i][i]=1;
                m.m[3][3]=.49f;opacity.SetColorMatrix(&m);
                p.g.DrawImage(auroraLimb.get(),RectF(x,0,span,barHeight),std::min(740.f-2*span,1.35f*(370.f-span)),0,span*2,170,UnitPixel,&opacity);
                for(bool right:{false,true}){
                    float a=right?x+span-edge:x;
                    LinearGradientBrush fade(PointF(a,0),PointF(a+edge,0),alpha(panel,right?0:255),alpha(panel,right?255:0));
                    p.g.FillRectangle(&fade,a,0.f,edge,barHeight);
                }
            }
            LinearGradientBrush sky(PointF(0,0),PointF(0,barHeight+1),Color(52,70,111,151),Color(0,70,111,151));
            p.g.FillRectangle(&sky,0.f,0.f,width,barHeight);
        }
        p.line(0,barHeight,width,barHeight,blend(lineColor,rgbColor(0xb67850),.50f));
        p.line(0,barHeight-2,width,barHeight-2,alpha(bg,205));

        // A shared rail fixes the baseline and edge rhythm in both transport sizes.
        const float readoutHeight=transportHeight(),lcdTop=center-readoutHeight*.5f;
        constexpr float rackX=194,rackWidth=138,gap=10;
        constexpr float lcdX=rackX+rackWidth+gap,lcdWidth=340;
        constexpr float playbackX=lcdX+lcdWidth+gap,playbackWidth=196;
        constexpr float levelX=playbackX+playbackWidth+gap;
        const float filesX=width-rackWidth-14;
        const float levelWidth=std::min(190.f,filesX-gap-levelX);
        auto rail=[&](float x,float w,bool display=false){
            Rect outer{x,lcdTop,w,readoutHeight};
            Color copper=blend(rgbColor(0xca9368),lineColor,.63f);
            orbitFinish(p,outer,8,blend(textColor,lineColor,.46f),blend(copper,rgbColor(0x8c522c),.46f));
            p.fill({x+1,lcdTop+1,w-2,readoutHeight-2},rgbColor(0x03070b),7);
            Rect inner{x+3,lcdTop+3,w-6,readoutHeight-6};
            orbitFinish(p,inner,6,display?blend(bg,rgbColor(0x092e2b),.58f):blend(raised,muted,.16f),display?rgbColor(0x030f12):blend(bg,panel,.53f),5);
            p.line(x+10,lcdTop+3,x+w-10,lcdTop+3,alpha(textColor,72));
            p.line(x+10,lcdTop+readoutHeight-3,x+w-10,lcdTop+readoutHeight-3,alpha(copper,140));
        };
        orbitBrand(p,center);
        rail(rackX,rackWidth);rail(lcdX,lcdWidth,true);rail(playbackX,playbackWidth);
        rail(levelX,levelWidth);rail(filesX,rackWidth);
        transportMeters(p,{levelX,lcdTop,levelWidth,readoutHeight});
        button(p,engine.playing?L"Ⅱ":L"▶",play,Play,engine.playing);
        button(p,L"■",{play.x+42,y,40,h},Stop);
        button(p,L"●",{play.x+84,y,40,h},Record,recording);
        const auto& clock=displayClock();
        const double currentBeat=engine.beat.load();
        const auto position=clock.musical(currentBeat);
        const auto meter=clock.meterAt(currentBeat);
        const double bpm=engine.playing?clock.bpmAt(currentBeat):project.bpm;
        auto padded=[](long long value,size_t places){
            auto digits=std::to_wstring(value);
            if(digits.size()<places)digits.insert(0,places-digits.size(),L'0');
            return digits;
        };
        // Both rows are defined by the same five edges, independent of the text.
        constexpr float edges[]={0,72,128,184,268,lcdWidth};
        const std::wstring labels[]={d(L"BAR",L"ТАКТ"),d(L"BEAT",L"ДОЛЯ"),d(L"TICK",L"ТИК"),L"BPM",d(L"METER",L"РАЗМЕР")};
        const std::wstring values[]={padded(position.bar,4),padded(position.beat,2),padded(position.tick/10,2),
            number(bpm,std::abs(bpm-std::round(bpm))>.0001?2:0),number(meter.numerator)+L"/"+number(meter.denominator)};
        const float numberHeight=transportCompact?20.f:26.f,labelHeight=transportCompact?13.f:16.f;
        const float numberCenter=center-(transportCompact?6.f:8.f),labelCenter=center+(transportCompact?9.f:11.f);
        for(int i=0;i<5;++i){
            const float x=lcdX+edges[i],w=edges[i+1]-edges[i];
            counterNumbers[i]={x,numberCenter-numberHeight*.5f,w,numberHeight};
            counterLabels[i]={x,labelCenter-labelHeight*.5f,w,labelHeight};
            if(i==3)p.fill({x+1,lcdTop+2,w-2,readoutHeight-4},alpha(crimson,12),4);
            if(i)p.line(x,lcdTop+6,x,lcdTop+readoutHeight-6,blend(lineColor,muted,.14f));
            p.mono(values[i],counterNumbers[i],transportCompact?15.5f:18.f,i==3?crimson:blend(textColor,crimson,.41f),true);
            p.text(labels[i],counterLabels[i],transportCompact?9.5f:10.5f,blend(muted,textColor,.30f),false,1,false);
        }
        tempoRect={counterNumbers[3].x,lcdTop,counterNumbers[3].w,readoutHeight};
        addHit(TempoDisplay,tempoRect);tempoRect.y+=lift;
        addHit(TimeSignature,{counterNumbers[4].x,lcdTop,counterNumbers[4].w,readoutHeight},0,0,L"Time signature");
        button(p,L"Loop",{playbackX+6,y,40,h},Loop,project.loop);
        metronomeButton(p,{playbackX+49,y,48,h});
        p.line(playbackX+102,y+4,playbackX+102,y+h-4,lineColor);
        button(p,patternPreview?L"PAT":L"SONG",{playbackX+108,y,82,h},PatternPlayback,patternPreview);
        button(p,L"",{filesX+7,y,40,h},HeaderFold,transportCompact);
        button(p,L"Open",{filesX+49,y,40,h},Open);
        button(p,L"Save",{filesX+91,y,40,h},Save);

        constexpr float toolsHeight=30;
        const float toolsY=93-lift;
        const float tabStart=std::round(width*.5f-184),tabGap=5;
        p.fill({10,toolsY-4,148,38},alpha(panel,176),12);
        p.fill({tabStart-6,toolsY-4,380,38},alpha(lineColor,148),13);
        p.fill({tabStart-5,toolsY-3,378,36},blend(bg,panel,.65f),12);
        p.line(tabStart+262,toolsY+6,tabStart+262,toolsY+24,lineColor);
        p.fill({width-162,toolsY-4,153,38},alpha(panel,176),12);
        quickButton(p,{172,toolsY,std::min(187.f,tabStart-191),toolsHeight});
        button(p,L"Browser",{17,toolsY,42,toolsHeight},BrowserToggle,leftPanelVisible);
        button(p,L"↶",{73,toolsY,36,toolsHeight},Undo);
        button(p,L"↷",{114,toolsY,36,toolsHeight},Redo);
        const wchar_t* tabs[]={L"Playlist",L"Piano roll",L"Sequencer",L"Mixer",L"Automation"};
        const int panes[]={0,1,2,3,7};
        constexpr std::array<float,5> desired={48,48,48,48,48};
        float factor=1.f;
        float tabX=tabStart;
        for(size_t i=0;i<desired.size();i++){
            float tabWidth=desired[i]*factor;
            button(p,tabs[i],{tabX,toolsY,tabWidth,toolsHeight},Tab,editorVisible&&mode==panes[i],panes[i]);
            tabX+=tabWidth+tabGap;
        }
        button(p,L"Studio ▾",{tabX+2,toolsY,48,toolsHeight},StudioMenu,(deskOpen&&deskTab!=6)||(editorVisible&&(mode==4||mode==9)));
        button(p,L"Production Tools",{tabX+55,toolsY,48,toolsHeight},OpenDesk,deskOpen&&deskTab==6,6);if(failedTrack>=0)p.circle(tabX+96,toolsY+5,4,Color(255,255,140,56));
        button(p,L"☾",{width-155,toolsY,36,toolsHeight},Motion,motion);
        button(p,L"Audio / MIDI",{width-106,toolsY,42,toolsHeight},Devices);
        button(p,L"Plugins",{width-58,toolsY,42,toolsHeight},Plugins);
        headerHitOffset=0;
    }
    void sidebar(Painter&p,float width){
        normalizeView();p.fill({12,144,width-12,height-178},panel,8);p.text(pluto::wide(project.name)+(modified?L"  •":L""),{26,155,width-35,26},15,textColor,true,0,false);
        p.text(number(project.tracks.size())+L" / 512 TRACKS",{26,183,width-35,17},9,muted);
        button(p,L"‹",{24,216,25,23},TrackPrev);button(p,number(trackOffset+1)+L"–"+number(trackOffset+visibleTracks()),{55,216,width-101,23},TrackMenu);button(p,L"›",{width-39,216,25,23},TrackNext);
        for(int row=0;row<visibleTracks();row++){int index=trackOffset+row;auto&t=channel(index);Rect rect{20,247.f+row*39,width-28,35};if(index==selected)p.fill(rect,alpha(trackColor(index),25),6);p.fill({rect.x+6,rect.y+7,3,21},trackColor(index),1);
            p.text(number(index+1),{rect.x+15,rect.y+5,25,23},9,muted);p.text(pluto::wide(t.name),{rect.x+42,rect.y+1,rect.w-48,22},11,index==selected?textColor:muted,index==selected,0,false);
            p.text(t.sample?L"AUDIO":t.external?L"EXTERNAL MIDI":L"PAT "+number(t.activePattern+1)+L" / VST "+number(plugins[index].size()),{rect.x+42,rect.y+22,rect.w-48,10},7,muted);addHit(Select,rect,index);
        }
        button(p,L"MASTER  /  "+number(plugins[MasterChannel].size())+L" FX",{24,height-214,width-36,29},Select,selected==MasterChannel,MasterChannel);
        button(p,L"+",{24,height-178,width-92,27},AddTrack);button(p,d(L"Add tracks",L"Добавить дорожки"),{width-60,height-178,48,27},AddTrackCount);button(p,L"Import / MIDI ▾",{24,height-144,width-36,27},Import);
        button(p,L"Новый проект",{24,height-110,width-36,26},New);
    }
    void inspectorSlider(Painter&p,float x,float y,float w,float value,Color color,bool bipolar){
        float v=std::clamp(value,0.f,1.f),pos=x+w*v;
        for(int i=0;i<=10;i++){
            float tick=x+w*i/10;
            p.line(tick,y-8,tick,y-6,i==5?muted:lineColor);
        }
        p.fill({x-2,y-3.5f,w+4,7},rgbColor(0x070b0e),3.5f);p.fill({x,y-1.6f,w,3.2f},lineColor,1.6f);
        float start=x+(bipolar?w*.5f:0.f);
        if(std::abs(pos-start)>0.1f)p.fill({std::min(pos,start),y-1.6f,std::abs(pos-start),3.2f},color,1.6f);
        orbitThumb(p,pos,y,5.2f);
    }
    void orbitThumb(Painter&p,float x,float y,float r){
        p.circle(x,y+1,r+1.55f,rgbColor(0x040609));
        p.circle(x,y,r+.7f,rgbColor(0x5c5148));
        LinearGradientBrush pearl(PointF(x,y-r),PointF(x,y+r),rgbColor(0xffefd7),rgbColor(0xc1aa8d));
        p.g.FillEllipse(&pearl,x-r,y-r,2*r,2*r);
        p.line(x-r*.45f,y-r*.61f,x+r*.45f,y-r*.61f,alpha(textColor,186));
    }
    void inspector(Painter&p,float x,float width){auto&t=channel(selected);Color c=trackColor(selected);bool master=selected==MasterChannel,source=pluginExists(selected,0)&&(plugins[selected][0]->instrument()||plugins[selected][0]->araActive());glassCard(p,{x,144,width,height-178},c);
        inspectorDetails(p,x,width,c,master);
        p.text(master?L"MASTER":pluto::wide(t.name),{x+13,177,width-26,28},17,textColor,true,0,master);
        if(!master)p.text(L"SOURCE / INSTRUMENT",{x+13,218,width-26,17},12,muted,false);instrumentDrop={x+13,241,width-26,31};bool removableSource=hasTrackSource(selected);instrumentDrop.w-=removableSource?29:0;if(!master)button(p,t.bus?L"Bus / Aux":t.audioInput?L"Input / "+inputLabel(t):source?pluto::wide(plugins[selected][0]->info.name):!t.zones.empty()?d(L"Layers ",L"Слои ")+number(t.zones.size()):t.sampler?L"Sampler":L"+ VST / Sample / Input",instrumentDrop,InstrumentSlot,t.audioInput||source||t.sampler||!t.zones.empty(),selected,c);if(removableSource)sourceRemoveButton(p,{x+width-38,241,25,31},selected);
        float bw=(width-44)/4;button(p,L"M",{x+13,282,bw,25},Mute,t.mute,selected);if(!master){button(p,L"S",{x+19+bw,282,bw,25},Solo,t.solo,selected);button(p,L"REC",{x+25+bw*2,282,bw,25},ArmAudio,t.armed,selected);button(p,L"MON",{x+31+bw*3,282,bw,25},MonitorAudio,t.monitor,selected);}
        p.text(L"VOLUME",{x+13,320,80,19},12,muted,false);p.text(t.volume>0?number(20*log10(t.volume),1)+L" dB":L"−∞",{x+94,320,width-107,19},12,textColor,false,2);float vy=354,vw=width-34;inspectorSlider(p,x+17,vy,vw,t.volume/1.5f,c,false);addHit(Volume,{x+13,vy-8,width-26,16},selected);
        p.text(L"PAN",{x+13,377,85,20},12,muted,false);p.text(t.pan==0?L"CENTER":number(std::abs(t.pan)*100)+(t.pan<0?L" L":L" R"),{x+98,377,width-111,20},12,textColor,false,2);inspectorSlider(p,x+17,414,width-34,(t.pan+1)/2,c,true);addHit(Pan,{x+13,406,width-26,16},selected);
        eqPreview(p,{x+13,437,width-26,30},selected);button(p,L"+FX",{x+13,476,36,25},AddFx,false,selected);button(p,t.fxCollapsed?number(effectCount(selected))+L" FX":L"Hide FX",{x+55,476,width-68,25},ToggleFx,t.fxCollapsed,selected);
        float rackBottom=height-146;int rows=std::max(1,std::min(10,(int)((rackBottom-510)/27)));float rackHeight=rows*27.f;int count=(int)plugins[selected].size();fxScroll[selected]=clamp(fxScroll[selected],0,std::max(0,count-rows));if(!t.fxCollapsed){Rect area{x+13,510,width-26,rackHeight};size_t fxHits=hits.size();auto state=p.g.Save();p.g.SetClip(area.f(),CombineModeIntersect);for(int row=(int)std::floor(fxScroll[selected]);row<std::min(count,(int)std::ceil(fxScroll[selected])+rows);row++)fxTile(p,{area.x,area.y+(float)(row-fxScroll[selected])*27,area.w-(count>rows?12:0),24},selected,row);p.g.Restore(state);clipHits(fxHits,area);if(count>rows)navBar(p,{area.x+area.w-9,area.y,9,area.h},1000+selected,fxScroll[selected],count,rows,true);}
        if(!master){button(p,t.output==MasterChannel?L"Output → Master":L"Output → "+pluto::wide(channel(t.output).name),{x+13,height-132,width-26,25},Route,false,selected);button(p,d(L"Sends",L"Посылы")+L"  ·  "+number(t.sends.size()),{x+13,height-101,width-26,25},SendMenu,false,selected);}button(p,t.automationRead?L"Automation: READ":L"Automation: OFF",{x+13,height-69,width-26,25},ChannelAutomation,t.automationRead,selected);
    }
    void section(Painter&p,const std::wstring&name,const std::wstring&hint){p.text(name,{work.x,work.y,work.w-160,25},12,textColor,true);p.text(hint,{work.x,work.y+28,work.w-210,18},10,muted);if(selected!=MasterChannel&&!channel(selected).sample){button(p,L"PAT "+number(channel(selected).activePattern+1)+L" ▾",{work.x+work.w-160,work.y+29,117,23},PatternMenu);button(p,L"+",{work.x+work.w-34,work.y+29,34,23},NewPattern);}}
    void drawAutomation(Painter&p){auto&t=channel(selected);Color c=trackColor(selected);p.fill(autoLane,panel,5);
        for(int i=0;i<5;i++){float y=autoLane.y+autoLane.h*i/4;p.line(autoLane.x,y,autoLane.x+autoLane.w,y,alpha(lineColor,120));}
        std::vector<PointF>curve;for(float x=0;x<=autoLane.w;x+=2){double b=viewStart+x/autoLane.w*visibleBars*4;curve.emplace_back(autoLane.x+x,autoLane.y+(1-automationAt(t.automation,b))*(autoLane.h-12)+6);}
        if(curve.size()>1){Pen pen(t.automationEnabled?c:muted,1.7f);p.g.DrawLines(&pen,curve.data(),(INT)curve.size());}
        for(auto&v:t.automation){float x=autoLane.x+(float)((v.beat-viewStart)/(visibleBars*4))*autoLane.w;if(x>=autoLane.x&&x<=autoLane.x+autoLane.w)p.circle(x,autoLane.y+(1-v.value)*(autoLane.h-12)+6,3,t.automationEnabled?c:muted);}
        p.text(L"Рисуй мышью · ПКМ — стереть",{autoLane.x+8,autoLane.y+autoLane.h-19,230,16},8,muted);
    }
    void drawPlayhead(Painter&p,Rect area,double length,double start=0){if(mode!=0&&!engine.playing&&engine.beat==0)return;double beat=seekPreview>=0?seekPreview:engine.beat.load();if(mode==1&&selected!=MasterChannel)beat=std::fmod(beat,editLength(channel(selected)));float x=area.x+(float)((beat-start)/length)*area.w;if(x<area.x||x>area.x+area.w)return;float y=area.y-10;
        if(engine.playing&&animationLevel>0)p.line(x,area.y,x,area.y+area.h,alpha(crimson,33),5);
        p.line(x,y,x,area.y+area.h,blend(textColor,crimson,.35f),1.35f);
        PointF head[]={{x-5,y},{x+5,y},{x,y+6}};SolidBrush pointer(crimson);p.g.FillPolygon(&pointer,head,3);}
    #include "editor_resize.inc"
    #include "sequencer_ui.inc"
    std::shared_ptr<Sample>editingSample()const{if(selected==MasterChannel)return {};auto&t=channel(selected);if(!t.sampler&&!t.clips.empty()){int i=(int)clamp(selectedClip<0?0:selectedClip,0,t.clips.size()-1);if(auto audio=clipAudio(t,t.clips[i]))return audio->missing?nullptr:audio;}return t.sample&&t.sample->missing?nullptr:t.sample;}
    Clip*editingClip(){if(selected==MasterChannel||channel(selected).clips.empty())return nullptr;auto&clips=channel(selected).clips;return &clips[(size_t)clamp(selectedClip<0?0:selectedClip,0,clips.size()-1)];}
    void audioParameter(int parameter){finishAudioRecording();auto*clip=editingClip();if(!clip||selected==MasterChannel||!editingSample())return;double values[]={clip->offset,clip->length,clip->gain>0?20*log10(clip->gain):-60,clip->fadeIn,clip->fadeOut};const wchar_t*labels[]={L"Начало аудиоклипа, секунды",L"Длина аудиоклипа, доли",L"Усиление клипа, dB",L"Fade in, секунды",L"Fade out, секунды"};if(parameter<0||parameter>4)return;auto result=TextPrompt::show(window,labels[parameter],number(values[parameter],3));if(!result)return;try{std::replace(result->begin(),result->end(),L',',L'.');double value=std::stod(*result);if(!std::isfinite(value))throw std::runtime_error("Invalid number");history();auto&sample=*editingSample();double duration=sample.left.size()/double(sample.rate);if(parameter==0){clip->warp=false;clip->warpAudio.reset();clip->warpReference.reset();clip->warpPoints.clear();clip->offset=clamp(value,0,std::max(0.,duration-.001));clip->length=std::min(clip->length,audioBeatLength(project,clip->beat,duration-clip->offset));}else if(parameter==1){double old=clip->length;clip->length=clamp(value,.001,clip->warp?256:audioBeatLength(project,clip->beat,duration-clip->offset));resizeWarp(*clip,old);}else if(parameter==2)clip->gain=(float)std::pow(10.,clamp(value,-60,std::max(0,(int)plugins[selected].size()-4))/20.);else if(parameter==3)clip->fadeIn=clamp(value,0,songClock(project).duration(clip->beat,clip->beat+clip->length));else clip->fadeOut=clamp(value,0,songClock(project).duration(clip->beat,clip->beat+clip->length));project.bars=std::min(4096,std::max(project.bars,barsForEnd(clip->beat+clip->length)));changed();}catch(...){notify(L"Введи число, например 0.250");}}
    void clipContext(int track,int index,double beat){if(!clipSelection.count({track,index})){select(track);clipSelection={{track,index}};}selected=track;selectedClip=index;auto&t=channel(track);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,7,L"Bounce in place / selected clips on this track");AppendMenuW(menu,MF_STRING,8,L"Bounce in place + 2 s tail");if(clipAudio(t,t.clips[index])){AppendMenuW(menu,MF_STRING,13,L"Edit with ARA / Melodyne / Vovious…");AppendMenuW(menu,MF_STRING,12,L"Warp audio / link selected clips…");}AppendMenuW(menu,MF_STRING,9,clipAudio(t,t.clips[index])?L"Open Sample Lab":L"Open Piano roll");AppendMenuW(menu,MF_STRING,10,L"Select every clip on this track");AppendMenuW(menu,MF_STRING,11,L"Loop selected clips");AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,1,L"Разрезать здесь");AppendMenuW(menu,MF_STRING,2,L"Дублировать клип");AppendMenuW(menu,MF_STRING,3,clipAudio(t,t.clips[index])!=nullptr?L"Открыть аудиоредактор":L"Сделать паттерн уникальным");AppendMenuW(menu,MF_STRING,4,L"Переименовать… / F2");AppendMenuW(menu,MF_STRING,5,t.clips[index].muted?L"Включить клип":L"Заглушить клип");AppendMenuW(menu,MF_STRING,100,L"Clip color…");AppendMenuW(menu,MF_STRING,6,L"Delete clip\tDelete");AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,14,L"Cut\tCtrl+X");AppendMenuW(menu,MF_STRING,15,L"Copy\tCtrl+C");AppendMenuW(menu,MF_STRING,16,L"Paste\tCtrl+V");AppendMenuW(menu,MF_STRING,17,channel(track).frozen?L"Unfreeze track":L"Freeze track");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(!id)return;if(id==100){openColorPalette(track,index);return;}if(id==14||id==15||id==16){editCursorBeat=beat;editorCommand(id==14?'X':id==15?'C':'V');return;}if(id==17){toggleFreeze(track);return;}if(id==7||id==8){bounceInPlace(track,id==8);return;}if(id==9){t.activePattern=playlistPatternId(t,t.clips[index].pattern);audioStart=audioSpan=0;showEditor(clipAudio(t,t.clips[index])?4:1);return;}if(id==10){clipSelection.clear();for(int n=0;n<(int)t.clips.size();n++)clipSelection.insert({track,n});InvalidateRect(window,nullptr,FALSE);return;}if(id==13){openAraClip(track,index);return;}if(id==12){openDesk(1);return;}if(id==11){loopSelected();return;}if(id==1){cutClip(track,index,beat);return;}if(id==4){renameClip();return;}if(id==6){eraseSelectedClips();return;}if(id==3&&clipAudio(t,t.clips[index])!=nullptr){showEditor(4);InvalidateRect(window,nullptr,FALSE);return;}if(id==3&&t.patterns.size()>=255){notify(L"Максимум 256 паттернов");return;}history();if(id==2){auto clip=t.clips[index];clip.beat+=clip.length;t.clips.push_back(clip);selectedClip=(int)t.clips.size()-1;clipSelection={{track,selectedClip}};project.bars=std::max(project.bars,barsForEnd(clip.beat+clip.length));}else if(id==3){Pattern pattern;pattern.name="Unique "+std::to_string(t.patterns.size()+2);pattern.length=patternLength(t,t.clips[index].pattern);pattern.notes=patternNotes(t,t.clips[index].pattern);t.patterns.push_back(std::move(pattern));t.clips[index].pattern=t.activePattern=(int)t.patterns.size();}else if(id==5)t.clips[index].muted=!t.clips[index].muted;else if(id>=100&&id<=105)t.clips[index].color=id-101;changed();}

    void miniMixer(Painter&p){if(maximizedPane>=0||!mixerDockVisible)return;p.text(L"Pan / REC / MON · Ctrl+C / V · Right-click: FX / EQ",{work.x,mixerDockHeaderY(),std::max(1.f,work.w-74),18},9,muted,false,2);mixer(p,true);}
    #include "mixer_routing.inc"
    #include "mixer_controls.inc"
    #include "arranger_ui.inc"
    #include "playlist_marker_ui.inc"
    #include "mixer_view.inc"
    void footer(Painter&p){p.fill({0,height-28,width,28},panel);p.line(0,height-28,width,height-28,lineColor);bool online=engine.state==1;p.circle(18,height-14,3,online?Color(255,112,172,150):crimson);
        p.text(online?(desiredAudio.rfind(L"asio:",0)==0?L"ASIO  ·  ":L"WASAPI  ·  ")+number(engine.rate.load()/1000,1)+L" kHz  ·  "+number(engine.latencyMs.load(),1)+L" ms  ·  "+number(engine.actualBuffer.load())+L" samples":L"Аудиоустройство недоступно — USB / MIDI",{29,height-26,310,24},11,muted);
        if(!paintLoadingFooter(p,{345,height-27,std::max(100.f,width-620),26}))p.text(audioRecording?L"REC WAV  "+number(recordingCapture().recordedFrames.load()/engine.rate.load(),1)+L" s  /  input "+number(recordingCapture().peak.load(),2):status,{350,height-26,std::max(100.f,width-625),24},11,audioRecording?crimson:muted);p.text(L"DSP "+number(engine.cpu.load(),2)+d(L"%  ·  Peak ",L"%  ·  Пик ")+number(engine.cpuPeak.load(),1)+L"%  ·  XRUN "+number(engine.underruns.load()),{width-260,height-26,241,24},11,muted,false,2);
    }
    fs::path fileDialog(bool save,const wchar_t*filter,const wchar_t*extension,const fs::path&initial){wchar_t path[32768]{};std::error_code ec;bool directory=fs::is_directory(initial,ec);auto folder=(directory?initial:initial.parent_path()).wstring();auto name=directory?L"":initial.filename().wstring();wcsncpy(path,name.c_str(),32767);OPENFILENAMEW ofn{sizeof ofn};ofn.hwndOwner=window;std::wstring localizedFilter;for(auto part=filter;*part;part+=wcslen(part)+1){localizedFilter+=ui::translate(part);localizedFilter.push_back(0);}localizedFilter.push_back(0);ofn.lpstrFilter=localizedFilter.c_str();ofn.lpstrInitialDir=folder.empty()?nullptr:folder.c_str();ofn.lpstrFile=path;ofn.nMaxFile=32768;ofn.lpstrDefExt=extension;ofn.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);if((save?GetSaveFileNameW(&ofn):GetOpenFileNameW(&ofn)))return fs::path(path);return {};}
    #include "project_media_ui.inc"
    #include "playlist_recording.inc"
    #include "freeze.inc"
    #include "bounce.inc"
    bool ensureSaved(){if(warpBusy){notify(L"Wait for Warp processing to finish");return false;}if(sampleBusy){notify(L"Дождись окончания обработки аудио перед сменой проекта");return false;}if(exportBusy){exportControl.cancel=true;notify(L"Отмена рендера… дождись окончания перед закрытием");return false;}finishMidiRecording();finishAudioRecording();if(!modified)return true;int result=MessageBoxW(window,L"Сохранить изменения проекта?",L"Pluto",MB_YESNOCANCEL|MB_ICONQUESTION);if(result==IDCANCEL)return false;if(result==IDYES)return save();return true;}
    void capturePluginStates(bool all=true){commitPluginEdits(true);if(!all)return;pollChannelEq(true);bool restart=false,playing=engine.playing;try{syncAraTracks(restart);for(int t:channelIds()){if(channel(t).frozen)continue;auto previous=channel(t).pluginStates;channel(t).pluginStates.clear();channel(t).isolated.resize(plugins[t].size());for(size_t slot=0;slot<plugins[t].size();slot++){channel(t).isolated[slot]=!!plugins[t][slot]->bridge;Json state=plugins[t][slot]->state();if(state.is_null()&&slot<previous.size())state=previous[slot];channel(t).pluginStates.push_back(state);}}}catch(...){if(restart){engine.start(desiredAudio);engine.playing=playing;}throw;}if(restart){engine.start(desiredAudio);engine.playing=playing;}}
    bool save(){finishMidiRecording();finishAudioRecording();try{fs::path path=projectPath;
        const bool migrate=!path.empty()&&lower(path.extension().wstring())!=L".pluto";
        if(path.empty()||migrate){
            auto suggested=root/L"projects"/(pluto::wide(project.name)+L".pluto");
            if(migrate){suggested=path;suggested.replace_extension(L".pluto");}
            path=fileDialog(true,L"Pluto project (*.pluto)\0*.pluto\0\0",L"pluto",suggested);
            if(path.empty())return false;
            if(lower(path.extension().wstring())!=L".pluto"){notify(d(L"Save the project as .pluto",L"Сохрани проект с расширением .pluto"));return false;}
        }
            LoadingOperation loading(*this,L"Saving project",path.filename().wstring());bool playing=engine.playing;engine.stop();capturePluginStates();project.name=utf8(path.stem().wstring());saveProject(project,path);projectPath=path;modified=false;publish();engine.start(desiredAudio);engine.playing=playing;notify(L"Проект сохранён: "+path.filename().wstring());return true;
        }catch(const std::exception&e){engine.start(desiredAudio);error(e.what());return false;}}
    void syncPlugins(const Project*previous=nullptr){LoadingOperation loading(*this,L"Restoring plugins");size_t loadedCount=0,totalCount=0;for(int t:channelIds())totalCount+=channel(t).pluginPaths.size();bool wasPlaying=engine.playing.load();engine.stop();for(int i=(int)project.tracks.size();i<TrackCount;i++)plugins[i].clear();for(int t:channelIds()){if(channel(t).frozen){loadedCount+=channel(t).pluginPaths.size();plugins[t].clear();continue;}auto&paths=channel(t).pluginPaths;bool same=paths.size()==plugins[t].size();if(same)for(size_t s=0;s<paths.size();s++)same&=(s<channel(t).isolated.size()&&channel(t).isolated[s])==!!plugins[t][s]->bridge&&pluto::wide(paths[s])==plugins[t][s]->path.wstring()&&((s<channel(t).pluginStates.size()&&channel(t).pluginStates[s].is_object()&&channel(t).pluginStates[s].contains("ara"))==plugins[t][s]->araActive());if(same){const Track*prior=previous?(t==MasterChannel?&previous->master:t<(int)previous->tracks.size()?&previous->tracks[t]:nullptr):nullptr;for(size_t s=0;s<channel(t).pluginStates.size()&&s<plugins[t].size();s++){if(prior&&s<prior->pluginStates.size()&&prior->pluginStates[s]==channel(t).pluginStates[s])continue;if(plugins[t][s]->araActive())plugins[t][s]->syncAra(makeAraTrackContext(project,t));plugins[t][s]->restore(channel(t).pluginStates[s]);}loadedCount+=paths.size();loading.update(pluto::wide(channel(t).name),totalCount?loadedCount/double(totalCount):1);continue;}plugins[t].clear();
            for(size_t s=0;s<paths.size();s++){if(paths[s].empty()){plugins[t].push_back(std::make_shared<Plugin>());loadedCount++;continue;}loading.update(fs::path(pluto::wide(paths[s])).filename().wstring(),totalCount?loadedCount++/double(totalCount):0);auto plug=std::make_shared<Plugin>();std::string message;std::optional<AraTrackContext>araContext;if(s<channel(t).pluginStates.size()&&channel(t).pluginStates[s].is_object()&&channel(t).pluginStates[s].contains("ara"))araContext=makeAraTrackContext(project,t);bool isolated=s<channel(t).isolated.size()&&channel(t).isolated[s]&&!araContext;if(isolated?plug->openIsolated(pluto::wide(paths[s]),engine.rate,s<channel(t).pluginStates.size()?channel(t).pluginStates[s]:Json{},message):plug->load(pluto::wide(paths[s]),engine.rate,message,araContext?&*araContext:nullptr)){if(!isolated&&s<channel(t).pluginStates.size())plug->restore(channel(t).pluginStates[s]);}else{plug->path=pluto::wide(paths[s]);plug->info.name="Missing: "+utf8(plug->path.stem().wstring());notify(L"Plugin unavailable: "+pluto::wide(message));}plugins[t].push_back(plug);}}
        publish();if(engine.hostWindow){engine.start(desiredAudio);restartInput();}engine.playing=wasPlaying;}
    void open(){if(projectLoadBusy){notify(L"A project is already loading");return;}if(!ensureSaved())return;auto path=fileDialog(false,L"Projects (Pluto, FLP, ALS, DAWproject)\0*.pluto;*.vamp;*.flp;*.als;*.dawproject\0\0",L"pluto",root/L"projects");if(path.empty())return;if(!projectExtension(path.extension().wstring())){importForeignProject(path);return;}beginProjectLoad(path);}
    void newProject(bool demo){if(!ensureSaved())return;++importGeneration;engine.stop();for(auto&p:plugins)p.clear();patternPreview=false;project=demo?demoProject():emptyProject();playlistRowOffset=projectTreeScroll=0;mixerPeakHold.fill(0);projectTreeFolder=-1;if(!demo){project.name="Untitled";for(auto&t:project.tracks){editNotes(t).clear();t.clips.clear();t.automation.clear();t.automationEnabled=false;}}
        projectPath.clear();engine.beat=0;modified=false;undoStack.clear();redoStack.clear();select(0);publish();engine.start(desiredAudio);restartInput();notify(demo?L"Демо Nocturne загружено":L"Новый проект");}
    void importWav(){auto path=fileDialog(false,L"Audio (*.wav;*.flac;*.mp3)\0*.wav;*.flac;*.mp3\0\0",L"wav",root/L"User Sounds");if(path.empty())return;try{importAudioFile(path,true);}catch(const std::exception&e){error(e.what());}}
    void clickMenu(){HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING|(engine.metronome?MF_CHECKED:0),1,L"Метроном при воспроизведении / записи");AppendMenuW(menu,MF_STRING|(countInMidi?MF_CHECKED:0),2,L"Recording count-in");AppendMenuW(menu,MF_STRING|(!countInMidi?MF_CHECKED:0),20,L"No count-in");AppendMenuW(menu,MF_STRING|(countInMidi&&countInBars==1?MF_CHECKED:0),21,L"1 bar before recording");AppendMenuW(menu,MF_STRING|(countInMidi&&countInBars==2?MF_CHECKED:0),22,L"2 bars before recording");AppendMenuW(menu,MF_SEPARATOR,0,nullptr);for(int i=0;i<5;i++)AppendMenuW(menu,MF_STRING|(engine.metronomeSound==i?MF_CHECKED:0),11+i,metronomeName(i));POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==1)engine.metronome=!engine.metronome;if(id==2)countInMidi=!countInMidi;if(id==20)countInMidi=false;if(id==21){countInBars=1;countInMidi=true;}if(id==22){countInBars=2;countInMidi=true;}if(id>=11&&id<=15)engine.metronomeSound=id-11;if(id)saveSettings();InvalidateRect(window,nullptr,FALSE);}

    void exchangeMenu(){HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Импорт WAV на выбранную дорожку…");AppendMenuW(menu,MF_STRING,2,L"Открыть MIDI как новый проект…");AppendMenuW(menu,MF_STRING,3,L"Экспортировать ноты песни в MIDI…");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==1)importWav();else if(id==2)importMidi();else if(id==3)exportMidi();}
    void exportMenu(){HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Аудио WAV 24 bit…");AppendMenuW(menu,MF_STRING,2,L"Ноты песни MIDI…");POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==1)exportAudio();else if(id==2)exportMidi();}
    void importMidi(){if(!ensureSaved())return;auto path=fileDialog(false,L"Standard MIDI (*.mid;*.midi)\0*.mid;*.midi\0\0",L"mid",root/L"projects");if(path.empty())return;try{auto imported=readMidi(path);Project next;next.name=utf8(path.stem().wstring());next.tracks=std::move(imported.tracks);next.bpm=imported.bpm;next.tempoMap=std::move(imported.tempoMap);next.meterMap=std::move(imported.meterMap);next.bars=imported.bars;compile(next);++importGeneration;engine.stop();for(auto&rack:plugins)rack.clear();project=std::move(next);projectPath.clear();undoStack.clear();redoStack.clear();patternPreview=false;engine.beat=0;select(0);changed();publish();engine.start(desiredAudio);restartInput();std::wstring message=L"MIDI: "+number(project.tracks.size())+L" дорожек, "+number(project.bpm,2)+L" BPM";if(imported.tempoChanges)message+=L". Карта темпа импортирована";if(imported.otherMessages)message+=L". Импортированы ноты; остальные события пропущены";if(imported.splitNotes)message+=L". Длинные ноты разделены на границах 16 тактов";notify(message);}catch(const std::exception&e){error(e.what());}}
    void exportMidi(){finishMidiRecording();finishAudioRecording();auto path=fileDialog(true,L"Standard MIDI (*.mid)\0*.mid\0\0",L"mid",root/L"renders"/(pluto::wide(project.name)+L".mid"));if(path.empty())return;try{fs::create_directories(path.parent_path());writeMidi(project,path);notify(L"MIDI экспортирован: ноты и каналы всех паттернов песни. Аудио и VST-эффекты сохраняются в WAV.");}catch(const std::exception&e){error(e.what());}}
    void error(const std::string&s){MessageBoxW(window,pluto::wide(s).c_str(),L"Pluto",MB_OK|MB_ICONERROR);}
    void loadPlugin(const fs::path&path,bool requireAra=false){if(channel(selected).frozen){notify(L"Unfreeze the track before editing its source or effects");return;}finishMidiRecording();finishAudioRecording();bool wasPlaying=engine.playing.load();engine.stop();try{LoadingOperation loading(*this,L"Loading plugin",path.filename().wstring());auto plug=std::make_shared<Plugin>();std::string message;auto araContext=araContextForNewPlugin(path,requireAra);if(!plug->load(path,engine.rate,message,araContext?&*araContext:nullptr))throw std::runtime_error(message);bool instrument=plug->instrument(),ara=plug->araActive(),replace=!plugins[selected].empty()&&(((instrument||ara)&&plugins[selected][0]->path.empty())||(instrument&&plugins[selected][0]->instrument())||(ara&&plugins[selected][0]->araActive()));if(instrument&&!plugins[selected].empty()&&plugins[selected][0]->araActive())throw std::runtime_error("Remove ARA before adding an instrument to this audio track");if(instrument&&selected==MasterChannel)throw std::runtime_error("Choose an instrument track, not Master");auto&t=channel(selected);if(instrument&&t.sample&&!t.sampler)throw std::runtime_error("Create an empty instrument track before loading a synthesizer onto audio");capturePluginStates(false);history();auto&chain=plugins[selected];t.isolated.resize(chain.size());if(replace){chain[0]=plug;t.isolated[0]=false;t.pluginPaths[0]=utf8(path.wstring());t.pluginStates[0]=plug->state();t.pluginBypass.resize(chain.size(),false);t.pluginBypass[0]=false;if(t.automationTarget==2&&t.automationSlot==0)t.automationEnabled=false;t.automationLanes.erase(std::remove_if(t.automationLanes.begin(),t.automationLanes.end(),[](auto&lane){return lane.target==2&&lane.slot==0;}),t.automationLanes.end());}else if(instrument||ara){t.isolated.insert(t.isolated.begin(),false);chain.insert(chain.begin(),plug);t.pluginPaths.insert(t.pluginPaths.begin(),utf8(path.wstring()));t.pluginStates.insert(t.pluginStates.begin(),plug->state());t.pluginBypass.insert(t.pluginBypass.begin(),false);for(auto&output:project.tracks)if(output.pluginSourceTrack==selected)output.pluginSourceSlot++;if(t.automationTarget==2&&t.automationSlot>=0)t.automationSlot++;for(auto&lane:t.automationLanes)if(lane.target==2)lane.slot++;}else if(pluginInsertTrack==selected&&pluginInsertSlot>=0&&pluginInsertSlot<(int)chain.size()&&chain[pluginInsertSlot]->path.empty()){int slot=pluginInsertSlot;chain[slot]=plug;t.isolated.resize(chain.size());t.isolated[slot]=false;t.pluginPaths.resize(chain.size());t.pluginStates.resize(chain.size());t.pluginPaths[slot]=canonicalNativePath(utf8(path.wstring()));t.pluginStates[slot]=plug->state();}else{chain.push_back(plug);t.pluginPaths.push_back(utf8(path.wstring()));t.pluginStates.push_back(plug->state());}pluginInsertSlot=pluginInsertTrack=-1;t.pluginBypass.resize(chain.size(),false);slotOffset=instrument?0:((int)chain.size()-1)/4*4;if(instrument){t.audioInput=false;t.armed=false;t.monitor=false;t.sampler=false;t.chromatic=false;t.sample.reset();t.zones.clear();t.slices.clear();t.external=false;t.name=plug->info.name;}if(selected!=MasterChannel&&isElektronOverbridge(plug->info.vendor,plug->info.name)){int source=selected,slot=0;for(int n=0;n<int(chain.size());n++)if(chain[n]==plug)slot=n;auto layout=plug->audioBusLayout();auto returns=addPluginOutputReturns(project,source,slot,layout,true);if(!returns.empty()){project.tracks[source].volume=0;for(int n:returns)if(project.tracks[n].pluginSourceBus==layout.value("main_output",0)&&project.tracks[n].pluginSourceChannel==0)project.tracks[n].mute=true;int folder=project.tracks[source].folder;if(folder<0)folder=createTrackFolder(project,plug->info.name+" / Overbridge");project.tracks[source].folder=folder;for(int n:returns)project.tracks[n].folder=folder;}}publish();engine.start(desiredAudio);engine.playing=wasPlaying;changed();notify(instrument?L"Инструмент загружен. F7 — piano roll.":L"Эффект загружен");bindAssistant(plug,selected);if(ara){if(selectedClip>=0&&selectedClip<(int)channel(selected).clips.size())plug->selectAraClip(channel(selected).clips[selectedClip].araId);}plug->editor(window);}catch(const std::exception&e){engine.start(desiredAudio);engine.playing=wasPlaying;error(e.what());}}
    void pluginMenu(){openPluginPicker();}
    void undo(bool redo){commitPluginEdits(true);pollChannelEq(true);undoToggleRedo=false;++importGeneration;finishMidiRecording();finishAudioRecording();auto&from=redo?redoStack:undoStack;auto&to=redo?undoStack:redoStack;if(from.empty())return;to.push_back(project);stripWarpCaches(to.back());project=from.back();from.pop_back();normalizeView();playlistTracksFocused=false;playlistSelectedTracks.clear();pendingRevealTrack=-1;mixerSelection={selected};focusedSourceTrack=focusedFxTrack=focusedFxSlot=-1;routingFocused=false;syncPlugins(&to.back());modified=true;noteSelection.clear();clipSelection.clear();selectedNote=selectedClip=automationPoint=-1;changed();}
    void switchAutomation(int target,int slot,uint32_t parameter,const std::string&name){automationPoint=-1;auto&t=channel(selected);auto same=[&](const AutomationLane&line){return line.target==target&&(target!=2||(line.slot==slot&&line.parameter==parameter));};AutomationLane current{t.automationTarget,t.automationSlot,t.automationParam,t.automationName,t.automationEnabled,t.automation};if(same(current))return;auto lanes=t.automationLanes;AutomationLane next{target,slot,parameter,name,false,{}};auto existing=std::find_if(lanes.begin(),lanes.end(),same);if(existing!=lanes.end()){next=*existing;lanes.erase(existing);}if(!current.points.empty())lanes.push_back(current);if(lanes.size()>63){notify(L"Максимум 64 линии автоматизации на канал");return;}history();t.automationLanes=std::move(lanes);t.automationTarget=next.target;t.automationSlot=next.slot;t.automationParam=next.parameter;t.automationName=next.name;t.automationEnabled=next.enabled;t.automation=std::move(next.points);changed();}
    void automationMenu(){HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING|(!lastTouchedPlugin.expired()?0:MF_GRAYED),9000,L"Use last touched control");auto&t=channel(selected);AppendMenuW(menu,MF_STRING,1001,L"Громкость / Volume");AppendMenuW(menu,MF_STRING,1002,L"Панорама / Pan");if(!t.automationLanes.empty()){HMENU saved=CreatePopupMenu();for(size_t i=0;i<t.automationLanes.size();i++)AppendMenuW(saved,MF_STRING,3000+i,pluto::wide(t.automationLanes[i].name).c_str());AppendMenuW(menu,MF_POPUP,(UINT_PTR)saved,L"Нарисованные линии");}std::vector<std::pair<int,PluginParameter>>parameters;
        for(size_t slot=0;slot<plugins[selected].size();slot++){auto available=plugins[selected][slot]->parameters();if(available.empty())continue;HMENU sub=CreatePopupMenu();for(auto&param:available){if(parameters.size()>=800)break;AppendMenuW(sub,MF_STRING,2000+parameters.size(),pluto::wide(param.name).c_str());parameters.push_back({(int)slot,param});}AppendMenuW(menu,MF_POPUP,(UINT_PTR)sub,(number(slot+1)+L" / "+pluto::wide(plugins[selected][slot]->info.name)).c_str());}
        POINT point;GetCursorPos(&point);int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,point.x,point.y,0,window,nullptr);DestroyMenu(menu);if(id==9000){automateLastTouched();return;}if(id==1001||id==1002)switchAutomation(id==1001?0:1,-1,0,id==1001?"Volume":"Pan");else if(id>=2000&&id-2000<(int)parameters.size()){auto&item=parameters[id-2000];switchAutomation(2,item.first,item.second.id,std::to_string(item.first+1)+" / "+plugins[selected][item.first]->info.name+" / "+item.second.name);}else if(id>=3000&&id-3000<(int)t.automationLanes.size()){auto lane=t.automationLanes[id-3000];switchAutomation(lane.target,lane.slot,lane.parameter,lane.name);}}
    int chooseDestination(int source,bool master=true){HMENU menu=CreatePopupMenu();if(master)AppendMenuW(menu,MF_STRING,MasterChannel+1,L"MASTER");for(int base=0;base<(int)project.tracks.size();base+=16){HMENU group=CreatePopupMenu();for(int i=base;i<std::min(base+16,(int)project.tracks.size());i++)if(i!=source)AppendMenuW(group,MF_STRING,i+1,(number(i+1)+L" / "+pluto::wide(channel(i).name)).c_str());AppendMenuW(menu,MF_POPUP,(UINT_PTR)group,(number(base+1)+L"–"+number(std::min(base+16,(int)project.tracks.size()))).c_str());}POINT pt;GetCursorPos(&pt);int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);return id?id-1:-1;}
    bool applyRouting(const Project&candidate){try{auto validation=compile(candidate,plugins,engine.uiSnapshot(),engine.rate);history();project=candidate;engine.publish(std::move(validation));changed();return true;}catch(const std::exception&e){notify(pluto::wide(e.what()));return false;}}
    void routeMenu(int index){if(index==MasterChannel)return;HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Аудиовыход / шина…");AppendMenuW(menu,MF_STRING,2,channel(index).external?L"Выключить внешний MIDI":L"Внешний MIDI + аудиовыход");POINT pt;GetCursorPos(&pt);int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);if(id==1){int destination=chooseDestination(index);if(destination<0)return;auto candidate=project;candidate.tracks[index].output=destination;applyRouting(candidate);}else if(id==2){history();channel(index).external=!channel(index).external;changed();}}
    void sendMenu(int index){if(index==MasterChannel)return;HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"+ Аудиопосыл…");AppendMenuW(menu,MF_STRING,2,L"+ Sidechain…");auto&track=channel(index);for(size_t i=0;i<track.sends.size();i++){auto&s=track.sends[i];AppendMenuW(menu,MF_STRING,100+i,((s.sidechain?L"SC → ":L"SEND → ")+pluto::wide(channel(s.target).name)+L"  "+number(s.gain*100)+L"%"+(s.preFader?L" PRE":L" POST")).c_str());}POINT pt;GetCursorPos(&pt);int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);if(!id)return;
        if(id==1||id==2){if(track.sends.size()>=16){notify(L"Максимум 16 посылов на дорожку");return;}int destination=chooseDestination(index);if(destination<0)return;auto candidate=project;candidate.tracks[index].sends.push_back({destination,id==2?1.f:.25f,id==2,false});applyRouting(candidate);return;}
        int slot=id-100;if(slot<0||slot>=(int)track.sends.size())return;menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"25% / −12 dB");AppendMenuW(menu,MF_STRING,2,L"50% / −6 dB");AppendMenuW(menu,MF_STRING,3,L"100% / 0 dB");AppendMenuW(menu,MF_STRING,4,track.sends[slot].preFader?L"Переключить в POST":L"Переключить в PRE");AppendMenuW(menu,MF_STRING,5,L"Удалить посыл");id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);if(!id)return;auto candidate=project;auto&sends=candidate.tracks[index].sends;if(id==5)sends.erase(sends.begin()+slot);else if(id==4)sends[slot].preFader=!sends[slot].preFader;else sends[slot].gain=id==1?.25f:id==2?.5f:1.f;applyRouting(candidate);
    }
    void pluginContext(Hit h){if(!pluginExists(h.index,h.extra)){openFxSlot(h.index,h.extra);return;}HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,L"Открыть плагин");AppendMenuW(menu,MF_STRING,2,L"Bypass / включить");AppendMenuW(menu,h.extra?MF_STRING:MF_GRAYED,3,L"Выше в цепи");AppendMenuW(menu,h.extra+1<(int)plugins[h.index].size()?MF_STRING:MF_GRAYED,4,L"Ниже в цепи");AppendMenuW(menu,MF_STRING,5,L"Удалить");auto plug=plugins[h.index][h.extra];Json entry={{"path",utf8(plug->path.wstring())},{"name",plug->info.name},{"instrument",plug->instrument()},{"pluto",bool(plug->native)}};AppendMenuW(menu,MF_STRING,6,pluginIsStarred(favoritePlugins,entry.value("path",""))?L"Remove from Starred":L"Add to Starred");POINT pt;GetCursorPos(&pt);int id=TrackPopupMenu(menu,TPM_RETURNCMD,pt.x,pt.y,0,window,nullptr);DestroyMenu(menu);if(id==6){changePluginStar(entry);return;}if(id){h.action=id==1?PluginSlot:id==2?BypassPlugin:id==3?MovePluginUp:id==4?MovePluginDown:RemovePlugin;action(h);}}
    void editPlugin(Hit h){if(h.action==MovePluginUp||h.action==MovePluginDown){swapEffects(h.index,h.extra,h.extra+(h.action==MovePluginUp?-1:1));return;}if(frozenSource(h.index))return;finishMidiRecording();finishAudioRecording();auto&chain=plugins[h.index];if(h.extra<0||h.extra>=(int)chain.size())return;int destination=h.extra+(h.action==MovePluginUp?-1:1);if(h.action==MovePluginUp||h.action==MovePluginDown){if(destination<0||destination>=(int)chain.size())return;if(chain[h.extra]->instrument()||chain[destination]->instrument()){notify(L"VST-инструмент остаётся первым в цепи");return;}}
        bool wasPlaying=engine.playing.load();engine.stop();capturePluginStates();history();auto&t=channel(h.index);t.pluginBypass.resize(chain.size(),false);t.pluginPaths.resize(chain.size());t.pluginStates.resize(chain.size());
        if(h.action==RemovePlugin){bool instrument=chain[h.extra]->instrument();chain[h.extra]->hideEditor();removeSlotAutomation(t,h.extra);chain[h.extra]=std::make_shared<Plugin>();t.pluginPaths[h.extra].clear();t.pluginStates[h.extra]=nullptr;t.pluginBypass[h.extra]=false;t.isolated.resize(chain.size());t.isolated[h.extra]=false;if(instrument)t.sound=-1;}
        else if(h.action==BypassPlugin)t.pluginBypass[h.extra]=!t.pluginBypass[h.extra];
        else{std::swap(chain[h.extra],chain[destination]);std::swap(t.pluginPaths[h.extra],t.pluginPaths[destination]);std::swap(t.pluginStates[h.extra],t.pluginStates[destination]);bool bypass=t.pluginBypass[h.extra];t.pluginBypass[h.extra]=t.pluginBypass[destination];t.pluginBypass[destination]=bypass;if(t.automationSlot==h.extra)t.automationSlot=destination;else if(t.automationSlot==destination)t.automationSlot=h.extra;slotOffset=destination/4*4;}
        if(h.action==RemovePlugin){t.automationLanes.erase(std::remove_if(t.automationLanes.begin(),t.automationLanes.end(),[&](auto&lane){return lane.target==2&&lane.slot==h.extra;}),t.automationLanes.end());}else if(h.action==MovePluginUp||h.action==MovePluginDown)for(auto&lane:t.automationLanes)if(lane.target==2){if(lane.slot==h.extra)lane.slot=destination;else if(lane.slot==destination)lane.slot=h.extra;}
        publish();if(engine.hostWindow)engine.start(desiredAudio);engine.playing=wasPlaying;changed();
    }
    __attribute__((noinline)) void action(Hit h){
        if(h.action==QuickFind){openQuickFind();return;}
        if(h.action==PlayFollow||h.action==FitMusic){songViewAction(h.action);return;}
        if(h.action==LabControl||h.action==AudioZoomIn||h.action==AudioZoomOut){labControl(h);return;}
        if(automationAction(h))return;
        if(upgradeAction(h))return;if(h.action==PlaylistStretch){playlistStretch=!playlistStretch;notify(playlistStretch?L"Stretch ON: drag the right audio edge to stretch without changing pitch":L"Stretch OFF: drag audio edges to trim; corner handles set fades");InvalidateRect(window,nullptr,FALSE);return;}if(h.action==OpenDesk){if(h.index==6){if(failedTrack>=0)focusFailed();runCommand(108);}else openDesk(h.index);return;}if(h.action==DeskCommand){deskAction(h.index);return;}if(h.action==DeskRecallLength){recallSeconds=h.index;InvalidateRect(window,nullptr,FALSE);return;}if(h.action==OpenGenerator){openGenerator(h.index);return;}if(h.action==GeneratorCommand){generatorAction(h.index);return;}if(workstationAction(h))return;auto&t=channel(selected);switch(h.action){case ArrangerCommand:arrangerAction(h);break;
        case Play:if(audioRecording){finishAudioRecording();break;}if(engine.playing)finishMidiRecording();if(pendingPublish)publish();engine.playing=!engine.playing;break;
        case Stop:cancelBrowserPreview();finishAudioRecording();finishMidiRecording();engine.playing=false;recording=false;engine.panic();break;
        case ClickMenu:if(h.index==1)clickMenu();else{engine.metronome=!engine.metronome;saveSettings();}break;
        case Record:if(audioRecording){finishAudioRecording();break;}if(recording){finishMidiRecording();break;}if(!recording){int armed=-1;for(int i=0;i<(int)project.tracks.size();i++)if(project.tracks[i].armed)armed=i;if(armed>=0){beginAudioRecording(armed);break;}}if(selected!=MasterChannel&&channel(selected).audioInput){notify(L"Сначала нажми REC на нужной дорожке");break;}if(engine.state!=1){notify(L"Для записи нужен доступный аудиовыход");break;}recording=true;recordNotes.clear();recordExpression.clear();history();if(pendingPublish)publish();if(countInMidi&&!engine.playing){auto meter=songClock(project).meterAt(engine.beat);double count=countInBars*meter.numerator*4./meter.denominator;engine.countInRemaining=count;engine.countInRequest=count;}engine.playing=true;notify(L"Запись MIDI: выбранный паттерн, предсчёт при остановленном транспорте. Повторный ● — закончить. R на дорожке — запись аудио.");break;
        case MixerSource:select(h.index);if(channel(selected).frozen)notify(L"Unfreeze the track before editing its source or effects");else instrumentSlotMenu();break;case MixerInput:trackInputMenu(h.index);break;case MixerFreeze:toggleFreeze(h.index);break;
        case DiscoverPluginFolders:importDawPluginFolders(true);saveSettings();beginCatalog();break;
        case FolderSelect:case FolderEdit:case FolderRemove:case FolderUp:case FolderDown:case FolderPage:folderAction(h.action,h.index,h.extra);break;
        case ArmAudio:armAudio(h.index);break;
        case MonitorAudio:monitorAudio(h.index);break;
        case TempoDown:setTempo(project.bpm-1);break;case TempoUp:setTempo(project.bpm+1);break;
        case Loop:history();project.loop=!project.loop;changed();break;
        case Motion:motion=!motion;break;case PatternPlayback:if(selected==MasterChannel){notify(L"Выбери дорожку для прослушивания паттерна");break;}patternPreview=!patternPreview;engine.panic();publish();break;
        case Open:open();break;case Save:save();break;case Export:exportMenu();break;case New:newProject(false);break;case Demo:newProject(true);break;
        case PianoOctaves:if(h.index)setPianoOctaves(h.index);else pianoOctavesMenu();break;case SequencerBars:if(h.index)setSequencerBars(h.index);else sequencerBarsMenu();break;case SequencerZoom:setSequencerZoom(h.index==0?1:sequencerZoom*(h.index>0?1.125:1/1.125));break;case Tab:showEditor(h.index,true);break;case ClosePane:closePane(h.index);break;case Select:select(h.index);break;
        case AutoLastTouched:automateLastTouched();break;case AutoLaneSelect:if(h.index>=0&&h.index<(int)channel(selected).automationLanes.size()){auto lane=channel(selected).automationLanes[h.index];switchAutomation(lane.target,lane.slot,lane.parameter,lane.name);}break;case TimeSignature:meterMenu();break;case AddTrack:addTracks();break;case TrackMenu:trackMenu();break;
        case TrackPrev:case TrackNext:{int page=mode==3?mixerPageTracks:mode==2?sequencerRows():8;trackOffset=(int)clamp(trackOffset+(h.action==TrackPrev?-page:page),0,std::max(0,(int)project.tracks.size()-page));break;}
        case SlotPrev:case SlotNext:slotOffset=(int)clamp(slotOffset+(h.action==SlotPrev?-4:4),0,std::max(0,(int)plugins[selected].size()-4));break;
        case PatternMenu:patternMenu();break;case NewPattern:createPattern(false);break;
        case AudioParam:audioParameter(h.extra);break;case EditorTools:editorMenu();break;
        case Mute:mixerSwitch(h,false);break;
        case Solo:mixerSwitch(h,true);break;
        case Devices:devices();break;case Plugins:pluginMenu();break;case Import:exchangeMenu();break;
        case PluginSlot:focusedFxTrack=h.index;focusedFxSlot=h.extra;if(pluginExists(h.index,h.extra))plugins[h.index][h.extra]->editor(window);else openFxSlot(h.index,h.extra);break;
        case RemovePlugin:case BypassPlugin:case MovePluginUp:case MovePluginDown:editPlugin(h);break;
        case Route:routeMenu(h.index);break;case SendMenu:sendMenu(h.index);break;
        case ProjectFolderNew:newProjectFolder(h.index,true);break;case ProjectFolderGroup:groupTracksMenu();break;case ProjectFolderToggle:toggleProjectFolder(h.index);break;case ProjectTreeTrack:mixerSelect(h.index,true);break;case MixerGroup:mixerGroupMenu();break;case MixerPeak:if(h.index<0)mixerPeakHold.fill(0);else mixerPeakHold[h.index]=0;break;case MixerFxPage:mixerSlotOffset=(int)clamp(mixerSlotOffset+h.index*mixerFxRows,0,maxRackSlots()-mixerFxRows);break;case MixerExactVolume:mixerExact(h,false);break;case SidechainAdd:addSidechain();break;
        case MixerRoutePort:toggleMixerPort(h.index);break;
        case SidechainMode:sidechainMode(h.index,h.extra);break;
        case SidechainPage:sidechainFocusSource=sidechainFocusSlot=-1;sidechainPage+=h.index;break;
        case SidechainLinkMenu:sidechainContext(h.index,h.extra);break;
        case SidechainRemove:if(sidechainSend(h.index,h.extra)){auto candidate=project;candidate.tracks[h.index].sends.erase(candidate.tracks[h.index].sends.begin()+h.extra);applyRouting(candidate);}break;
        case ChannelDown:case ChannelUp:history();t.midiChannel=(int)clamp(t.midiChannel+(h.action==ChannelUp?1:-1),1,16);changed();break;
        case AutoEnable:history();t.automationEnabled=!t.automationEnabled;changed();break;case ClearAuto:history();automationPoint=-1;if(tempoAutomation)project.tempoMap.clear();else{t.automation.clear();t.automationEnabled=false;}changed();break;
        case AutoTarget:tempoAutomation=false;automationPoint=-1;automationMenu();break;case AutomationChannel:{int dest=chooseDestination(-1);if(dest>=0)select(dest);break;}case AutomationZoom:automationSpan*=h.index>0?.8:1.25;normalizeAutomationView();break;
        case ZoomOut:visibleBars=std::min(32.,visibleBars*2);break;case ZoomIn:visibleBars=std::max(1.,visibleBars/2);break;
        case Snap:snapping=!snapping;break;case OctDown:octave=std::max(0,octave-12);break;case OctUp:octave=std::min(128-pianoKeys,octave+12);break;
        case BarsUp:history();project.bars=project.bars>=4096?4:std::min(4096,project.bars*2);changed();break;
        case PianoExpressionToggle:pianoExpressionVisible=!pianoExpressionVisible;saveSettings();break;
        case PianoToolbarToggle:pianoToolbarCollapsed=!pianoToolbarCollapsed;for(auto&trail:hoverTrails)trail.envelope.reset();resetCinema();saveSettings();break;
        case PianoToolbarMenu:showPianoToolbarMenu(h.rect);break;
        case PianoTimeStep:pianoStart=clamp(pianoStart+h.index*std::max(.25,pianoSpan/8),0,std::max(0.,pianoTimelineLength()-pianoSpan));break;
        case HeaderFold:transportCompact=!transportCompact;for(auto&trail:hoverTrails)trail.envelope.reset();resetCinema();saveSettings();break;
        case StudioMenu:showTopMenu(8);menuDrop.x=std::min(h.rect.x,width-menuDrop.w-14);menuDrop.y=h.rect.y+h.rect.h+4;break;
        case Undo:undo(false);break;case Redo:undo(true);break;
        default:if(h.action==None&&h.extra>=100)toggleSequenceStep(h);break;
    }InvalidateRect(window,nullptr,FALSE);}
    double activeSnapStep()const{return mode==1?pianoSnapStep:snapStep;}
    bool activeSnapping()const{return mode==1?pianoSnapping:snapping;}
    double quantize(double beat)const{double step=activeSnapStep();return activeSnapping()&&!(GetKeyState(VK_MENU)&0x8000)?std::floor(beat/step+.00001)*step:beat;}
    void eraseSelectedNotes(){if(frozenSource())return;if(selected==MasterChannel)return;auto&notes=editNotes(channel(selected));if(noteSelection.empty()&&selectedNote>=0)noteSelection.insert(selectedNote);if(noteSelection.empty())return;history();for(auto i=noteSelection.rbegin();i!=noteSelection.rend();i++)if(*i>=0&&*i<(int)notes.size())notes.erase(notes.begin()+*i);noteSelection.clear();selectedNote=-1;changed();}
    void editorCommand(UINT command){if(command!='C'&&command!='A'&&frozenSource())return;if(mode==4){audioEditCommand(command=='C'?11:command=='X'?10:command=='V'?12:command=='A'?20:0);return;}if(arrangeClipboardCommand(command))return;if(selected==MasterChannel)return;auto&t=channel(selected);if(mode==1){auto&notes=editNotes(t);if(command=='A'){noteSelection.clear();for(int i=0;i<(int)notes.size();i++)noteSelection.insert(i);selectedNote=notes.empty()?-1:0;InvalidateRect(window,nullptr,FALSE);return;}
            if(command=='C'||command=='X'||command=='B'){noteClipboard.clear();double start=1e9;for(int i=0;i<(int)notes.size();i++)if(noteSelection.empty()||noteSelection.count(i)){noteClipboard.push_back(notes[i]);start=std::min(start,notes[i].beat);}double end=start;for(auto&note:noteClipboard){end=std::max(end,note.beat+note.length);note.beat-=start;}if(command=='X'){if(noteSelection.empty())for(int i=0;i<(int)notes.size();i++)noteSelection.insert(i);eraseSelectedNotes();return;}if(command=='C'){notify(L"Ноты скопированы");return;}editCursorBeat=std::ceil(end*4)/4;command='V';}
            if(command=='V'&&!noteClipboard.empty()){if(notes.size()+noteClipboard.size()>100000){notify(L"Максимум 100000 нот в паттерне");return;}history();noteSelection.clear();double end=0;for(auto note:noteClipboard){note.beat+=editCursorBeat;if(note.beat>=256)continue;note.length=std::min(note.length,256-note.beat);noteSelection.insert((int)notes.size());end=std::max(end,note.beat+note.length);notes.push_back(note);}extendPattern(project,selected,t.activePattern,end);double length=editLength(t);selectedNote=noteSelection.empty()?-1:*noteSelection.begin();if(t.clips.empty())t.clips.push_back({0,length,t.activePattern});project.bars=std::max(project.bars,barsForEnd(length));editCursorBeat=end;changed();return;}
            if(command==1001){history();for(int i=0;i<(int)notes.size();i++)if(noteSelection.empty()||noteSelection.count(i)){double next=editLength(t);for(auto&n:notes)if(n.beat>notes[i].beat+1e-8)next=std::min(next,n.beat);notes[i].length=std::max(.00001,next-notes[i].beat);}changed();return;}
            if(command==1002){size_t extra=noteSelection.empty()?notes.size():noteSelection.size();if(notes.size()+extra>100000){notify(L"Максимум 100000 нот в паттерне");return;}history();int count=(int)notes.size();std::set<int>splitSelection;for(int i=0;i<count;i++)if(noteSelection.empty()||noteSelection.count(i)){notes[i].length*=.5;Note second=notes[i];second.beat+=second.length;splitSelection.insert(i);splitSelection.insert((int)notes.size());notes.push_back(second);}noteSelection=std::move(splitSelection);changed();return;}
            if(command=='Q'){applyNoteTool(NoteTool::Quantize);return;}
         }else if(mode==0||mode==4){
            if(command=='C'||command=='X'){
                clipClipboard.clear();clipPatternClipboard.reset();clipSampleClipboard=t.sample;
                if(auto*clip=editingClip()){clipClipboard.push_back(*clip);clipClipboard[0].beat=0;if(!t.sample)clipPatternClipboard=Pattern{"Copied pattern",patternLength(t,clip->pattern),patternNotes(t,clip->pattern)};}
                if(command=='X'&&!t.clips.empty()){history();int index=(int)clamp(selectedClip<0?0:selectedClip,0,t.clips.size()-1);t.clips.erase(t.clips.begin()+index);selectedClip=-1;changed();}return;
            }
            if((command=='D'||command=='B')&&editingClip()){
                history();Clip clip=*editingClip();clip.beat+=clip.length;t.clips.push_back(clip);selectedClip=(int)t.clips.size()-1;project.bars=std::min(4096,std::max(project.bars,barsForEnd(clip.beat+clip.length)));changed();
            }else if(command=='V'&&!clipClipboard.empty()){
                if((clipSampleClipboard&&t.sample!=clipSampleClipboard&&!t.clips.empty())||(!clipSampleClipboard&&t.sample)){notify(L"Вставь клип на пустую дорожку соответствующего типа");return;}
                if(clipPatternClipboard&&t.patterns.size()>=255){notify(L"Максимум 256 паттернов на дорожке");return;}
                history();int pattern=0;
                if(clipSampleClipboard)t.sample=clipSampleClipboard;
                else if(clipPatternClipboard){if(t.clips.empty()&&t.notes.empty()&&t.patterns.empty()){t.notes=clipPatternClipboard->notes;t.patternLength=clipPatternClipboard->length;t.patternName=clipPatternClipboard->name;}else{t.patterns.push_back(*clipPatternClipboard);pattern=(int)t.patterns.size();}t.activePattern=pattern;}
                for(auto clip:clipClipboard){clip.pattern=pattern;clip.beat+=quantize(editCursorBeat);t.clips.push_back(clip);selectedClip=(int)t.clips.size()-1;project.bars=std::min(4096,std::max(project.bars,barsForEnd(clip.beat+clip.length)));}changed();
            }
        }
    }

    __attribute__((noinline)) void mouseDown(float x,float y,bool right=false,bool doubleClick=false){
        gestureX=x;gestureY=y;
        if(quickOpen){quickClick(x,y,right);return;}
        if(colorPaletteOpen){if(right||!colorPaletteRect.contains(x,y)){colorPaletteOpen=false;InvalidateRect(window,nullptr,FALSE);return;}for(auto h:hits)if(h.rect.contains(x,y)){if(h.action==PaletteClose){colorPaletteOpen=false;InvalidateRect(window,nullptr,FALSE);}else if(h.action==PaletteChoice){if(h.index==-2)exactPlaylistColor();else choosePlaylistColor(h.index);}return;}return;}routingFocused=false;focusedFxTrack=focusedFxSlot=-1;focusedSourceTrack=-1;buttonPointerDown=false;if(!right)for(auto i=hits.rbegin();i!=hits.rend();++i)if(i->rect.contains(x,y)){if(i->rect.h<=88&&i->rect.w<=800){pressedButton=i->rect;buttonPointerDown=true;cinemaClicked(*i);InvalidateRect(window,nullptr,FALSE);}break;}
        if(deskOpen){if(!right)for(auto h:hits)if(h.rect.contains(x,y)){if(h.action==DeskCommand&&h.index==7900){if(productionTool==2)chooseTakeAt(y);toolDrag=productionTool;curveInput.clear();if(productionTool==17)history();toolMove(x,y);toolFrom=toolTo;SetCapture(window);}else if(h.action==DeskCommand&&h.index>=8000){deskDrag=h.index-8000;deskWarp=deskDrag/2;SetCapture(window);deskWarpMove(x);}else action(h);break;}return;}
        if(generatorOpen){if(!right)for(auto h:hits)if(h.action==GeneratorCommand&&h.rect.contains(x,y)){generatorAction(h.index);break;}return;}
        if(!introDismissed&&introEnabled&&animationLevel>0&&introTime&&GetTickCount64()-introTime<3800){introDismissed=true;InvalidateRect(window,nullptr,FALSE);return;}
        if(openMenu>=0&&!menuDrop.contains(x,y)&&y>=0){openMenu=-1;InvalidateRect(window,nullptr,FALSE);return;}
        SetFocus(window);if(playlistMarkerClick(x,y,right,doubleClick))return;selectedMarker=-1;if(!settingsOpen&&!exportBusy&&!exportSettingsOpen&&openMenu<0)navigationFocus=maximizedPane==5?1:maximizedPane==6?2:(leftPanelVisible&&x<work.x&&maximizedPane<0)?1:(inspectorVisible&&x>width-inspectorWidth-14&&maximizedPane<0)?2:(mode==0&&autoLane.w>0&&y>=autoLane.y-29&&autoLane.contains(x,std::max(y,autoLane.y)))?3:(mixerDockVisible&&(mode==0||mode==2)&&y>mixerDockHeaderY())?4:0;hoverTool=-1;hoverVisible=false;if(!settingsOpen&&!exportBusy&&!exportSettingsOpen&&openMenu<0&&editorVisible&&mode==0&&automationVisible&&automationInput(x,y,right)){navigationFocus=3;return;}if(!audioRecording&&!settingsOpen&&!exportBusy&&!exportSettingsOpen&&openMenu<0&&editorVisible&&mode==0&&!right&&!(GetKeyState(VK_SHIFT)&0x8000)&&!(GetKeyState(VK_CONTROL)&0x8000)&&Rect{arrangement.x-7,arrangement.y,arrangement.w+14,arrangement.h}.contains(x,y)){double beat=engine.beat.load();float playX=arrangement.x+(float)((beat-viewStart)/(visibleBars*4))*arrangement.w;if(beat>=viewStart&&beat<=viewStart+visibleBars*4&&std::abs(x-playX)<=7&&!playlistClipOwnsPointer(x,y)){drag={None,arrangement,selected,7};editGesture=true;seekPreview=beat;SetCapture(window);mouseMove(x,y);return;}}for(auto i=hits.rbegin();i!=hits.rend();i++)if(i->rect.contains(x,y)){Hit h=*i;if(h.action==SongMap){beginSongMap(h,x,right,doubleClick);return;}if(h.action==MixerRoutePort){if(right||doubleClick)mixerPortMenu(h.index);else toggleMixerPort(h.index);return;}if(h.action==InstrumentSlot||h.action==MixerSource)focusedSourceTrack=h.index;if(h.action==SidechainGain||h.action==SidechainMode||h.action==SidechainLinkMenu){routingFocused=true;sidechainFocusSource=h.index;sidechainFocusSlot=h.extra;}if(right&&h.action==ChannelEq){openChannelEq(h.index,true);return;}if(h.action==ScalarSlider){beginScalar(h,x,y);return;}if(h.action==EditorResize){if(!right)beginEditorResize(h,x,y,doubleClick);return;}if(h.action==PlaylistTrackResize){if(right)return;if(doubleClick){history();if(h.extra){if(auto*f=trackFolder(h.index))f->playlistHeight=0;}else channel(h.index).playlistHeight=0;changed();return;}history();drag=h;drag.extra=h.extra?63:62;dragStartY=y;oldValue=h.rect.h;int row=-1;for(int i=0;i<(int)projectRows.size();i++)if(projectRows[i].folder==bool(h.extra)&&projectRows[i].id==h.index){row=i;break;}if(row>=0)oldValue=playlistLayout.height(row);editGesture=true;SetCapture(window);return;}if(h.action==SidechainGain){if(right){sidechainContext(h.index,h.extra);return;}if(doubleClick){sidechainExact(h.index,h.extra);return;}if(auto*send=sidechainSend(h.index,h.extra)){history();drag=h;oldValue=send->gain;dragStartY=y;editGesture=true;sidechainFocusSource=h.index;sidechainFocusSlot=h.extra;SetCapture(window);}return;}if(right&&h.action==MonitorAudio){trackInputMenu(h.index);return;}if(!right&&h.action==NavScrollbar){beginNav(h.index,x,y);return;}if(doubleClick&&h.action==Tab){showEditor(h.index);toggleMaximize(h.index);return;}if(h.action==TimeSignature){meterMenu(right);return;}if(!right&&doubleClick&&h.action==Select&&h.index!=MasterChannel){renameTrack(h.index);return;}if(h.action==TempoDisplay){if(right)tempoPrompt();return;}if(!right&&doubleClick&&h.action==PanelSplitter&&h.index==5){mixerDockHeight=143;mixerDockVisible=true;saveSettings();InvalidateRect(window,nullptr,FALSE);return;}if(!right&&h.action==PanelSplitter){drag=h;dragStartX=x;dragStartY=y;oldValue=h.index==0?browserWidth:h.index==1?inspectorWidth:h.index==2?mixerDockHeight:h.index==3?automationHeight:h.index==5?dockHeight():velocityHeight;drag.extra=70+h.index;editGesture=true;SetCapture(window);return;}if(right&&h.action==BrowserItem){browserFavoriteMenu(h.index);return;}if(right&&h.action==InstrumentSlot){instrumentSlotMenu();return;}if(!right&&h.action==BrowserItem&&!doubleClick&&h.index>=0&&h.index<(int)browserEntries.size()&&!browserEntries[h.index].folder){browserChoose(h.index,false);browserDragPath=browserEntries[h.index].path;browserDragging=false;dragStartX=x;dragStartY=y;drag={None,h.rect,selected,60};editGesture=true;SetCapture(window);return;}if(right&&h.action==ClickMenu){clickMenu();return;}if(!right&&h.action==None&&h.extra>=100&&mode==2&&(GetKeyState(VK_SHIFT)&0x8000)){beginStepVelocity(h,x,y);return;}if(!right&&h.action==SequenceMap){beginSequenceMap(h,x);return;}if(right&&h.action==None&&h.extra>=100){stepContext(h);return;}if(right&&h.action==ProjectFolderToggle){projectFolderMenu(h.index);return;}if(right&&h.action==ProjectTreeTrack){trackContext(h.index);return;}if(right&&h.action==Select){if(mixerControl(h))mixerStripContext(h.index);else trackContext(h.index);return;}if(!right&&h.action==Select&&(mixerControl(h)||(editorVisible&&mode==0&&h.rect.y>=arrangement.y&&h.rect.x<arrangement.x))){mixerSelect(h.index,mode==0&&!mixerControl(h));if(mode==0&&!mixerControl(h)){playlistTracksFocused=true;playlistSelectedTracks=mixerSelection;}return;}if(h.action==FolderSelect&&doubleClick){folderAction(FolderSelect,h.index,h.extra);folderAction(FolderEdit,h.index);return;}if(h.action==BrowserItem&&doubleClick){browserChoose(h.index,true);return;}if(h.action==AudioPad&&right){padMenu(h.index);return;}if(h.action==Volume||h.action==Pan){if(right||doubleClick){mixerExact(h,h.action==Pan);return;}beginMixerGesture(h);history();drag=h;oldValue=channel(h.index).pan;dragStartX=x;dragStartY=y;editGesture=true;SetCapture(window);mouseMove(x,y);return;}if(right&&h.action==PluginSlot){pluginContext(h);return;}if(!right&&h.action==PluginSlot&&pluginExists(h.index,h.extra)){focusedFxTrack=h.index;focusedFxSlot=h.extra;beginPluginDrag(h,x,y);return;}action(h);return;}
        if(exportBusy||exportSettingsOpen||settingsOpen)return;if(!editorVisible)return;if(mode==7&&automationInput(x,y,right))return;if(mode==1&&pianoInput(x,y,right,doubleClick))return;if(mode==4&&sampleInput(x,y,right,doubleClick))return;if(mode==0&&arrangementInput(x,y,right,doubleClick))return;
        auto&t=channel(selected);
        if(mode==0&&automationVisible&&automationInput(x,y,right)){navigationFocus=3;return;}

    }
    __attribute__((noinline)) void mouseMove(float x,float y){gestureX=x;gestureY=y;if(quickOpen){quickHover(x,y);return;}if(!hoverMouseInside){hoverMouseInside=true;TRACKMOUSEEVENT track{sizeof track,TME_LEAVE,window,0};TrackMouseEvent(&track);}if(hoverGlowEnabled&&animationLevel>0&&GetTickCount64()-lastPointerPaint>=16){lastPointerPaint=GetTickCount64();InvalidateRect(window,nullptr,FALSE);}if(!editGesture)updateToolHint(x,y);if(deskOpen){if(toolDrag>=0)toolMove(x,y);else if(deskDrag>=0)deskWarpMove(x);return;}if(generatorOpen)return;if(editGesture&&drag.action==SongMap){dragSongMap(x);return;}if(editGesture&&drag.extra==97){dragSequenceMap(x);return;}if(editGesture&&drag.extra==96){dragStepVelocity(x,y);return;}if(editGesture&&drag.action==ScalarSlider){moveScalar(x,y);return;}if(drag.action==EditorResize&&editGesture){resizeEditor(x,y);return;}if(!editGesture){updatePlaylistHover(x,y);for(auto&h:hits)if(h.action==EditorResize&&h.rect.contains(x,y)){SetCursor(LoadCursorW(nullptr,h.index==1?IDC_SIZENS:IDC_SIZEWE));return;}for(auto&h:hits)if((h.action==PanelSplitter||h.action==PlaylistTrackResize)&&h.rect.contains(x,y)){SetCursor(LoadCursorW(nullptr,h.action==PanelSplitter&&h.index<2?IDC_SIZEWE:IDC_SIZENS));return;}if(editorVisible&&mode==0&&automationVisible&&autoLane.contains(x,y)){SetCursor(LoadCursorW(nullptr,IDC_CROSS));return;}if(playlistClipCursor(x,y))return;SetCursor(LoadCursorW(nullptr,IDC_ARROW));return;}if(drag.extra==62||drag.extra==63){float value=(float)clamp(oldValue+y-dragStartY,24,600);if(drag.extra==63){if(auto*f=trackFolder(drag.index))f->playlistHeight=value;}else channel(drag.index).playlistHeight=value;modified=true;InvalidateRect(window,nullptr,FALSE);return;}if(drag.action==SidechainGain){if(auto*send=sidechainSend(drag.index,drag.extra)){float sensitivity=(GetKeyState(VK_CONTROL)&0x8000)?.001f:.01f;send->gain=(float)clamp(oldValue+(dragStartY-y)*sensitivity,0,1.5);changed();}return;}if(drag.extra==9||drag.extra==10){automationDrawPoint(x,y);return;}if(drag.extra==80){navDrag(x,y);return;}if(drag.extra>=70&&drag.extra<=75){resizePanel(drag.extra-70,x,y);return;}if(drag.extra==61){pluginDragging=pluginDragging||std::abs(x-dragStartX)+std::abs(y-dragStartY)>7;InvalidateRect(window,nullptr,FALSE);return;}if(drag.extra==60){browserDragging=browserDragging||std::abs(x-dragStartX)+std::abs(y-dragStartY)>7;InvalidateRect(window,nullptr,FALSE);return;}if(drag.extra>=20&&drag.extra<=25){pianoGesture(x,y);return;}if(drag.extra==30){dragLabSelection(x);return;}if(drag.extra>=40){arrangementGesture(x,y);return;}if(drag.extra==7){seekPreview=clamp(viewStart+(x-arrangement.x)/arrangement.w*visibleBars*4,0,std::max(0.,project.bars*4.-.00001));editCursorBeat=seekPreview;engine.seek=seekPreview;engine.beat=seekPreview;InvalidateRect(window,nullptr,FALSE);return;}if(drag.action==Volume&&drag.index==MasterChannel){float v=drag.extra==1?1-(y-drag.rect.y)/drag.rect.h:(x-drag.rect.x)/drag.rect.w;project.master.volume=(float)clamp(v*1.5,0,1.5);changed();return;}auto&t=channel(drag.index);
        if(drag.action==Volume){float v=drag.extra==1?1-(y-drag.rect.y)/drag.rect.h:(x-drag.rect.x)/drag.rect.w;changeMixerValue(drag,(float)clamp(v*1.5,0,1.5),false);return;}
        else if(drag.action==Pan){changeMixerValue(drag,(float)clamp(drag.extra==2?oldValue+((x-dragStartX)-(y-dragStartY))*.008f:(x-drag.rect.x)/drag.rect.w*2-1,-1,1),true);return;}
        else if(drag.extra==1&&dragIndex>=0&&dragIndex<(int)t.clips.size()){double beat=viewStart+(x-drag.rect.x)/drag.rect.w*visibleBars*4;auto&c=t.clips[dragIndex];if(resizeNote)c.length=clamp(quantize(oldValue+beat-dragStartBeat),.25,project.bars*4.-c.beat);else c.beat=clamp(quantize(oldBeat+beat-dragStartBeat),0,project.bars*4.-.25);}
        else if(drag.extra==2||drag.extra==3){double beat=clamp(viewStart+(x-autoLane.x)/autoLane.w*visibleBars*4,0,project.bars*4.);float value=(float)clamp(1-(y-autoLane.y-6)/(autoLane.h-12),0,1);
            if(drag.extra==3)t.automation.erase(std::remove_if(t.automation.begin(),t.automation.end(),[&](auto&p){return std::abs(p.beat-beat)<visibleBars*.15;}),t.automation.end());else putPoint(t,quantize(beat),value,snapping?.12:.05);}
        else if(drag.extra==4&&dragIndex>=0&&dragIndex<(int)editNotes(t).size()){double beat=(x-piano.x)/piano.w*editLength(t),delta=quantize(oldBeat+beat-dragStartBeat)-oldBeat;int pitchDelta=(int)std::round((dragStartY-y)/pianoRow);double minimumBeat=64,maximumBeat=0;int minimumPitch=127,maximumPitch=0;for(auto&item:gestureNotes){minimumBeat=std::min(minimumBeat,item.second.beat);maximumBeat=std::max(maximumBeat,item.second.beat);minimumPitch=std::min(minimumPitch,item.second.pitch);maximumPitch=std::max(maximumPitch,item.second.pitch);}delta=clamp(delta,-minimumBeat,editLength(t)-.25-maximumBeat);pitchDelta=(int)clamp(pitchDelta,-minimumPitch,127-maximumPitch);for(auto&item:gestureNotes)if(item.first<(int)editNotes(t).size()){auto&n=editNotes(t)[item.first];if(resizeNote)n.length=clamp(item.second.length+quantize(oldValue+beat-dragStartBeat)-oldValue,.25,editLength(t)-n.beat);else{n.beat=item.second.beat+delta;n.pitch=item.second.pitch+pitchDelta;}}}
        else if(drag.extra==6){float xx=(float)clamp(x,piano.x,piano.x+piano.w),yy=(float)clamp(y,piano.y,piano.y+piano.h);selectionBox={std::min(dragStartX,xx),std::min(dragStartY,yy),std::abs(xx-dragStartX),std::abs(yy-dragStartY)};noteSelection=selectionBase;for(size_t i=0;i<editNotes(t).size();i++){auto&note=editNotes(t)[i];float nx=piano.x+(float)(note.beat/editLength(t))*piano.w,nw=(float)(note.length/editLength(t))*piano.w,ny=piano.y+(octave+23-note.pitch)*pianoRow;if(nx+nw>=selectionBox.x&&nx<=selectionBox.x+selectionBox.w&&ny+pianoRow>=selectionBox.y&&ny<=selectionBox.y+selectionBox.h)noteSelection.insert((int)i);}InvalidateRect(window,nullptr,FALSE);return;}
        else if(drag.extra==5&&dragIndex>=0&&dragIndex<(int)editNotes(t).size())editNotes(t)[dragIndex].velocity=(float)clamp(1-(y-velocity.y)/velocity.h,.02,1);
        changed();
    }
    __attribute__((noinline)) void mouseUp(){if(toolDrag>=0){endToolDrag();return;}if(editGesture&&drag.action==ScalarSlider)saveSettings();buttonPointerDown=false;InvalidateRect(window,nullptr,FALSE);if(deskDrag>=0){deskDrag=-1;ReleaseCapture();return;}if(editGesture&&drag.extra==40&&playlistCtrlPending){playlistCtrlPending=false;clipSelection=playlistCtrlBase;if(playlistCtrlClip>=0){auto item=std::make_pair(playlistCtrlTrack,playlistCtrlClip);if(!clipSelection.erase(item))clipSelection.insert(item);selected=playlistCtrlTrack;liveTrack=selected;selectedClip=playlistCtrlClip;}else clipSelection.clear();}mixerGesture.clear();automationLastBeat=-1;if(editGesture&&drag.extra==61){finishPluginDrag();return;}if(editGesture&&drag.extra==42){if(!timelineRangeDragged){if(rangeGesture==3){history();project.rangeEnabled=!project.rangeEnabled;changed();}else{engine.seek=dragStartBeat;editCursorBeat=dragStartBeat;}}else notify(L"Selected range: "+number((project.loopEnd-project.loopStart)/4,2)+L" bars. Export → Loop / ruler");}if(editGesture&&(drag.action==EditorResize||(drag.extra>=70&&drag.extra<=75)))saveSettings();if(editGesture&&drag.extra==60){bool drop=browserDragging;browserDragging=false;editGesture=false;ReleaseCapture();if(drop)dropFile(browserDragPath,gestureX,gestureY);InvalidateRect(window,nullptr,FALSE);return;}if(editGesture&&drag.extra==45)finishPlaylistMarkerDrag();if(editGesture&&drag.extra==41)commitClipGesture();if(previewPitch>=0){midi(0x80|(previewPitch<<8),previewTrack);previewPitch=-1;}if(auditionPitch>=0){midi(0x80|(auditionPitch<<8),auditionTrack);auditionPitch=-1;}if(editGesture){bool tempoChanged=tempoAutomation&&(drag.extra==9||drag.extra==10);editGesture=false;seekPreview=-1;ReleaseCapture();if(tempoChanged)pendingPublish=true;if(pendingPublish)publish();InvalidateRect(window,nullptr,FALSE);}}
    void wheel(float x,float y,int delta){if(quickOpen){quickStep(delta>0?-1:1);return;}if(deskOpen){if(deskTab==6){deskAction(delta>0?1190:1191);return;}deskPage=std::max(0,deskPage+(delta>0?-1:1));InvalidateRect(window,nullptr,FALSE);return;}if(generatorOpen)return;if(settingsOpen&&settingsTab==3){for(int kind=0;kind<2;kind++)if(folderLists[kind].contains(x,y)){auto&roots=kind?pluginRoots:soundRoots;folderScroll[kind]=(int)clamp(folderScroll[kind]+(delta>0?-3:3),0,std::max(0,(int)roots.size()-folderVisible));InvalidateRect(window,nullptr,FALSE);return;}}if(settingsOpen||exportBusy||exportSettingsOpen||openMenu>=0)return;if(mixerWheel(x,y,delta))return;if(editorVisible&&mode==1&&piano.w>0&&Rect{piano.x,piano.y+piano.h+3,piano.w,20}.contains(x,y)){setNavigation(2,pianoStart-delta/double(WHEEL_DELTA)*std::max(.25,pianoSpan/8));return;}for(auto&hit:hits)if(hit.action==SidechainGain&&hit.rect.contains(x,y)){if(auto*send=sidechainSend(hit.index,hit.extra)){history();send->gain=(float)clamp(send->gain+delta/double(WHEEL_DELTA)*((GetKeyState(VK_CONTROL)&0x8000)?.005:.025),0,1.5);changed();}return;}if(tempoRect.contains(x,y)){double step=(GetKeyState(VK_MENU)&0x8000)?10:(GetKeyState(VK_CONTROL)&0x8000)?.1:1;setTempo(project.bpm+step*delta/WHEEL_DELTA,true);return;}if(leftPanelVisible&&browserVisible&&(maximizedPane==5||(maximizedPane<0&&x<work.x))){if(browserTab==3)projectTreeScroll+=delta>0?-3:3;else browserScroll+=delta>0?-3:3;InvalidateRect(window,nullptr,FALSE);return;}if(inspectorVisible&&maximizedPane<0&&x>width-inspectorWidth-14){fxScroll[selected]=clamp(fxScroll[selected]-delta/double(WHEEL_DELTA)*.7,0,std::max(0,(int)plugins[selected].size()-4));InvalidateRect(window,nullptr,FALSE);return;}if(!editorVisible)return;if(mode==9){setNavigation(13,clamp(arrangerRoleOffset+(delta>0?-3:3),0,std::max(0,(int)project.tracks.size()-arrangerRoleRows)));return;}if(mode==2&&work.contains(x,y)){if(GetKeyState(VK_CONTROL)&0x8000)setSequencerZoom(sequencerZoom*(delta>0?1.125:1/1.125));else if(GetKeyState(VK_SHIFT)&0x8000)setNavigation(14,sequencerStepStart+(delta>0?-1:1));else setNavigation(1,clamp(trackOffset+(delta>0?-3:3),0,std::max(0,(int)project.tracks.size()-sequencerRows())));return;}if(mode==7){if(GetKeyState(VK_CONTROL)&0x8000)zoomTimelineAt(x,automationPlot,automationStart,automationSpan,project.bars*4.,1,project.bars*4.,delta);else automationStart+=(delta>0?-1:1)*automationSpan*.15;normalizeAutomationView();}else if(mode==1&&selected!=MasterChannel){if(GetKeyState(VK_CONTROL)&0x8000)zoomTimelineAt(x,piano,pianoStart,pianoSpan,pianoTimelineLength(),1,256,delta);else if((GetKeyState(VK_MENU)|GetKeyState(VK_SHIFT))&0x8000)pianoStart=clamp(pianoStart+(delta>0?-1:1)*pianoSpan*.2,0,std::max(0.,pianoTimelineLength()-pianoSpan));else octave=(int)clamp(octave+(delta>0?3:-3),0,128-pianoKeys);}else if(mode==4&&selected!=MasterChannel&&editingSample()){if(GetKeyState(VK_CONTROL)&0x8000){double total=editingSample()->left.size()/double(editingSample()->rate);if(total>0)zoomTimelineAt(x,audioWave,audioStart,audioSpan,total,std::min(.001,total),total,delta);}else audioStart=clamp(audioStart+(delta>0?-1:1)*audioSpan*.2,0,std::max(0.,editingSample()->left.size()/double(editingSample()->rate)-audioSpan));}else if(x>width-250&&y>490&&y<680)slotOffset=(int)clamp(slotOffset+(delta>0?-4:4),0,std::max(0,(int)plugins[selected].size()-4));else if(mode==3||x<work.x)trackOffset=(int)clamp(trackOffset+(delta>0?-3:3),0,std::max(0,(int)project.tracks.size()-(mode==3?mixerPageTracks:8)));else if(mode==0){if(GetKeyState(VK_CONTROL)&0x8000)zoomPlaylistAt(x,delta);else if(GetKeyState(VK_SHIFT)&0x8000)viewStart=clamp(viewStart+(delta>0?-1:1)*visibleBars,0,std::max(0.,project.bars*4.-visibleBars*4));else playlistRowOffset=clamp(playlistRowOffset-delta/double(WHEEL_DELTA)*.7,0,playlistLayout.maxOffset());}InvalidateRect(window,nullptr,FALSE);}
    std::map<int,std::vector<ExpressionPoint>>recordExpression;
    void midi(uint32_t message,int track=-1,bool enqueue=true,double timestamp=-1){int tr=track<0?liveTrack.load():track;if(tr<0||tr>=(int)project.tracks.size())return;if(enqueue&&!engine.midiQueue.push({message,tr}))engine.midiPanic=true;midiRecall.push({message,tr,GetTickCount64()/1000.});int cmd=message&0xf0,pitch=(message>>8)&127,vel=(message>>16)&127;
        if(recording&&!audioRecording&&timestamp!=-2&&engine.countInRemaining<=0&&project.tracks[tr].mpe&&
           (cmd==0xe0||cmd==0xd0||(cmd==0xb0&&pitch==74))){
            for(auto&kv:recordNotes)if(kv.first/128==tr*16+int(message&15)){
                double len=editLength(project.tracks[tr]),beat=std::fmod(timestamp<0?engine.beat.load():timestamp,len)-kv.second.first;
                auto&points=recordExpression[kv.first];if(points.size()<4096)points.push_back({beat<0?beat+len:beat,message});
            }
        }
        if(recording&&!audioRecording&&timestamp!=-2&&engine.countInRemaining<=0&&(cmd==0x90||cmd==0x80)){int key=tr*2048+(message&15)*128+pitch;double beat=std::fmod(timestamp<0?engine.beat.load():timestamp,editLength(project.tracks[tr]));if(cmd==0x90&&vel){recordNotes[key]={beat,vel/127.f};recordExpression.erase(key);}else{auto entry=recordNotes.find(key);if(entry!=recordNotes.end()){auto&t=project.tracks[tr];double start=entry->second.first,len=beat-start;if(len<0)len+=editLength(t);editNotes(t).push_back({quantize(start),std::max(.25,quantize(len)),pitch,std::max(.05f,entry->second.second)});editNotes(t).back().channel=message&15;editNotes(t).back().expression=std::move(recordExpression[key]);recordExpression.erase(key);if(t.clips.empty())t.clips.push_back({0,editLength(t),t.activePattern});recordNotes.erase(entry);changed();}}}
    }
    void finishMidiRecording(){if(!recording||audioRecording)return;for(auto&entry:recordNotes){int track=entry.first/2048,pitch=entry.first%128;if(track>=(int)project.tracks.size())continue;auto&t=project.tracks[track];double length=std::fmod(engine.beat.load(),editLength(t))-entry.second.first;if(length<0)length+=editLength(t);editNotes(t).push_back({quantize(entry.second.first),std::max(.25,quantize(length)),pitch,entry.second.second});editNotes(t).back().channel=(entry.first/128)&15;editNotes(t).back().expression=std::move(recordExpression[entry.first]);if(t.clips.empty())t.clips.push_back({0,editLength(t),t.activePattern});changed();}recordNotes.clear();recording=false;engine.countInRequest=-1;engine.countInRemaining=0;}
    void receiveMidi(){IncomingMidi message;while(incomingMidi.pop(message))midi(message.message,message.track,false,message.beat);}
    void loadSettings(){try{Json j=settingsStore.load(stateRoot/L"settings.json");if(j.is_object()){playlistZoomX=clamp(j.value("playlistZoomX",.35),0,1);playlistZoomY=clamp(j.value("playlistZoomY",.25),0,1);waveformZoom=clamp(j.value("waveformZoom",1.),1,16);playlistToolMask=(unsigned)j.value("playlistToolMask",127)&127;playlistTwoRows=j.value("playlistTwoRows",false);automationGrid=validPianoSnap(j.value("automationGrid",.25));automationStrength=clamp(j.value("automationStrength",1.),0,1);pianoExpressionVisible=j.value("pianoExpressionVisible",false);pianoToolbarCollapsed=j.value("pianoToolbarCollapsed",false);transportCompact=j.value("compactTransport",false);loadDrumGeneratorSettings(j);frameLimit=normalizedFrameLimit(j.value("frameLimit",60));framePacer.setLimit(frameLimit);dspThreads=(int)clamp(j.value("dspThreads",0),0,availableDspProcessors());engine.renderer.configureWorkers(dspThreads);soundRootsConfigured=j.contains("soundRoots");pluginRootsConfigured=j.contains("pluginRoots");for(auto&path:cleanFolderList(j.value("soundRoots",Json::array())))soundRoots.push_back(pluto::wide(path.get<std::string>()));for(auto&path:cleanFolderList(j.value("pluginRoots",Json::array())))pluginRoots.push_back(pluto::wide(path.get<std::string>()));controllerEnabled=j.value("controllerEnabled",true);controllerFeedbackEnabled=j.value("controllerFeedback",true);controllerPickup=j.value("controllerPickup",true);controllerProfile=(ControllerProfile)(int)clamp(j.value("controllerProfile",0),0,6);desiredControlInput=pluto::wide(j.value("controllerInput","auto"));desiredControlInputName=pluto::wide(j.value("controllerInputName",""));desiredControlOutputName=pluto::wide(j.value("controllerOutputName",""));desiredControlOutput=pluto::wide(j.value("controllerOutput","auto"));seenAutoPluginRoots=cleanFolderList(j.value("seenAutoPluginRoots",Json::array()));controllerMaps=j.value("controllerMaps",Json::object());if(!controllerMaps.is_object())controllerMaps=Json::object();stemPreferences=j.value("stemPreferences",Json::object());if(!stemPreferences.is_object())stemPreferences=Json::object();favoritePlugins=cleanFavorites(j.value("starredPlugins",Json::array()));ui::language=(int)clamp(j.value("language",1),0,1);desiredInput=pluto::wide(j.value("midiInput",""));desiredInputId=pluto::wide(j.value("midiInputId",""));desiredOutputId=pluto::wide(j.value("midiOutputId",""));desiredOutput=pluto::wide(j.value("midiOutput",""));desiredAudio=pluto::wide(j.value("audioOutput",""));desiredCapture=pluto::wide(j.value("audioInput",""));engine.aggregateEnabled=j.value("aggregateEnabled",false);aggregateName=pluto::wide(j.value("aggregateName","Pluto Aggregate"));for(int i=0;i<3;i++){auto key=std::to_string(i);engine.aggregateOutputIds[i]=pluto::wide(j.value("aggregateOutput"+key,""));engine.aggregateInputIds[i]=pluto::wide(j.value("aggregateInput"+key,""));engine.aggregateSources[i]=(int)clamp(j.value("aggregateSource"+key,MasterChannel),0,MasterChannel);if(j.value("trackLimit",256)<=256&&engine.aggregateSources[i]==256)engine.aggregateSources[i]=MasterChannel;}reconnect=j.value("reconnect",true);animationLevel=(int)clamp(j.value("animationLevel",2),0,3);motion=animationLevel>0;hoverGlowEnabled=j.value("hoverGlow",true);tooltipsEnabled=j.value("tooltips",true);scaleRoot=(int)clamp(j.value("scaleRoot",0),0,11);scaleMode=(int)clamp(j.value("scaleMode",0),0,ScaleCount-1);uiTheme=(int)clamp(j.value("theme",3),0,7);if(uiTheme==0&&!j.contains("auroraVersion"))uiTheme=3;try{if(j.contains("customTheme"))customTheme=readTheme(j.at("customTheme"));}catch(...){if(uiTheme==7)uiTheme=0;}readPanelWidths(j);mixerDockHeight=(float)clamp(j.value("mixerHeight",143.),90,300);automationHeight=(float)clamp(j.value("automationHeight",58.),48,260);velocityHeight=(float)clamp(j.value("velocityHeight",77.),50,220);introEnabled=j.value("introEnabled",true);typingPiano=j.value("typingPiano",false);ghosts=j.value("ghosts",true);scaleHelpers=j.value("scaleHelpers",true);browserAutoPreview=j.value("browserAutoPreview",true);uiZoom=clamp(j.value("uiZoom",1.),.65,1.6);sequencerZoom=clamp(j.value("sequencerZoom",1.),.5,2.);sequencerBars=validSequencerBars(j.value("sequencerBars",1));pianoEditorHeight=(float)clamp(j.value("pianoEditorHeight",0.),0,5000);sequencerEditorWidth=(float)clamp(j.value("sequencerEditorWidth",0.),0,8000);pianoKeyHeight=(float)clamp(j.value("pianoKeyHeight",0.),0,36);pianoSnapStep=validPianoSnap(j.value("pianoSnapStep",.25));pianoSnapping=j.value("pianoSnapping",true);autosaveInterval=(ULONGLONG)clamp(j.value("autosaveSeconds",30),10,120)*1000;engine.metronome=j.value("metronome",false);engine.metronomeSound=(int)clamp(j.value("metronomeSound",0),0,4);countInBars=(int)clamp(j.value("countInBars",1),1,2);countInMidi=j.value("countInMidi",true);engine.requestedRate=j.value("asioRate",0.);engine.requestedBuffer=(int)clamp(j.value("asioBuffer",0),0,4096);engine.asioInput=(int)clamp(j.value("asioInput",0),-1,255);engine.asioOutput=(int)clamp(j.value("asioOutput",0),0,254);}}catch(...){} configureHover();configureTooltips();}
    Json settingsJson(){storeControllerBindings();Json j={{"playlistZoomX",playlistZoomX},{"playlistZoomY",playlistZoomY},{"waveformZoom",waveformZoom},{"playlistToolMask",playlistToolMask},{"playlistTwoRows",playlistTwoRows},{"automationGrid",automationGrid},{"automationStrength",automationStrength},{"pianoExpressionVisible",pianoExpressionVisible},{"pianoToolbarCollapsed",pianoToolbarCollapsed},{"compactTransport",transportCompact},{"drumGenre",rhythmOptions.style},{"drumSubgenres",drumSubgenreChoices},{"dspThreads",dspThreads},{"controllerEnabled",controllerEnabled},{"controllerFeedback",controllerFeedbackEnabled},{"controllerPickup",controllerPickup},{"controllerProfile",(int)controllerProfile},{"controllerInput",utf8(desiredControlInput)},{"controllerInputName",utf8(desiredControlInputName)},{"controllerOutputName",utf8(desiredControlOutputName)},{"controllerOutput",utf8(desiredControlOutput)},{"controllerMaps",controllerMaps},{"seenAutoPluginRoots",seenAutoPluginRoots},{"stemPreferences",stemPreferences},{"starredPlugins",favoritePlugins},{"trackLimit",TrackCount},{"language",ui::language},{"scaleRoot",scaleRoot},{"scaleMode",scaleMode},{"panelLayoutVersion",1},{"browserWidth",browserWidth},{"inspectorWidth",inspectorWidth},{"mixerHeight",mixerDockHeight},{"automationHeight",automationHeight},{"velocityHeight",velocityHeight},{"theme",uiTheme},{"auroraVersion",1},{"customTheme",themeJson(customTheme)},{"animationLevel",animationLevel},{"frameLimit",frameLimit},{"hoverGlow",hoverGlowEnabled},{"tooltips",tooltipsEnabled},{"introEnabled",introEnabled},{"typingPiano",typingPiano},{"ghosts",ghosts},{"scaleHelpers",scaleHelpers},{"browserAutoPreview",browserAutoPreview},{"uiZoom",uiZoom},{"sequencerZoom",sequencerZoom},{"sequencerBars",sequencerBars},{"pianoEditorHeight",pianoEditorHeight},{"sequencerEditorWidth",sequencerEditorWidth},{"pianoKeyHeight",pianoKeyHeight},{"pianoSnapStep",pianoSnapStep},{"pianoSnapping",pianoSnapping},{"autosaveSeconds",autosaveInterval/1000},{"soundRoots",Json::array()},{"pluginRoots",Json::array()},{"metronomeSound",engine.metronomeSound.load()},{"metronome",engine.metronome.load()},{"countInMidi",countInMidi},{"countInBars",countInBars},{"midiInput",utf8(desiredInput)},{"midiInputId",utf8(desiredInputId)},{"midiOutputId",utf8(desiredOutputId)},{"midiOutput",utf8(desiredOutput)},{"audioOutput",utf8(desiredAudio)},{"audioInput",utf8(desiredCapture)},{"reconnect",reconnect},{"asioRate",engine.requestedRate.load()},{"asioBuffer",engine.requestedBuffer.load()},{"asioInput",engine.asioInput.load()},{"asioOutput",engine.asioOutput.load()}};j["aggregateEnabled"]=engine.aggregateEnabled;j["aggregateName"]=utf8(aggregateName);for(int i=0;i<3;i++){auto key=std::to_string(i);j["aggregateOutput"+key]=utf8(engine.aggregateOutputIds[i]);j["aggregateInput"+key]=utf8(engine.aggregateInputIds[i]);j["aggregateSource"+key]=engine.aggregateSources[i];}for(auto&path:soundRoots)j["soundRoots"].push_back(utf8(path.wstring()));for(auto&path:pluginRoots)j["pluginRoots"].push_back(utf8(path.wstring()));return j;}
    void saveSettings(){try{settingsStore.save(stateRoot/L"settings.json",settingsJson());}catch(const std::exception&e){notify(ui::translate(L"Cannot save settings")+L": "+pluto::wide(e.what()));}}
    static void CALLBACK midiCallback(HMIDIIN,UINT message,DWORD_PTR instance,DWORD_PTR data,DWORD_PTR){if(message!=MIM_DATA&&message!=MIM_MOREDATA)return;auto*app=(App*)instance;uint32_t value=(uint32_t)data;if(app->captureControllerMusic(value)){app->queueController(value);return;}int track=app->liveTrack.load(),command=value&0xf0,key=(value&15)*128+((value>>8)&127);bool on=command==0x90&&((value>>16)&127);if(on){int previous=app->inputNoteTracks[key].exchange(track);if(previous>=0&&!app->engine.midiQueue.push({(value&0xff0f)|0x80u,previous}))app->engine.midiPanic=true;}else if(command==0x80||command==0x90){int previous=app->inputNoteTracks[key].exchange(-1);if(previous>=0)track=previous;}if(!app->engine.midiQueue.push({value,track}))app->engine.midiPanic=true;if(app->incomingMidi.push({value,track,app->engine.countInRemaining>0?-2:app->engine.beat.load()}))PostMessageW(app->window,WM_APP+7,0,0);}
    void disconnectMidi(){disconnectController();engine.output=nullptr;if(midiIn){midiInStop(midiIn);midiInReset(midiIn);midiInClose(midiIn);midiIn=nullptr;}for(auto&track:inputNoteTracks)track=-1;if(midiOut){stopSweepNote();midiOutReset(midiOut);midiOutClose(midiOut);midiOut=nullptr;}}
    void connectMidi(){finishMidiRecording();finishAudioRecording();engine.stop();disconnectMidi();inputs=midiInputs();outputs=midiOutputs();midiTopology.clear();for(auto&p:inputs)midiTopology+=L"I:"+p.name+L"#"+p.uid+L"\n";for(auto&p:outputs)midiTopology+=L"O:"+p.name+L"#"+p.uid+L"\n";
        for(auto&in:inputs)if((!desiredInputId.empty()&&in.uid==desiredInputId&&(in.uid.rfind(L"winmm:",0)!=0||in.name==desiredInput))||(in.name==desiredInput&&std::count_if(inputs.begin(),inputs.end(),[&](auto&p){return p.name==desiredInput;})==1)){if(midiInOpen(&midiIn,in.id,(DWORD_PTR)midiCallback,(DWORD_PTR)this,CALLBACK_FUNCTION)==MMSYSERR_NOERROR)midiInStart(midiIn);else midiIn=nullptr;break;}
        for(auto&out:outputs)if((!desiredOutputId.empty()&&out.uid==desiredOutputId&&(out.uid.rfind(L"winmm:",0)!=0||out.name==desiredOutput))||(out.name==desiredOutput&&std::count_if(outputs.begin(),outputs.end(),[&](auto&p){return p.name==desiredOutput;})==1)){if(midiOutOpen(&midiOut,out.id,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)midiOut=nullptr;break;}engine.output=midiOut;connectController();engine.start(desiredAudio);}
    void refreshDeviceControls(){if(!deviceWindow)return;inputs=midiInputs();outputs=midiOutputs();audio=audioPorts();capturePorts=audioPorts(true);for(auto&port:asioPorts())audio.push_back({L"asio:"+port.id,L"ASIO / "+port.name});
        for(int id:{101,102,103,108,110,111,112,113})SendDlgItemMessageW(deviceWindow,id,CB_RESETCONTENT,0,0);
        int rateIndex=0,bufferIndex=0;for(int i=0;i<(int)asioRates.size();i++){auto label=i?number(asioRates[i])+L" Hz":L"Как в драйвере";SendDlgItemMessageW(deviceWindow,110,CB_ADDSTRING,0,(LPARAM)label.c_str());if(asioRates[i]==engine.requestedRate)rateIndex=i;}for(int i=0;i<(int)asioBuffers.size();i++){auto label=i?number(asioBuffers[i])+d(L" samples",L" отсч."):L"Драйвер";SendDlgItemMessageW(deviceWindow,111,CB_ADDSTRING,0,(LPARAM)label.c_str());if(asioBuffers[i]==engine.requestedBuffer)bufferIndex=i;}SendDlgItemMessageW(deviceWindow,110,CB_SETCURSEL,rateIndex,0);SendDlgItemMessageW(deviceWindow,111,CB_SETCURSEL,bufferIndex,0);
        SendDlgItemMessageW(deviceWindow,112,CB_ADDSTRING,0,(LPARAM)L"Вход выкл.");int inputPairs=std::max(1,(engine.asioInputs.load()+1)/2),outputPairs=std::max(1,engine.asioOutputs.load()/2);for(int i=0;i<inputPairs;i++){auto label=number(i*2+1)+L"–"+number(i*2+2);SendDlgItemMessageW(deviceWindow,112,CB_ADDSTRING,0,(LPARAM)label.c_str());}for(int i=0;i<outputPairs;i++){auto label=number(i*2+1)+L"–"+number(i*2+2);SendDlgItemMessageW(deviceWindow,113,CB_ADDSTRING,0,(LPARAM)label.c_str());}SendDlgItemMessageW(deviceWindow,112,CB_SETCURSEL,engine.asioInput<0?0:std::min(inputPairs,engine.asioInput.load()/2+1),0);SendDlgItemMessageW(deviceWindow,113,CB_SETCURSEL,std::min(outputPairs-1,engine.asioOutput.load()/2),0);
        SendDlgItemMessageW(deviceWindow,101,CB_ADDSTRING,0,(LPARAM)L"Системное устройство по умолчанию");int audioSelected=0;for(size_t i=0;i<audio.size();i++){ui::sendRaw(GetDlgItem(deviceWindow,101),CB_ADDSTRING,0,(LPARAM)audio[i].name.c_str());if(audio[i].id==desiredAudio)audioSelected=(int)i+1;}SendDlgItemMessageW(deviceWindow,101,CB_SETCURSEL,audioSelected,0);
        SendDlgItemMessageW(deviceWindow,108,CB_ADDSTRING,0,(LPARAM)L"Системный аудиовход по умолчанию");int captureSelected=0;for(size_t i=0;i<capturePorts.size();i++){ui::sendRaw(GetDlgItem(deviceWindow,108),CB_ADDSTRING,0,(LPARAM)capturePorts[i].name.c_str());if(capturePorts[i].id==desiredCapture)captureSelected=(int)i+1;}SendDlgItemMessageW(deviceWindow,108,CB_SETCURSEL,captureSelected,0);
        for(int id:{102,103})SendDlgItemMessageW(deviceWindow,id,CB_ADDSTRING,0,(LPARAM)L"Не подключено");int inSelected=0,outSelected=0;for(size_t i=0;i<inputs.size();i++){ui::sendRaw(GetDlgItem(deviceWindow,102),CB_ADDSTRING,0,(LPARAM)(inputs[i].name+L" / "+number(inputs[i].id+1)).c_str());if((!desiredInputId.empty()&&inputs[i].uid==desiredInputId)||(desiredInputId.empty()&&inputs[i].name==desiredInput))inSelected=(int)i+1;}
        for(size_t i=0;i<outputs.size();i++){ui::sendRaw(GetDlgItem(deviceWindow,103),CB_ADDSTRING,0,(LPARAM)(outputs[i].name+L" / "+number(outputs[i].id+1)).c_str());if((!desiredOutputId.empty()&&outputs[i].uid==desiredOutputId)||(desiredOutputId.empty()&&outputs[i].name==desiredOutput))outSelected=(int)i+1;}
        SendDlgItemMessageW(deviceWindow,102,CB_SETCURSEL,inSelected,0);SendDlgItemMessageW(deviceWindow,103,CB_SETCURSEL,outSelected,0);SendDlgItemMessageW(deviceWindow,107,BM_SETCHECK,reconnect?BST_CHECKED:BST_UNCHECKED,0);
#ifdef __APPLE__
EnableWindow(GetDlgItem(deviceWindow,108),FALSE);
#endif

    }
    #include "device_layout.inc"
    void paintDevice(Painter&p){RECT r;GetClientRect(deviceWindow,&r);p.fill({0,0,float(r.right/deviceZoom),float(r.bottom/deviceZoom)},panel);p.bat(44,38,.6f,crimson);p.text(L"USB / MIDI & AUDIO",{80,18,430,42},21,textColor,true);
#ifdef __APPLE__
        p.text(d(L"Audio Output · Core Audio",L"Аудиовыход · Core Audio"),{26,75,540,24},13,muted,false,0,false);
        p.text(d(L"Group devices in Audio MIDI Setup.",L"Объедини устройства в приложении «Настройка Audio-MIDI»."),{26,147,540,24},13,muted,false,0,false);
#else
        p.text(d(L"Audio Output · WASAPI or ASIO",L"Аудиовыход · WASAPI или ASIO"),{26,75,540,24},13,muted);
        p.text(d(L"Audio Input · WASAPI",L"Аудиовход · WASAPI"),{26,147,540,24},13,muted);
#endif
        p.text(L"MIDI-вход  /  клавиатура или контроллер",{26,219,540,24},13,muted);p.text(L"MIDI-выход  /  внешний синтезатор",{26,291,540,24},13,muted);
                for(auto&column:asioColumns())p.text(column.label,{column.x,365,column.w,24},12,muted);p.text((desiredAudio.rfind(L"asio:",0)==0?L"ASIO · ":L"WASAPI · ")+number(engine.rate.load())+L" Hz · "+number(engine.actualBuffer.load())+L" samples · OUT "+number(engine.latencyMs.load(),1)+L" ms · DSP "+number(engine.cpu.load(),2)+L"%",{26,516,535,24},11,muted);
                p.text(d(L"Choose your devices, then click Connect.",L"Выбери устройства и нажми «Подключить»."),{26,552,535,24},12,textColor);p.text(d(L"Enable monitoring to hear the input. Arm the track to record.",L"Включи мониторинг, чтобы слышать вход. Подготовь дорожку к записи."),{26,580,535,24},12,textColor);p.text(d(L"Use MIDI Output to send notes to a hardware synthesizer.",L"MIDI-выход передаёт ноты на внешний синтезатор."),{26,608,535,24},12,textColor);p.text(d(L"Input peak  ",L"Пик входа  ")+number(engine.capture.peak.load(),2)+d(L"  ·  Input latency  ",L"  ·  Задержка входа  ")+number(engine.inputLatencyMs.load(),1)+L" ms",{26,640,535,24},11,muted);
}
    static LRESULT CALLBACK deviceProc(HWND h,UINT message,WPARAM w,LPARAM l){auto*a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);if(message==WM_NCCREATE){a=(App*)((CREATESTRUCTW*)l)->lpCreateParams;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}
        if(!a)return DefWindowProcW(h,message,w,l);
        if(message==WM_CLOSE){closePanelWindow(h,true);return 0;}if(message==WM_ERASEBKGND)return 1;if(message==WM_SIZE){a->layoutDeviceControls();return 0;}if(message==WM_TIMER){a->invalidateDeviceStatus();return 0;}
        if(message==WM_COMMAND){if(LOWORD(w)==104){a->finishAudioRecording();int ad=(int)SendDlgItemMessageW(h,101,CB_GETCURSEL,0,0),in=(int)SendDlgItemMessageW(h,102,CB_GETCURSEL,0,0),out=(int)SendDlgItemMessageW(h,103,CB_GETCURSEL,0,0),cap=(int)SendDlgItemMessageW(h,108,CB_GETCURSEL,0,0);
                a->engine.stop();a->stopCaptures();a->desiredAudio=ad>0&&ad<=(int)a->audio.size()?a->audio[ad-1].id:L"";if(a->desiredAudio.rfind(L"asio:",0)==0)a->engine.aggregateEnabled=false;a->desiredInput=in>0&&in<=(int)a->inputs.size()?a->inputs[in-1].name:L"";a->desiredOutput=out>0&&out<=(int)a->outputs.size()?a->outputs[out-1].name:L"";
                a->desiredInputId=in>0&&in<=(int)a->inputs.size()?a->inputs[in-1].uid:L"";a->desiredOutputId=out>0&&out<=(int)a->outputs.size()?a->outputs[out-1].uid:L"";
                a->desiredCapture=cap>0&&cap<=(int)a->capturePorts.size()?a->capturePorts[cap-1].id:L"";
                int rate=(int)SendDlgItemMessageW(h,110,CB_GETCURSEL,0,0),buffer=(int)SendDlgItemMessageW(h,111,CB_GETCURSEL,0,0),input=(int)SendDlgItemMessageW(h,112,CB_GETCURSEL,0,0),output=(int)SendDlgItemMessageW(h,113,CB_GETCURSEL,0,0);a->engine.requestedRate=a->asioRates[(int)clamp(rate,0,a->asioRates.size()-1)];a->engine.requestedBuffer=a->asioBuffers[(int)clamp(buffer,0,a->asioBuffers.size()-1)];a->engine.asioInput=input<=0?-1:(input-1)*2;a->engine.asioOutput=std::max(0,output)*2;
                a->reconnect=SendDlgItemMessageW(h,107,BM_GETCHECK,0,0)==BST_CHECKED;a->connectMidi();a->restartInput();a->saveSettings();a->notify(L"Аудио / MIDI: "+(a->midiIn?a->desiredInput:L"без входа")+L" → "+(a->midiOut?a->desiredOutput:L"без выхода"));InvalidateRect(h,nullptr,FALSE);
            }else if(LOWORD(w)==115)a->openControllers();else if(LOWORD(w)==114)a->aggregateDevices();else if(LOWORD(w)==105)a->refreshDeviceControls();else if(LOWORD(w)==106)SendMessageW(h,WM_CLOSE,0,0);else if(LOWORD(w)==109){
#ifdef __APPLE__
ShellExecuteW(h,L"open",L"/System/Applications/Utilities/Audio MIDI Setup.app",nullptr,nullptr,SW_SHOW);
#else
if(a->desiredAudio.rfind(L"asio:",0)==0&&a->engine.state==1)a->engine.requestAsioPanel=true;else a->notify(L"Сначала подключи ASIO-драйвер");
#endif
}return 0;}
        if(message==WM_PAINT||message==WM_PRINTCLIENT){WindowPaintBuffer buffer(h,message==WM_PRINTCLIENT?(HDC)w:nullptr);Graphics g(buffer.dc);g.ScaleTransform((float)a->deviceZoom,(float)a->deviceZoom);Painter p(g,a->fonts);a->paintDevice(p);return 0;}
        if(message==WM_DESTROY){for(auto font:a->deviceFonts)DeleteObject(font);a->deviceFonts.clear();a->deviceWidgets.clear();a->deviceZoom=1;a->deviceWindow=nullptr;return 0;}return DefWindowProcW(h,message,w,l);
    }
    void devices(bool visible=true){if(deviceWindow){ShowWindow(deviceWindow,SW_SHOW);SetForegroundWindow(deviceWindow);return;}static bool registered=false;if(!registered){WNDCLASSW c{};c.hInstance=GetModuleHandleW(nullptr);c.lpfnWndProc=deviceProc;c.lpszClassName=L"Pluto.Devices";c.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&c);registered=true;}
        deviceWindow=CreateWindowExW(WS_EX_TOOLWINDOW,L"Pluto.Devices",L"Pluto / USB · MIDI · Audio",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,180,30,600,775,window,nullptr,GetModuleHandleW(nullptr),this);
        deviceWidgets.clear();auto control=[&](const wchar_t*cls,const wchar_t*name,DWORD style,int id,int x,int y,int w,int h){deviceWidgets.push_back({id,(float)x,(float)y,(float)w,(float)h});HWND c=CreateWindowExW(0,cls,name,WS_CHILD|WS_VISIBLE|style,x,y,w,h,deviceWindow,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);SendMessageW(c,WM_SETFONT,(WPARAM)ui::nativeFont(),TRUE);};
        control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,101,26,100,535,240);control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,108,26,172,535,240);control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,102,26,244,535,240);control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,103,26,316,535,240);
        for(int i=0;i<4;i++){auto&c=asioColumns()[i];control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,110+i,(int)c.x,393,(int)c.w,240);}
#ifdef __APPLE__
        const auto driverSettings=L"Audio MIDI Setup";
#else
        const auto driverSettings=L"Панель ASIO-драйвера";
#endif
        control(L"BUTTON",L"Автоматически восстанавливать MIDI-подключение",BS_AUTOCHECKBOX|WS_TABSTOP,107,26,438,535,25);control(L"BUTTON",driverSettings,BS_PUSHBUTTON,109,26,477,190,30);
        control(L"BUTTON",L"Aggregate Device…",BS_PUSHBUTTON|WS_TABSTOP,114,234,477,327,30);
        control(L"BUTTON",L"Обновить",BS_PUSHBUTTON,105,26,684,121,32);control(L"BUTTON",L"Controllers…",BS_PUSHBUTTON,115,153,684,124,32);control(L"BUTTON",L"Подключить",BS_DEFPUSHBUTTON,104,283,684,139,32);control(L"BUTTON",L"Закрыть",BS_PUSHBUTTON,106,438,684,123,32);
        layoutDeviceControls();refreshDeviceControls();SetTimer(deviceWindow,1,250,nullptr);BOOL dark=TRUE;DwmSetWindowAttribute(deviceWindow,20,&dark,sizeof dark);ui::styleNativePanel(deviceWindow);if(visible)ShowWindow(deviceWindow,SW_SHOW);
    }
    __attribute__((noinline)) void timer(){tickLabWave();finishProjectLoad();productionTick();finishTempoWarpCaches();if(recallGeneration!=importGeneration){recallGeneration=importGeneration;midiRecall.clear();engine.recall.enabled=false;recallTrack=-1;deskWorking=project.abWorking;deskA=deskB=deskCompared=-1;}finishWarpBuild();controllerFeedback();refreshLoading();finishStems();refreshToolHint();finishExport();if(exportBusy){framePacer.setContinuous(false);InvalidateRect(window,nullptr,FALSE);return;}drainCatalog();finishSampleWork();finishAudioImport();pluginDragScroll();playlistSelectionScroll();if(editGesture&&drag.extra==21)pianoGesture(gestureX,gestureY);if(pendingPublish&&GetTickCount64()-lastPlanPublish>=(editGesture?40:16)){lastPlanPublish=GetTickCount64();publish();}if(audioRecording){int pair=engine.recordPair.load();if(takeMode==1&&!engine.playing&&engine.state==1&&engine.beat.load()>=recordLast-.01){finishAudioRecording();}else if(sourceCapture(pair).state<0||engine.state<0||!engine.playing){finishAudioRecording();notify(L"Запись остановлена; дубль сохранён. Проверь аудиоустройство.");}else if(engine.beat>=viewStart+visibleBars*4)viewStart=std::floor(engine.beat.load()/4)*4;}int captureState=audioRecording?recordingCapture().state.load():engine.capture.state.load();if(captureState<0&&captureState!=lastCaptureState){if(audioRecording)finishAudioRecording();else notify(L"Аудиовход недоступен. Проверь устройство в USB / MIDI.");}lastCaptureState=captureState;int state=engine.state.load();bool active=cinemaAnimating()||hoverAnimating()||(animationLevel>0&&introEnabled&&!introDismissed&&introTime&&GetTickCount64()-introTime<3900)||engine.playing.load()||recording||engine.masterPeak>.0005f||engine.capture.peak>.0005f||state!=lastAudioState;if(state==-6&&lastAudioState!=state)notify(L"ASIO: "+engine.audioError);lastAudioState=state;
        pollChannelEq();commitPluginEdits();bool rateChanged=state==1&&preparedRate!=engine.rate.load(),reconfigure=rateChanged;std::vector<std::shared_ptr<Plugin>>restartPlugins;for(int t:channelIds()){for(auto&plug:plugins[t]){pollAra(plug,t);bindAssistant(plug,t);if(plug->needsRestart()){reconfigure=true;restartPlugins.push_back(plug);}}auto&track=channel(t);if(engine.playing&&track.automationEnabled&&track.automationTarget==2&&track.automationSlot>=0&&track.automationSlot<(int)plugins[t].size())plugins[t][track.automationSlot]->displayParameter(track.automationParam,automationAt(track.automation,engine.beat));}
        active|=collectPluginEdits();if(reconfigure){bool wasPlaying=engine.playing;if(audioRecording)finishAudioRecording();engine.stop();preparedRate=engine.rate.load();for(auto&chain:plugins)for(auto&plug:chain)if((rateChanged||std::find(restartPlugins.begin(),restartPlugins.end(),plug)!=restartPlugins.end())&&!plug->prepare(preparedRate))notify(L"Plugin temporarily disabled: incompatible configuration");publish();if(engine.hostWindow){engine.start(desiredAudio);restartInput();}engine.playing=wasPlaying;}
        framePacer.setBackground(GetActiveWindow()&&GetActiveWindow()!=window);framePacer.setContinuous(active&&IsWindowVisible(window)&&!IsIconic(window));if(active||GetTickCount64()-lastDspUiRefresh>=250){lastDspUiRefresh=GetTickCount64();InvalidateRect(window,nullptr,FALSE);}}
    void deviceTimer(){if(reconnect){std::wstring topology;for(auto&p:midiInputs())topology+=L"I:"+p.name+L"#"+p.uid+L"\n";for(auto&p:midiOutputs())topology+=L"O:"+p.name+L"#"+p.uid+L"\n";
            if(topology!=midiTopology&&(!desiredInput.empty()||!desiredOutput.empty()))connectMidi();else midiTopology=topology;}
        if(engine.asioConfigurationChanged.exchange(false)){saveSettings();refreshDeviceControls();}if(engine.state==-4)engine.start(desiredAudio);
        if(!exportBusy&&engine.aggregateEnabled&&engine.state==1)for(int i=0;i<3;i++)if(!engine.aggregateOutputIds[i].empty()&&engine.aggregateOutput[i].state<0)engine.aggregateOutput[i].start(engine.aggregateOutputIds[i],(int)engine.rate.load());
        if(!audioRecording&&engine.capture.state==-4)restartInput();
        if(modified&&GetTickCount64()-lastAutosave>autosaveInterval){lastAutosave=GetTickCount64();try{saveProject(project,recoveryPath);}catch(...){notify(d(L"Auto-save failed. Check free disk space.",L"Не удалось сохранить автокопию. Проверь место на диске."));}}
    }
    #include "themes.inc"
    #include "theme_editor.inc"
    #include "aggregate_ui.inc"
    #include "project_folders.inc"
    #include "automation_editor.inc"
    #include "plugin_reorder.inc"
    #include "assistant_app.inc"
    #include "plugin_picker.inc"
    #include "panes.inc"
    #include "navigation.inc"
    #include "workflow_tools.inc"
    #include "workflow.inc"
    #include "drag_drop.inc"
    #include "workstation.inc"
    #include "quick_find.inc"
    #include "orbit_workspace.inc"
    #include "browser.inc"
    #include "workstation_actions.inc"
    #include "piano.inc"
    #include "music_generator_ui.inc"
    #include "night_desk.inc"
    #include "sample_lab.inc"
    #include "playlist_waveform_ui.inc"
    #include "playlist_clip_ui.inc"
    uint64_t selectionGeneration=0;
    #include "playlist_surface.inc"
    #include "arrangement.inc"
    #include "export_dialog.inc"
#ifndef __APPLE__
    #include "../tests/import608.inc"
    #include "../tests/panels608.inc"
    #include "../tests/composer608.inc"
    #include "../tests/piano061.inc"
    #include "../tests/mixer061.inc"
    #include "../tests/browser061.inc"
    #include "../tests/sequence061.inc"
    #include "../tests/automation061.inc"
    #include "../tests/lab061.inc"
#endif
    static LRESULT CALLBACK windowProc(HWND h,UINT message,WPARAM w,LPARAM l){auto*a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);if(message==WM_NCCREATE){a=(App*)((CREATESTRUCTW*)l)->lpCreateParams;a->window=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}if(!a)return DefWindowProcW(h,message,w,l);
        switch(message){case WM_ERASEBKGND:return 1;
            case WM_PAINT:{
#ifndef __APPLE__
                if(!a->framePacer.allowPaint()){ValidateRect(h,nullptr);a->framePacer.acknowledge();return 0;}
                PAINTSTRUCT ps{};
                HDC dc=BeginPaint(h,&ps);
                a->paint(dc);
                EndPaint(h,&ps);
#else
                // SWELL passes the active AppKit drawing context with WM_PAINT.
                HDC dc=reinterpret_cast<HDC>(w);
                if(dc&&SWELL_GetCtxGC(dc))a->paint(dc);
#endif
                a->framePacer.paintComplete();
                return 0;
            }
            case FramePulseMessage:{if(IsWindowVisible(h)&&!IsIconic(h))InvalidateRect(h,nullptr,FALSE);else a->framePacer.acknowledge();return 0;}
            case WM_DROPFILES:{HDROP drop=(HDROP)w;POINT point{};DragQueryPoint(drop,&point);wchar_t path[32768]{};if(DragQueryFileW(drop,0,path,32768))a->dropFile(path,(point.x+a->canvasScrollX)/a->scale,(point.y+a->canvasScrollY)/a->scale-a->workspaceTop());DragFinish(drop);return 0;}case WM_HSCROLL:a->scrollCanvas(false,LOWORD(w));return 0;case WM_VSCROLL:a->scrollCanvas(true,LOWORD(w));return 0;case WM_SIZE:InvalidateRect(h,nullptr,FALSE);return 0;case WM_GETMINMAXINFO:{auto*m=(MINMAXINFO*)l;m->ptMinTrackSize={980,640};return 0;}
            case WM_LBUTTONDOWN:a->mouseDown((GET_X_LPARAM(l)+a->canvasScrollX)/a->scale,(GET_Y_LPARAM(l)+a->canvasScrollY)/a->scale-a->workspaceTop());return 0;
            case WM_LBUTTONDBLCLK:a->mouseDown((GET_X_LPARAM(l)+a->canvasScrollX)/a->scale,(GET_Y_LPARAM(l)+a->canvasScrollY)/a->scale-a->workspaceTop(),false,true);return 0;
            case WM_RBUTTONDOWN:a->mouseDown((GET_X_LPARAM(l)+a->canvasScrollX)/a->scale,(GET_Y_LPARAM(l)+a->canvasScrollY)/a->scale-a->workspaceTop(),true);return 0;
            case WM_MOUSEMOVE:a->mouseMove((GET_X_LPARAM(l)+a->canvasScrollX)/a->scale,(GET_Y_LPARAM(l)+a->canvasScrollY)/a->scale-a->workspaceTop());return 0;case WM_LBUTTONUP:case WM_RBUTTONUP:a->mouseUp();return 0;
            case WM_MOUSEWHEEL:{POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&point);a->wheel((point.x+a->canvasScrollX)/a->scale,(point.y+a->canvasScrollY)/a->scale-a->workspaceTop(),GET_WHEEL_DELTA_WPARAM(w));return 0;}
            #ifndef __APPLE__
            case WM_CHAR:if(a->quickOpen){a->quickType((wchar_t)w);return 0;}break;
            #endif
            case WM_SYSKEYDOWN:if(w==VK_F10||((l&(1<<29))&&((w>='A'&&w<='Z')||w==VK_DELETE||w==VK_RETURN||w==VK_F8||w==VK_LEFT||w==VK_RIGHT||w==VK_UP||w==VK_DOWN))){if(!(l&(1<<30)))a->key((UINT)w,true);return 0;}break;case WM_KEYDOWN:if(!(l&(1<<30))||(w>=VK_LEFT&&w<=VK_DOWN))a->key((UINT)w,true);return 0;case WM_KEYUP:a->key((UINT)w,false);return 0;
            case WM_CAPTURECHANGED:a->buttonPointerDown=false;InvalidateRect(h,nullptr,FALSE);if(a->editGesture)a->mouseUp();return 0;case WM_MOUSELEAVE:a->buttonPointerDown=false;a->hoverMouseInside=false;a->hoverTool=-1;a->hoverVisible=false;InvalidateRect(h,nullptr,FALSE);return 0;case WM_KILLFOCUS:a->buttonPointerDown=false;a->hoverMouseInside=false;a->hoverTool=-1;a->hoverVisible=false;for(int i=0;i<256;i++)if(a->keyPitch[i]>=0)a->key(i,false);return 0;
            #ifdef __APPLE__
            case mac::MenuCommandMessage:if(!a->editGesture){if(a->quickOpen)a->closeQuickFind();else a->runCommand(int(w));}return 0;
            #endif
            case WM_APP+36:a->finishProjectLoad();return 0;case WM_TIMER:if(w==1)a->timer();else a->deviceTimer();return 0;case WM_APP+34:a->finishForeignProject();return 0;case WM_APP+32:a->receiveController();return 0;case WM_APP+19:a->showStemError();return 0;case WM_APP+7:a->receiveMidi();return 0;case WM_APP+8:a->drainCatalog();return 0;case WM_APP+9:if(!a->exportBusy)a->finishAudioImport();return 0;
            case WM_DEVICECHANGE:a->deviceTimer();if(a->deviceWindow)a->refreshDeviceControls();return 0;
            case WM_CLOSE:if(a->ensureSaved())DestroyWindow(h);return 0;case WM_DESTROY:a->framePacer.stop();a->engine.stop();PostQuitMessage(0);return 0;
        }return DefWindowProcW(h,message,w,l);
    }
    int run(HINSTANCE instance,const fs::path&initial={}){if(paths.installed){installedMutex=CreateMutexW(nullptr,FALSE,L"Local\\Pluto.Alpha.Installed");if(!installedMutex)throw std::runtime_error("Cannot create installed application mutex");if(GetLastError()==ERROR_ALREADY_EXISTS){MessageBoxW(nullptr,L"Pluto уже запущена. Переключитесь в открытое окно программы.",L"Pluto",MB_OK);return 0;}}paths.prepare();GdiplusStartupInput input;GdiplusStartup(&gdipToken,&input,nullptr);loadDracula();paintResources.planet=draculaPortrait.get();loadSettings();applyTheme();if(!soundRootsConfigured)soundRoots.push_back(root/L"User Sounds");fs::create_directories(root/L"User Sounds");fs::create_directories(root/L"User Plugins");if(!pluginRootsConfigured)pluginRoots.push_back(root/L"User Plugins");settingsStore.initialize(settingsJson());loadCachedPluginCatalog();
        WNDCLASSEXW cls{sizeof cls};cls.style=CS_DBLCLKS;cls.lpfnWndProc=windowProc;cls.hInstance=instance;cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.lpszClassName=L"Pluto.Main";cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));cls.hIconSm=cls.hIcon;RegisterClassExW(&cls);
        window=CreateWindowExW(WS_EX_ACCEPTFILES,cls.lpszClassName,L"Pluto — Untitled / Alpha 0.6.0 · 612",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1480,900,nullptr,nullptr,instance,this);
        if(!window)throw std::runtime_error("Cannot create the Pluto window");
        BOOL dark=TRUE;DwmSetWindowAttribute(window,20,&dark,sizeof dark);COLORREF caption=RGB(22,21,29);DwmSetWindowAttribute(window,35,&caption,sizeof caption);scale=GetDpiForWindow(window)/96.f;
        engine.hostWindow=window;startupLoading=true;introTime=GetTickCount64();
#ifdef __APPLE__
        ui::styleNativePanel(window);
        installMacMenus();
        pluto::mac::showMainWindow(window);
#else
        ShowWindow(window,SW_SHOWMAXIMIZED);UpdateWindow(window);
#endif
        {LoadingOperation startup(*this,L"Starting Pluto");if(!initial.empty()){publish();beginProjectLoad(initial);}else publish();connectMidi();updateProjectTitle();refreshBrowser();startupLoading=false;if(GetTickCount64()-introTime>2200)introTime=GetTickCount64()-2200;}framePacer.start(window,frameLimit);SetTimer(window,1,33,nullptr);SetTimer(window,2,2000,nullptr);
#ifdef __APPLE__
        InvalidateRect(window,nullptr,FALSE);
#else
        ShowWindow(window,SW_SHOWMAXIMIZED);UpdateWindow(window);
#endif
        MSG message;while(GetMessageW(&message,nullptr,0,0)>0){if(pluginPickerWindow&&IsWindowVisible(pluginPickerWindow)&&(message.hwnd==pluginPickerWindow||IsChild(pluginPickerWindow,message.hwnd))){if(pickerKey(message))continue;if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE){SendMessageW(pluginPickerWindow,WM_CLOSE,0,0);continue;}if(message.message==WM_KEYDOWN&&message.wParam==VK_RETURN){pickerLoadPlugin();continue;}if(IsDialogMessageW(pluginPickerWindow,&message))continue;}if(message.message==WM_KEYDOWN&&message.wParam==VK_F12){closeAllPanes();continue;}if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE&&((deviceWindow&&(message.hwnd==deviceWindow||IsChild(deviceWindow,message.hwnd)))||(aggregateWindow&&(message.hwnd==aggregateWindow||IsChild(aggregateWindow,message.hwnd))))){SendMessageW(deviceWindow&&(message.hwnd==deviceWindow||IsChild(deviceWindow,message.hwnd))?deviceWindow:aggregateWindow,WM_CLOSE,0,0);continue;}if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE){HWND extra=nullptr;for(HWND candidate:{stemWindow,poolWindow})if(candidate&&(message.hwnd==candidate||IsChild(candidate,message.hwnd)))extra=candidate;if(extra){SendMessageW(extra,WM_CLOSE,0,0);continue;}}if(themeWindow&&IsWindowVisible(themeWindow)&&(message.hwnd==themeWindow||IsChild(themeWindow,message.hwnd))){if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE){closeThemeEditor(false);continue;}if(IsDialogMessageW(themeWindow,&message))continue;}if(poolWindow&&IsWindowVisible(poolWindow)&&(message.hwnd==poolWindow||IsChild(poolWindow,message.hwnd))){if(poolKey(message))continue;if(IsDialogMessageW(poolWindow,&message))continue;}if(stemWindow&&message.hwnd==stemWindow&&message.message==WM_KEYDOWN){TranslateMessage(&message);DispatchMessageW(&message);continue;}if(stemWindow&&IsWindowVisible(stemWindow)&&(message.hwnd==stemWindow||IsChild(stemWindow,message.hwnd))&&IsDialogMessageW(stemWindow,&message))continue;if(deviceWindow&&IsDialogMessageW(deviceWindow,&message))continue;if(controllerWindow&&IsWindowVisible(controllerWindow)&&(message.hwnd==controllerWindow||IsChild(controllerWindow,message.hwnd))&&IsDialogMessageW(controllerWindow,&message))continue;if(aggregateWindow&&IsDialogMessageW(aggregateWindow,&message))continue;TranslateMessage(&message);DispatchMessageW(&message);}return(int)message.wParam;
    }
};

#ifndef __APPLE__
__attribute__((noinline,optnone)) int workstationUiCheck(HINSTANCE instance,int argc,wchar_t**argv){
#include "../tests/ui_performance_check.inc"
#include "../tests/viewport057_ui_check.inc"
#include "../tests/visual058_ui_check.inc"
#include "../tests/pluto060_ui_check.inc"
#include "../tests/workstation050_ui_check.inc"
    return -1;
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    ui::loadInterfaceFonts();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    try{
        if(argc==3&&std::wstring(argv[1])==L"--pluto-worker"){SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);return runBridge(argv[2]);}
        int workstationResult=workstationUiCheck(instance,argc,argv);if(workstationResult>=0)return workstationResult;
#include "../tests/playlist_waveform_ui_check.inc"
#ifdef PLUTO_LEGACY_UI_CHECKS
#include "../tests/button_style_ui_check.inc"
#include "../tests/stem_ui_check.inc"
#include "../tests/sequencer_ui_check.inc"
#include "../tests/music_generator_ui_check.inc"
        #include "../tests/playlist_clip_ui_check.inc"
        #include "../tests/loading_footer_check.inc"
        #include "../tests/frame_settings_check.inc"
        #include "../tests/ara_ui_check.inc"
        #include "../tests/piano_precision_check.inc"
        #include "../tests/compact_workspace_check.inc"
        #include "../tests/editor_resize_check.inc"
        #include "../tests/oracle_native_ui_check.inc"
#include "../tests/night_desk_ui_check.inc"
#include "../tests/window_close_check.inc"
#include "../tests/workspace_ui_check.inc"
#include "../tests/controller_ui_check.inc"
#include "../tests/hover_ui_check.inc"
#include "../tests/arranger_update_check.inc"
#endif
#include "installation_check.inc"
#include "../tests/project_import_smoke.inc"
#include "aggregate_smoke.inc"
#include "project_render.inc"
#include "dsp_smoke.inc"
if(argc>2&&std::wstring(argv[1])==L"--instrument-smoke"){SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);auto plugin=std::make_shared<Plugin>();std::string error;bool loaded=plugin->load(argv[2],48000,error);Json report={{"loaded",loaded},{"error",error},{"instrument",plugin->instrument()},{"name",plugin->info.name}};bool passed=false;if(loaded&&plugin->instrument()){Project p;p.tracks.resize(1);p.bpm=120;p.bars=2;p.loop=false;p.tracks[0].notes={{0,.5,60,.8f},{1,.5,64,.8f},{2,.5,67,.8f}};p.tracks[0].clips={{0,4}};PluginRack rack;rack[0].push_back(plugin);auto plan=compile(p,rack);auto renderer=std::make_unique<Renderer>();std::array<float,1024>buffer{};double energy=0;bool finite=true;for(int b=0;b<160;b++){renderer->render(*plan,buffer.data(),512,true);for(float v:buffer){finite&=std::isfinite(v);energy+=v*v;}}auto state=plugin->state();auto clone=std::make_shared<Plugin>();std::string cloneError;bool cloneLoaded=clone->load(argv[2],48000,cloneError);if(cloneLoaded)clone->restore(state);report["note_audio_energy"]=energy;report["finite_output"]=finite;report["state_clone_loaded"]=cloneLoaded;report["state_saved"]=state.is_object();passed=finite&&energy>1e-6&&cloneLoaded;}report["passed"]=passed;std::ofstream(L"work/test-results/instrument.json")<<report.dump(2);plugin.reset();LocalFree(argv);CoUninitialize();return passed?0:1;}
        #include "../tests/project_audio_check.inc"
        if(argc>2&&std::wstring(argv[1])==L"--validate-project"){auto project=loadProject(argv[2]);auto plan=compile(project);Json report={{"passed",true},{"name",project.name},{"tracks",project.tracks.size()},{"events",plan->events.size()},{"loop_start",plan->loopStart},{"loop_end",plan->loopEnd}};std::ofstream(L"work/test-results/project-validation.json")<<report.dump(2);LocalFree(argv);CoUninitialize();return 0;}
        if(argc>3&&std::wstring(argv[1])==L"--catalog"){SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);Json result;int status=0;try{result=describePlugin(argv[2]);}catch(const std::exception&e){result={{"ok",false},{"path",utf8(argv[2])},{"error",e.what()}};status=1;}std::ofstream(fs::path(argv[3]))<<result.dump(2);LocalFree(argv);CoUninitialize();return status;}
        if(argc>1&&(std::wstring(argv[1])==L"--transport-smoke"||std::wstring(argv[1])==L"--asio-transport-smoke")){bool asio=std::wstring(argv[1])==L"--asio-transport-smoke";auto e=std::make_unique<Engine>();e->asioInput=-1;e->publish(compile(demoProject()));std::wstring device;if(asio){auto ports=asioPorts();auto driver=std::find_if(ports.begin(),ports.end(),[](auto&p){return p.id==L"{188135E1-7171-3434-854F-01A3C71F3DF9}";});if(driver==ports.end())throw std::runtime_error("ASIO smoke requires the installed System Audio ASIO driver");device=L"asio:"+driver->id;}e->start(device);for(int i=0;i<200&&e->state==0;i++)Sleep(20);if(e->state!=1)throw std::runtime_error("Transport test audio device unavailable");e->metronome=true;e->countInRemaining=4;e->countInRequest=4;Sleep(500);double prerollPosition=e->beat.load(),remaining=e->countInRemaining.load();Sleep(2000);double started=e->beat.load();e->seek=12.75;Sleep(100);double forward=e->beat.load();e->playing=false;e->seek=3.25;Sleep(100);double backward=e->beat.load();bool passed=prerollPosition<.001&&remaining>2&&remaining<4&&started>.1&&forward>=12.75&&forward<13.1&&std::abs(backward-3.25)<.001;Json report={{"passed",passed},{"backend",asio?"ASIO":"WASAPI"},{"count_in_position",prerollPosition},{"count_in_remaining",remaining},{"after_count_in_beat",started},{"forward_seek_beat",forward},{"backward_seek_beat",backward},{"audio_state",e->state.load()}};e->stop();std::ofstream(asio?L"work/test-results/asio-transport.json":L"work/test-results/transport.json")<<report.dump(2);LocalFree(argv);CoUninitialize();return passed?0:1;}
        if(argc>1&&std::wstring(argv[1])==L"--asio-smoke"){auto e=std::make_unique<Engine>();auto ports=asioPorts();auto selected=std::find_if(ports.begin(),ports.end(),[](auto&p){return p.id==L"{188135E1-7171-3434-854F-01A3C71F3DF9}";});if(selected==ports.end())throw std::runtime_error("Test requires the installed System Audio ASIO driver");e->asioInput=-1;e->publish(compile(demoProject()));e->start(L"asio:"+selected->id);for(int i=0;i<200&&e->state==0;i++)Sleep(20);e->playing=true;Sleep(2000);Json report={{"state",e->state.load()},{"driver",utf8(selected->name)},{"rate",e->rate.load()},{"latency_ms",e->latencyMs.load()},{"peak",e->masterPeak.load()},{"dsp_load_percent",e->cpu.load()},{"error",utf8(e->audioError)}};e->stop();fs::create_directories(L"work/test-results");std::ofstream(L"work/test-results/asio.json")<<report.dump(2);LocalFree(argv);CoUninitialize();return report["state"]==1?0:1;}
        if(argc>1&&std::wstring(argv[1])==L"--audio-smoke"){auto e=std::make_unique<Engine>();e->publish(compile(demoProject()));e->start();for(int i=0;i<100&&e->state==0;i++)Sleep(20);e->playing=true;Sleep(2000);
            Json report={{"state",e->state.load()},{"rate",e->rate.load()},{"buffer_ms",e->latencyMs.load()},{"dsp_load_percent",e->cpu.load()},{"peak",e->masterPeak.load()},{"deadline_overruns",e->underruns.load()}};e->stop();fs::create_directories(L"work/test-results");std::ofstream(L"work/test-results/audio.json")<<report.dump(2);LocalFree(argv);CoUninitialize();return report["state"]==1?0:1;}
        if(argc>2&&std::wstring(argv[1])==L"--render-demo"){auto project=demoProject();auto plan=compile(project);fs::path path=argv[2];fs::create_directories(path.parent_path());exportWav(*plan,path);auto projectFile=path;projectFile.replace_extension(L".pluto");saveProject(project,projectFile);LocalFree(argv);CoUninitialize();return 0;}
        if(argc>2&&std::wstring(argv[1])==L"--probe"){auto plugin=std::make_shared<Plugin>();std::string error;bool ok=plugin->load(argv[2],48000,error);Json report={{"loaded",ok},{"error",error},{"name",plugin->info.name},{"instrument",plugin->instrument()},{"latency_samples",plugin->latency()},{"audio_buses",plugin->audioBusLayout()}};
            if(ok){std::array<float,512>left{},right{};for(int i=0;i<512;i++)left[i]=right[i]=(float)sin(i*.1)*.1f;plugin->process(left.data(),right.data(),512,nullptr,0,0,120,true);bool finite=true;for(float v:left)finite&=std::isfinite(v);report["finite_output"]=finite;Json state=plugin->state();report["state_saved"]=state.is_object();plugin->restore(state);auto parameters=plugin->parameters();report["automatable_parameters"]=parameters.size();
                if(!parameters.empty()){std::vector<pluto::Point>line{{0,.25f},{1,.75f}};plugin->process(left.data(),right.data(),512,nullptr,0,0,120,true,&line,parameters[0].id);bool valid=true;for(float v:left)valid&=std::isfinite(v);report["automation_finite_output"]=valid;report["first_parameter"]=parameters[0].name;}
                report["prepare_44100"]=plugin->prepare(44100);report["prepare_48000"]=plugin->prepare(48000);report["audio_buses_after_restore"]=plugin->audioBusLayout();}
            fs::create_directories(L"work/test-results");std::ofstream(L"work/test-results/plugin-probe.json")<<report.dump(2);plugin.reset();LocalFree(argv);CoUninitialize();return ok?0:1;}
        fs::path initial;auto app=std::make_unique<App>();if(argc>2&&std::wstring(argv[1])==L"--ui-qa"){auto folder=fs::absolute(argv[2]);app->root=folder;app->stateRoot=folder/L"projects";app->paths.data=folder;app->paths.state=app->stateRoot;app->paths.installed=false;app->recoveryPath=app->stateRoot/L"recovery-qa.pluto";if(argc>3)initial=fs::absolute(argv[3]);}else if(argc>1&&projectExtension(fs::path(argv[1]).extension().wstring()))initial=fs::absolute(argv[1]);LocalFree(argv);int result=app->run(instance,initial);app.reset();CoUninitialize();return result;
    }catch(const std::exception&e){MessageBoxW(nullptr,pluto::wide(e.what()).c_str(),L"Pluto",MB_OK|MB_ICONERROR);CoUninitialize();return 1;}
}

#else
} // namespace
#include "macos/app_main.inc"
#endif
