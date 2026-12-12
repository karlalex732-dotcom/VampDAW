    ui::ButtonIcon actionIcon(Action a,int index=0)const{
        using I=ui::ButtonIcon;switch(a){
        case Play:return engine.playing?I::Pause:I::Play;case Stop:case AudioStop:return I::Square;
        case Record:case ArmAudio:return I::Circle;case AudioPlay:case BrowserPreview:return I::Play;
        case Open:return I::FolderOpen;case Save:return I::Save;case Undo:return I::Undo2;case Redo:return I::Redo2;
        case Export:case StartExport:case AudioExport:return I::Upload;case Import:case ExchangeMidi:return I::Download;
        case AutoLastTouched:return I::MousePointer2;case Loop:return I::Repeat2;case Motion:return I::Moon;
        case AddTrackCount:return I::PlusCircle;case AddTrack:case NewPattern:case AddFx:return I::Plus;case SidechainAdd:return I::Sidechain;case ClickMenu:return I::Metronome;case MixerInput:return I::Microphone;case Route:case SendMenu:return I::Route;case BrowserStar:return I::Star;case ChannelEq:return I::Equalizer;
        case AddSoundFolder:case AddPluginFolder:case ProjectFolderNew:case ProjectFolderGroup:return I::FolderPlus;
        case RemovePlugin:case ClearSource:case FolderRemove:case SidechainRemove:case ClearAuto:return I::Trash2;
        case ClosePane:case CloseSettings:case CloseExport:case BrowserClear:return I::X;
        case RescanCatalog:case DiscoverPluginFolders:return I::RefreshCw;
        case BrowserSearch:return I::Search;case BrowserToggle:return I::Library;case Plugins:return I::Plug;case Devices:return I::USB;
        case Mute:return I::VolumeX;case Solo:return I::Headphones;case MonitorAudio:return I::AudioLines;case MixerFreeze:return I::Snowflake;
        case BypassPlugin:case AutoEnable:case ChannelAutomation:return I::Power;
        case ToggleFx:return channelConst(index).fxCollapsed?I::Eye:I::EyeOff;
        case PlaylistStretch:return I::MoveHorizontal;case AutoOverlay:return I::Waypoints;case AutoQuantize:return I::ListFilter;
        case AutoTool:{const I tools[]={I::MousePointer2,I::Spline,I::PenLine,I::Eraser};return tools[std::clamp(index,0,3)];}
        case OctDown:return I::ArrowDownToLine;case OctUp:return I::ArrowUpToLine;
        case PianoScale:return I::Music2;case PianoGhost:return I::Ghost;case PianoStamp:return I::Stamp;case PianoTools:case PlaylistCustomize:return I::Settings2;
        case PianoExpressionToggle:return I::SlidersHorizontal;case PianoZoomOut:case ZoomOut:return I::Minus;case PianoZoomIn:case ZoomIn:return I::ZoomIn;
        case OpenGenerator:return I::Waypoints;
        case HeaderFold:return transportCompact?I::ChevronDown:I::ChevronUp;case PianoToolbarToggle:return pianoToolbarCollapsed?I::ChevronDown:I::ChevronUp;
        case MaximizePane:return maximizedPane==index?I::Minimize2:I::Maximize2;
        case StudioMenu:return I::AudioLines;case OpenDesk:return I::Settings2;
        case WorkflowTools:case PianoToolbarMenu:case SidechainLinkMenu:return I::Settings2;
        default:return I::None;}
    }
    bool iconOnly(Action a,const std::wstring&label=L"")const{
        switch(a){
        case AutoLastTouched:case Open:case Save:case Undo:case Redo:case Loop:case Motion:case AddTrack:case AddTrackCount:case NewPattern:case AddFx:
        case RemovePlugin:case ClearSource:case ClosePane:case CloseSettings:case CloseExport:case BrowserClear:
        case RescanCatalog:case Mute:case Solo:case ArmAudio:case MonitorAudio:case MixerFreeze:case BypassPlugin:
        case PlaylistStretch:case AutoOverlay:case AutoQuantize:case AutoTool:case ClearAuto:case OctDown:case OctUp:
        case PianoScale:case PianoGhost:case PianoStamp:case PianoTools:case PianoExpressionToggle:
        case HeaderFold:case PianoToolbarToggle:case MaximizePane:case WorkflowTools:case PianoToolbarMenu:
        case ClickMenu:case BrowserStar:case SidechainLinkMenu:case AudioPlay:case AudioStop:case BrowserPreview:return true;
        case ToggleFx:return label.find(L"FX")==std::wstring::npos;
        default:return false;}
    }
