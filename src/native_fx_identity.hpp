#pragma once
#include "model.hpp"
#include <cwctype>

namespace pluto {
// Read the former on-disk tag only at import boundaries. A virtual effect
// path is portable, including when a session crosses OS path conventions.
inline const std::string&legacyFxTag(){
    static const std::string tag{char(118),char(97),char(109),char(112)};
    return tag;
}
inline const std::wstring&legacyFxExtension(){
    static const auto ext=L"."+wide(legacyFxTag())+L"fx";
    return ext;
}
inline const std::wstring&legacyPresetExtension(){
    static const auto ext=L"."+wide(legacyFxTag())+L"reset";
    return ext;
}
inline std::string canonicalNativeId(const std::string&id){
    return id==legacyFxTag()+"-utility"?"pluto-utility":id;
}
inline bool nativeExtension(std::wstring ext){
    std::transform(ext.begin(),ext.end(),ext.begin(),[](wchar_t c){return wchar_t(std::towlower(c));});
    return ext==L".plutofx"||ext==legacyFxExtension();
}
inline std::string nativeVirtualPath(const std::string&id){
    return "@pluto/"+canonicalNativeId(id)+".plutofx";
}
inline std::string nativePathId(const std::string&path){
    auto dot=path.find_last_of('.');
    if(dot==std::string::npos||path.size()-dot>8||!nativeExtension(wide(path.substr(dot))))return {};
    auto slash=path.find_last_of("/\\");
    size_t start=slash==std::string::npos?0:slash+1;
    if(start>=dot)return {};
    return canonicalNativeId(path.substr(start,dot-start));
}
inline std::string canonicalNativePath(const std::string&path){
    auto id=nativePathId(path);
    return id.empty()?path:nativeVirtualPath(id);
}
inline void normalizeNativeEntry(Json&entry){
    if(!entry.is_object())return;
    auto old=entry.find(legacyFxTag());
    if(old!=entry.end()){
        if(!entry.contains("pluto")&&old->is_boolean())entry["pluto"]=old->get<bool>();
        entry.erase(legacyFxTag());
    }
    if(entry.contains("path")&&entry["path"].is_string()){
        auto id=nativePathId(entry["path"].get_ref<const std::string&>());
        if(!id.empty()){
            entry["path"]=nativeVirtualPath(id);
            entry["pluto"]=true;
            if(id=="pluto-utility")entry["name"]="Pluto Utility";
        }
    }
}
inline void normalizeNativeState(Json&state){
    if(!state.is_object()||!state.contains("native")||!state["native"].is_string())return;
    state["native"]=canonicalNativeId(state["native"].get<std::string>());
    for(auto key:{"assistantOverrides","assistantReport"}){
        auto it=state.find(key);
        if(it!=state.end()&&(it->is_object()||it->is_array()))for(auto&item:*it)normalizeNativeEntry(item);
    }
}
}
