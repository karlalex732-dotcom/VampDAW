    // Each bit denotes one of the playlist's 24 pitch rows. Range OR over a
    // cycle answers even multi-thousand-repeat screen columns in bounded time.
    struct PlaylistNoteSummary {
        static constexpr int bins=1024;
        size_t count=0;
        double length=0,tail=0;
        std::vector<uint32_t> cycle,carry;
        int bin(double b,bool end)const{
            double x=clamp(b/length,0,1)*bins;
            return bins+int(end?std::ceil(x):std::floor(x));
        }
        void index(const std::vector<Note>&notes){
            if(!cycle.empty())return;
            cycle.resize(2*bins);carry.resize(2*bins);
            auto insert=[&](auto&tree,double a,double b,uint32_t mask){
                for(int l=bin(a,false),h=bin(b,true);l<h;l/=2,h/=2){
                    if(l&1)tree[l++]|=mask;
                    if(h&1)tree[--h]|=mask;
                }
            };
            for(const auto&n:notes)if(!n.muted){
                uint32_t mask=1u<<(unsigned(n.pitch)%24);
                double end=n.beat+n.length;
                insert(cycle,n.beat,end,mask);
                if(end>length)insert(carry,0,end-length,mask);
            }
            for(auto*tree:{&cycle,&carry}){
                for(int i=2;i<2*bins;i++)(*tree)[i]|=(*tree)[i/2];
                for(int i=2*bins-1;i>1;i--)(*tree)[i/2]|=(*tree)[i];
            }
        }
        uint32_t column(double from,double to)const{
            uint32_t result=0;
            auto gather=[&](double a,double b,bool repeated){
                auto read=[&](int i){result|=cycle[i];if(repeated)result|=carry[i];};
                for(int l=bin(a,false),h=bin(b,true);l<h;l/=2,h/=2){
                    if(l&1)read(l++);
                    if(h&1)read(--h);
                }
            };
            double phase=std::fmod(from,length),end=phase+(to-from);
            gather(phase,end,from>=length);
            if(end>length)gather(0,end-length,true);
            return result;
        }
    };
    std::map<const Note*,PlaylistNoteSummary> playlistNoteSummaries;
    uint64_t playlistNoteRevision=0,playlistNoteGeneration=0,playlistNotePool=0;
    PlaylistNoteSummary&playlistNoteSummary(const std::vector<Note>&notes,double length){
        if(playlistNoteGeneration!=importGeneration||playlistNoteRevision!=projectRevision||
           playlistNotePool!=poolRevision||playlistNoteSummaries.size()>=512){
            playlistNoteSummaries.clear();playlistNoteGeneration=importGeneration;
            playlistNoteRevision=projectRevision;playlistNotePool=poolRevision;
        }
        auto&summary=playlistNoteSummaries[notes.data()];
        if(summary.length!=length||summary.count!=notes.size()){
            summary=PlaylistNoteSummary{};summary.length=summary.tail=length;summary.count=notes.size();
            for(const auto&n:notes)if(!n.muted)summary.tail=std::max(summary.tail,n.beat+n.length);
        }
        return summary;
    }
    void paintDensePlaylistNotes(Painter&p,PlaylistNoteSummary&summary,const std::vector<Note>&notes,
                                 const Clip&c,Rect r,double first,float unit,Color color){
        double a=std::max(viewStart,c.beat),b=std::min(viewStart+visibleBars*4,c.beat+c.length);
        if(b<=a)return;
        summary.index(notes);
        int columns=std::max(1,int(std::ceil((b-a)*unit)));
        float left=arrangement.x+float(a-viewStart)*unit;
        float right=std::min(arrangement.x+float(b-viewStart)*unit,r.x+r.w-1);
        std::array<float,24>runs{};
        uint32_t previous=0;
        auto ink=blend(color,textColor,.19f);
        for(int i=0;i<=columns;i++){
            double u=a+i/double(unit),v=std::min(b,u+1./unit);
            uint32_t mask=i<columns&&u<v?summary.column(std::max(0.,u-first),v-first):0;
            if(mask==previous)continue;
            for(int j=0;j<24;j++)if((mask^previous)&(1u<<j)){
                if(mask&(1u<<j))runs[j]=left+i;
                else{
                    float y=r.y+r.h-4-j*std::max(.25f,(r.h-17)/24);
                    if(runs[j]<right)p.line(runs[j],y,std::min(left+i,right),y,ink,std::clamp(r.h*.035f,1.f,2.4f));
                }
            }
            previous=mask;
        }
    }
