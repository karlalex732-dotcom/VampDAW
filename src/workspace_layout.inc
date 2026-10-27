    // Shared geometry keeps editor chrome out of the musical content area.
    static constexpr float WorkspaceTop=134,EditorHeaderInset=98;
    Rect editorWorkArea()const{
        float left=leftPanelVisible?(browserVisible?browserWidth:std::min(browserWidth,196.f)):4,right=inspectorVisible?inspectorWidth:0;
        return {maximizedPane>=0?18:left+14,WorkspaceTop,maximizedPane>=0?width-52:width-left-right-60,height-WorkspaceTop-34};
    }
    float editorHeaderRight()const{return work.x+work.w-EditorHeaderInset;}
    float mixerDockTop()const{return height-34-std::max(75.f,mixerDockHeight-15);}
    float mixerDockHeaderY()const{return mixerDockTop()-20;}
    float musicContentBottom()const{return dockHeight()>0?mixerDockHeaderY():height-34;}
    float playlistTimelineY()const{return work.y+(project.markers.empty()?88.f:109.f)+(playlistTwoRows?27:0)+(automationVisible?31:0);}
    float playlistContentBottom()const{return musicContentBottom()-22;}
