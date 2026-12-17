#pragma once
#include "model.hpp"
#include <set>
namespace pluto {
// relative() returns an empty path without an error for different Windows drives.
inline std::string projectMediaPath(const fs::path&file,const fs::path&destination){
    if(file.empty())return{};
    std::error_code ec;
    auto absolute=fs::absolute(file,ec);
    if(ec)absolute=file;
    auto relative=fs::relative(absolute,destination.parent_path(),ec);
    return ec||relative.empty()?utf8(absolute.wstring()):relative.generic_u8string();
}
inline fs::path resolveProjectMediaPath(const fs::path&file,const fs::path&source){
    if(file.empty())return {};
    if(file.is_absolute())return file.lexically_normal();
    auto path=(source.parent_path()/file).lexically_normal();
#ifdef __APPLE__
    // Older Windows projects used native separators. A literal backslash is
    // valid on macOS, so prefer the original name and keep missing references.
    auto name=file.native();
    if(name.front()!='\\' && !(name.size()>1&&name[1]==':') && name.find('\\')!=name.npos){
        std::error_code ec;
        if(!fs::exists(path,ec)&&!ec){
            std::replace(name.begin(),name.end(),'\\','/');
            auto candidate=(source.parent_path()/fs::path(name)).lexically_normal();
            if(fs::is_regular_file(candidate,ec))return candidate;
        }
    }
#endif
    return path;
}
struct MissingMedia{std::string owner;std::shared_ptr<Sample>sample;};
inline double projectSliceLimit(const std::shared_ptr<Sample>&sample){
    if(!sample)return 0;
    // The true end of offline media is unknown. Use the same time ceiling
    // as clip offsets until the user locates a playable source.
    if(sample->missing)return 86400.;
    return sample->rate>0?sample->left.size()/double(sample->rate):0;
}
inline std::vector<MissingMedia>missingProjectMedia(const Project&p){
    std::vector<MissingMedia>out;
    std::set<const Sample*>seen;
    auto add=[&](const std::shared_ptr<Sample>&s,const std::string&owner){
        if(s&&s->missing&&seen.insert(s.get()).second)out.push_back({owner,s});
    };
    auto track=[&](const Track&t){
        add(t.sample,t.name);
        for(const auto&z:t.zones)if(z.sample&&z.sample->missing)
            add(z.sample,t.name+" / MIDI "+std::to_string(z.first)+"–"+std::to_string(z.last)+
                " · Vel "+std::to_string(z.low)+"–"+std::to_string(z.high));
        for(auto&c:t.clips){
            add(c.audio,t.name+" / "+c.name);
            add(c.warpReference,t.name+" / Warp reference");
        }
    };
    for(auto&t:p.tracks)track(t);
    track(p.master);
    return out;
}
inline void relinkProjectMedia(Project&p,std::shared_ptr<Sample>old,std::shared_ptr<Sample>replacement){
    auto track=[&](Track&t){
        if(t.sample==old){
            t.sample=replacement;
            const double limit=projectSliceLimit(replacement);
            for(auto&slice:t.slices){
                // A pad past the end of a shorter WAV becomes silent. Removing
                // it would remap every subsequent pad to a different MIDI note.
                slice.start=clamp(slice.start,0,limit);
                slice.end=clamp(slice.end,slice.start,limit);
            }
        }
        for(auto&z:t.zones)if(z.sample==old)z.sample=replacement;
        for(auto&c:t.clips){
            if(c.audio==old)c.audio=replacement;
            if(c.warpReference==old)c.warpReference=replacement;
            c.warpAudio.reset();c.warpKey=0;
        }
    };
    for(auto&t:p.tracks)track(t);
    track(p.master);
    for(auto&v:p.versions)if(v.snapshot){
        v.snapshot=std::make_shared<Project>(*v.snapshot);
        relinkProjectMedia(*v.snapshot,old,replacement);
    }
    if(p.abWorking){
        p.abWorking=std::make_shared<Project>(*p.abWorking);
        relinkProjectMedia(*p.abWorking,old,replacement);
    }
}
}
