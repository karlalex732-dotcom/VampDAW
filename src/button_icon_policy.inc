    ui::ButtonIcon actionIcon(Action a,int index=0)const{
        using I=ui::ButtonIcon;switch(a){
        case Play:return engine.playing?I::Pause:I::Play;case Stop:case AudioStop:return I::Square;
        case Record:case ArmAudio:return I::Circle;case AudioPlay:return I::Play;
        case BrowserPreview:return browserPlaying||!browserJob.pending.empty()?I::Square:I::Play;
        case Open:return I::FolderOpen;case Save:return I::Save;case Undo:return I::Undo2;case Redo:return I::Redo2;
        case Export:case StartExport:case AudioExport:return I::Upload;case Import:case ExchangeMidi:return I::Download;
        case AutoLastTouched:return I::MousePointer2;case Loop:return I::Repeat2;case Motion:return I::Moon;
        case AddTrackCount:return I::PlusCircle;case AddTrack:case NewPattern:case AddFx:return I::Plus;case SidechainAdd:return I::Sidechain;case ClickMenu:return I::Metronome;case MixerInput:return I::Microphone;case Route:return I::Route;case BrowserStar:return I::Star;case ChannelEq:return I::Equalizer;
        case AddSoundFolder:case AddPluginFolder:case ProjectFolderNew:case ProjectFolderGroup:return I::FolderPlus;
        case RemovePlugin:case ClearSource:case FolderRemove:case SidechainRemove:case ClearAuto:return I::Trash2;
        case ClosePane:case CloseSettings:case CloseExport:case BrowserClear:return I::X;
        case RescanCatalog:case DiscoverPluginFolders:return I::RefreshCw;
        case PlayFollow:return I::ArrowUpRight;case FitMusic:return I::MoveHorizontal;case QuickFind:case BrowserSearch:return I::Search;case BrowserToggle:return I::Library;case Plugins:return I::Plug;case Devices:return I::USB;
        case Mute:return I::VolumeX;case Solo:return I::Headphones;case MonitorAudio:return I::AudioLines;case MixerFreeze:return I::Snowflake;
        case BypassPlugin:case AutoEnable:case ChannelAutomation:return I::Power;
        case ToggleFx:return channelConst(index).fxCollapsed?I::Eye:I::EyeOff;
        case PlaylistStretch:return I::MoveHorizontal;case AutoOverlay:return I::Waypoints;case AutoQuantize:return I::ListFilter;
        case AutoTool:{const I tools[]={I::MousePointer2,I::Spline,I::PenLine,I::Eraser};return tools[std::clamp(index,0,3)];}
        case OctDown:return I::ArrowDownToLine;case OctUp:return I::ArrowUpToLine;
        case PianoScale:return I::Music2;case PianoGhost:return I::Ghost;case PianoStamp:return I::Stamp;case PianoTools:return I::Settings2;
        case PianoExpressionToggle:return I::SlidersHorizontal;case PianoZoomOut:case ZoomOut:return I::Minus;case PianoZoomIn:case ZoomIn:return I::ZoomIn;
        case OpenGenerator:return I::Sparkles;
        case Tab:{switch(index){case 0:return I::ListMusic;case 1:return I::Piano;case 2:return I::Grid3x3;case 3:return I::SlidersHorizontal;case 4:return I::AudioLines;default:return I::Waypoints;}}
        case BrowserTab:{const I items[]={I::AudioLines,I::Sparkles,I::Plug,I::ListMusic,I::WaveSaw};return items[std::clamp(index,0,4)];}
        case BrowserSub:return index?I::Equalizer:I::Piano;
        case BrowserLoad:return I::PlusCircle;case BrowserParent:return I::ArrowUpToLine;
        case AudioTools:return I::Settings2;case AudioSlice:return I::Scissors;case AudioAnalyze:return I::Search;
        case AudioPitch:return I::Music2;case AudioStretch:return I::MoveHorizontal;case AudioToPattern:return I::Grid3x3;
        case AudioSeparate:return I::Waypoints;case AudioZoomIn:return I::ZoomIn;case AudioZoomOut:return I::Minus;
        case SequencerPagePrev:case SlotPrev:case TrackPrev:return I::ChevronLeft;
        case SequencerPageNext:case SlotNext:case TrackNext:return I::ChevronRight;
        case MovePluginUp:case FolderUp:return I::ChevronUp;
        case MovePluginDown:case FolderDown:return I::ChevronDown;
        case ReplayIntro:return I::Play;case SendMenu:return I::Sidechain;
        case AutoTempo:return I::Timer;case PlaylistCustomize:return I::Settings2;
        case DeskCommand:if(deskTab==6){if(index==1190||index==1192)return I::ChevronLeft;if(index==1191||index==1193)return I::ChevronRight;
            if(index>=1100&&index<1110){switch(100*productionTool+index-1100){
                case 102:return I::RefreshCw;case 201:return I::Repeat2;case 202:return I::Scissors;
                case 301:return I::Circle;case 302:return I::Microphone;case 401:return I::Spline;case 402:return I::PenLine;
                case 601:return analysisJob.valid()?I::Timer:I::Piano;
                case 701:case 904:case 1201:return I::PlusCircle;case 702:case 905:case 1204:return I::Trash2;
                case 703:return I::Music2;case 704:return I::Magnet;case 804:return I::Stamp;case 805:return I::RefreshCw;
                case 1002:return I::Circle;case 1105:case 1203:return I::Eraser;case 1202:return I::Stamp;
                case 1301:return I::Play;case 1302:return I::Square;case 1303:return I::ListMusic;case 1304:return sceneCapture?I::Square:I::Circle;case 1808:return I::Trash2;
                case 1402:return I::Play;case 1501:return I::Piano;case 1502:return I::Equalizer;case 1503:return I::PlusCircle;
                case 1601:return I::Download;case 1602:return I::Upload;case 1702:return I::Plus;case 1703:return I::Minus;
                case 1901:return I::BoxSelect;case 1902:return I::X;default:break;}}}return I::None;
        case HeaderFold:return transportCompact?I::ChevronDown:I::ChevronUp;case PianoToolbarToggle:return pianoToolbarCollapsed?I::ChevronDown:I::ChevronUp;
        case MaximizePane:return maximizedPane==index?I::Minimize2:I::Maximize2;
        case StudioMenu:return I::AudioLines;case OpenDesk:return index==6?I::Sparkles:I::Settings2;
        case WorkflowTools:case PianoToolbarMenu:case SidechainLinkMenu:return I::Settings2;
        default:return I::None;}
    }
    bool iconOnly(Action a,const std::wstring&label=L"")const{
        switch(a){
        case PlayFollow:case FitMusic:case BrowserToggle:case Tab:case StudioMenu:case Plugins:case Devices:case BrowserTab:case BrowserSub:case BrowserLoad:case BrowserParent:
        case OpenGenerator:case OpenDesk:case Import:case ExchangeMidi:case AddSoundFolder:case AddPluginFolder:case DiscoverPluginFolders:
        case ProjectFolderGroup:case ProjectFolderNew:case FolderRemove:case FolderUp:case FolderDown:
        case AudioPlay:case AudioStop:case AudioTools:case AudioSlice:case AudioAnalyze:case AudioToPattern:case AudioSeparate:case AudioExport:
        case AudioZoomIn:case AudioZoomOut:case PianoZoomIn:case PianoZoomOut:case ZoomIn:case ZoomOut:case PlaylistCustomize:
        case SequencerPagePrev:case SequencerPageNext:case SlotPrev:case SlotNext:case TrackPrev:case TrackNext:
        case MovePluginUp:case MovePluginDown:case SendMenu:case ReplayIntro:case AutoTempo:case Record:
        case SidechainAdd:case SidechainRemove:case Play:case Stop:case ChannelEq:case DeskCommand:
        case AutoLastTouched:case Open:case Save:case Undo:case Redo:case Loop:case Motion:case AddTrack:case AddTrackCount:case NewPattern:case AddFx:
        case RemovePlugin:case ClearSource:case ClosePane:case CloseSettings:case CloseExport:case BrowserClear:
        case RescanCatalog:case Mute:case Solo:case ArmAudio:case MonitorAudio:case MixerFreeze:case BypassPlugin:
        case PlaylistStretch:case AutoOverlay:case AutoQuantize:case AutoTool:case ClearAuto:case OctDown:case OctUp:
        case PianoScale:case PianoGhost:case PianoStamp:case PianoTools:case PianoExpressionToggle:
        case HeaderFold:case PianoToolbarToggle:case MaximizePane:case WorkflowTools:case PianoToolbarMenu:
        case ClickMenu:case BrowserStar:case SidechainLinkMenu:case BrowserPreview:return true;
        case ToggleFx:return label.find_first_of(L"0123456789")==std::wstring::npos;
        default:return false;}
    }
