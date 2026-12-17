#pragma once
#include "model.hpp"
#include "native_fx_identity.hpp"
#include "browser_query.hpp"
#include <map>
#include <cwctype>
#include <set>
namespace pluto {
inline std::wstring favoriteKey(const std::string&path){auto key=fs::path(wide(canonicalNativePath(path))).lexically_normal().wstring();std::replace(key.begin(),key.end(),L'/',L'\\');std::transform(key.begin(),key.end(),key.begin(),[](wchar_t c){return(wchar_t)towlower(c);});return key;}
inline bool pluginIsStarred(const Json&favorites,const std::string&path){auto key=favoriteKey(path);for(auto&e:favorites)if(e.is_object()&&e.contains("path")&&e["path"].is_string()&&favoriteKey(e["path"].get<std::string>())==key)return true;return false;}
inline Json cleanFavorites(const Json&input){Json result=Json::array();std::set<std::wstring>seen;if(!input.is_array())return result;for(auto e:input){normalizeNativeEntry(e);if(!e.is_object()||!e.contains("path")||!e["path"].is_string())continue;auto path=e["path"].get<std::string>();auto key=favoriteKey(path);auto ext=fs::path(key).extension().wstring();if(path.empty()||(ext!=L".vst3"&&ext!=L".dll"&&ext!=L".plutofx"&&ext!=L".vst"&&ext!=L".plutoau")||!seen.insert(key).second)continue;Json entry={{"path",path},{"name",e.contains("name")&&e["name"].is_string()?e["name"].get<std::string>():utf8(fs::path(wide(path)).stem().wstring())},{"instrument",e.contains("instrument")&&e["instrument"].is_boolean()?e["instrument"].get<bool>():false},{"pluto",e.contains("pluto")&&e["pluto"].is_boolean()?e["pluto"].get<bool>():false}};result.push_back(entry);if(result.size()>=4096)break;}return result;}
inline void togglePluginStar(Json&favorites,Json entry){auto key=favoriteKey(entry.value("path",""));for(auto i=favorites.begin();i!=favorites.end();++i)if(favoriteKey(i->value("path",""))==key){favorites.erase(i);return;}auto normalized=cleanFavorites(Json::array({entry}));if(!normalized.empty())favorites.push_back(normalized.front());}
inline bool libraryPluginValid(const Json&e){
    if(!e.is_object()||!e.contains("path")||!e["path"].is_string()||e["path"].get_ref<const std::string&>().empty())return false;
    for(auto key:{"name","category","vendor"})if(e.contains(key)&&!e[key].is_string())return false;
    for(auto key:{"instrument","ara","ok","pluto"})if(e.contains(key)&&!e[key].is_boolean())return false;
    return true;
}
inline std::wstring libraryPluginFormat(const Json&entry){
    return libraryFormat(fs::path(wide(entry.value("path",""))).extension().wstring());
}
inline bool libraryPluginMatches(const LibraryQuery&q,const Json&entry){
    if(q.terms.empty())return true;
    return q.matches(wide(entry.value("name",""))+L" "+wide(entry.value("vendor",""))+
        L" "+wide(entry.value("category",""))+L" "+libraryPluginFormat(entry)+
        (entry.value("ara",false)?L" ARA":L"")+
        (entry.value("instrument",false)?L" Instrument Инструмент":L" FX Effect Эффект"));
}
inline std::vector<Json>pluginPickerEntries(int tab,const std::vector<Json>&native,const Json&catalog,const Json&favorites,bool effectsOnly,bool instrumentsOnly,const std::wstring&search){
    LibraryQuery query(search);
    std::set<std::wstring>seen;
    std::vector<std::pair<std::wstring,const Json*>> sorted;
    auto add=[&](const Json&e){
        if(!libraryPluginValid(e))return;
        bool instrument=e.value("instrument",false);
        if((effectsOnly&&instrument)||(instrumentsOnly&&!instrument)||!libraryPluginMatches(query,e))return;
        if(seen.insert(favoriteKey(e.value("path",""))).second)
            sorted.emplace_back(libraryLower(wide(e.value("name",""))),&e);
    };
    if(tab==0||tab==1){
        if(tab==0)for(auto&e:native)add(e);
        for(auto&e:catalog)if(libraryPluginValid(e)&&e.value("ok",false)&&e.value("pluto",false)==(tab==0))add(e);
    }else{
        // Resolve current metadata once per path, even with many favorites.
        std::map<std::wstring,const Json*> current;
        for(auto&e:native)if(libraryPluginValid(e))current[favoriteKey(e.value("path",""))]=&e;
        for(auto&e:catalog)if(libraryPluginValid(e)&&e.value("ok",false))current[favoriteKey(e.value("path",""))]=&e;
        for(auto&e:favorites)if(libraryPluginValid(e)){
            auto found=current.find(favoriteKey(e.value("path","")));
            add(found==current.end()?e:*found->second);
        }
    }
    std::stable_sort(sorted.begin(),sorted.end(),[](auto&a,auto&b){return a.first<b.first;});
    std::vector<Json> result;
    result.reserve(sorted.size());
    for(const auto& hit:sorted)result.push_back(*hit.second);
    return result;
}
}
