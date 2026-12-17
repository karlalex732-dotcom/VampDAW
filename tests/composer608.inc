// Include inside App. Run only on a fresh instance with an initialized GDI+
// session, common controls and a hidden parent window; no audio device is needed.
// The caller owns and destroys the parent window and the App after this check.
void checkComposer608(){
    auto require=[](bool ok,const char*message){if(!ok)throw std::runtime_error(message);};
    require(window!=nullptr&&!IsWindowVisible(window)&&poolWindow==nullptr,"Hidden parent and fresh pool required");
    struct Cleanup{
        App* app;int language;
        ~Cleanup(){if(app->poolWindow)DestroyWindow(app->poolWindow);ui::language=language;}
    } cleanup{this,ui::language};
    project=emptyProject();selected=0;project.tracks[0].name="Lead";
    project.tracks[0].notes.push_back({0,1,60,.75f});
    project.tracks[0].clips.push_back({0,4,0});
    auto clipCount=[&](){size_t n=0;for(auto&t:project.tracks)n+=t.clips.size();return n;};
    const auto originalClips=clipCount();

    buildArranger();require(arrangerCurrent()&&!arrangerPlan->clips.empty(),"Arrangement preview");
    require(arrangerSections.size()>1,"Multiple arrangement sections");
    arrangerAction({ArrangerCommand,{},11,1});require(arrangerSection==1&&arrangerCurrent(),"Select section without rebuilding");
    arrangerAction({ArrangerCommand,{},16});require(arrangerSection==0&&arrangerCurrent(),"Previous section preserves preview");
    arrangerAction({ArrangerCommand,{},16});require(arrangerSection==(int)arrangerSections.size()-1&&arrangerCurrent(),"Previous section wraps");
    arrangerAction({ArrangerCommand,{},17});require(arrangerSection==0&&arrangerCurrent(),"Next section wraps");
    arrangerAction({ArrangerCommand,{},11,1});
    int energy=arrangerSections[1].energy;
    arrangerAction({ArrangerCommand,{},12});
    require(arrangerSections[1].energy==std::max(0,energy-5)&&!arrangerPlan,"Section energy invalidates preview");
    buildArranger();require(arrangerCurrent(),"Rebuilt arrangement preview");
    ++poolRevision;require(!arrangerCurrent(),"Changed project makes arrangement preview stale");
    arrangerAction({ArrangerCommand,{},1});
    require(arrangerCurrent()&&clipCount()==originalClips,"Apply first refreshes stale preview without changing song");
    arrangerOptions.roles.assign(project.tracks.size(),ArrangeRole::Ignore);++poolRevision;
    arrangerAction({ArrangerCommand,{},1});
    require(!arrangerPlan&&!arrangerMessage.empty()&&arrangerMessage!=L"Preview updated · review it and press Apply"&&clipCount()==originalClips,"Failed preview retains error and does not apply");

    openGenerator(1);require(generatorCandidate.has_value(),"Harmony generator candidate");
    auto seed=harmonyOptions.seed;auto bars=harmonyOptions.bars;
    generatorAction(5);require(harmonyOptions.seed==seed+1&&harmonyOptions.bars==bars&&generatorCandidate.has_value(),"Reroll preserves settings");
    auto undoCount=undoStack.size();++importGeneration;applyGenerator();
    require(generatorOpen&&!generatorCandidate&&!generatorError.empty()&&undoStack.size()==undoCount&&clipCount()==originalClips,"Changed generation blocks generator apply");
    closeGenerator();

    openProjectPool(false);require(poolWindow&&!IsWindowVisible(poolWindow),"Hidden project pool");
    auto list=GetDlgItem(poolWindow,803);require(list&&!poolItems.empty(),"Project pool patterns");
    ListView_SetItemState(list,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    require(poolSelected()==0,"Select pool item");auto key=poolItemKey(poolItems[0]);
    refreshPool();require(poolSelected()>=0&&poolItemKey(poolItems[poolSelected()])==key,"Pool refresh preserves selection");
    auto items=poolSelection();++poolRevision;poolPlace(items,0,8);
    require(clipCount()==originalClips&&poolShownRevision==poolRevision,"Stale pool placement refreshes only");
    ++importGeneration;refreshPool();require(poolSelected()<0,"New generation clears pool selection");
    ListView_SetItemState(list,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    items=poolSelection();require(items.size()==1&&!items[0].audio,"Selected MIDI pattern");
    auto candidate=project;
    auto placed=placePoolItems(candidate,items,0,8,false);
    require(placed.size()==1&&candidate.tracks[0].clips.size()==project.tracks[0].clips.size()+1&&clipCount()==originalClips,"Pool placement prepares a clip without changing the source");
}
