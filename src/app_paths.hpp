#pragma once
#ifdef __APPLE__
#include "macos/app_paths_mac.hpp"
#else
#include "model.hpp"
#include <shlobj.h>
#include <stdexcept>

namespace pluto {
inline fs::path knownDirectory(REFKNOWNFOLDERID id) {
    PWSTR value=nullptr;
    HRESULT status=SHGetKnownFolderPath(id,KF_FLAG_DEFAULT,nullptr,&value);
    if(FAILED(status))throw std::runtime_error("Windows user folder is unavailable");
    fs::path path(value);CoTaskMemFree(value);return path;
}
inline fs::path executableDirectory() {
    std::wstring value(32768,L'\0');
    DWORD length=GetModuleFileNameW(nullptr,value.data(),(DWORD)value.size());
    if(!length||length>=value.size())throw std::runtime_error("Cannot locate Pluto executable");
    value.resize(length);return fs::path(value).parent_path();
}
struct AppPaths {
    fs::path binaries,data,state;
    bool installed=false;
    static AppPaths resolve(const fs::path& executable,const fs::path& documents,const fs::path& local,bool installedMode) {
        AppPaths p;p.binaries=executable;p.installed=installedMode;
        if(!installedMode&&p.binaries.filename()==L"build")p.binaries=p.binaries.parent_path();
        p.data=installedMode?documents/L"Pluto":p.binaries;
        p.state=installedMode?local/L"Pluto":p.data/L"projects";
        return p;
    }
    static AppPaths current() {
        auto binary=executableDirectory();bool installed=fs::exists(binary/L"Pluto.installed");
        return resolve(binary,installed?knownDirectory(FOLDERID_Documents):fs::path{},installed?knownDirectory(FOLDERID_LocalAppData):fs::path{},installed);
    }
    void prepare() const {
        if(installed){
            std::error_code ec;
            const auto prior=state.parent_path()/legacyProductFolder;
            fs::create_directories(state);
            for(auto file:{L"settings.json",L"plugin-catalog.json"}){
                ec.clear();
                if(!fs::exists(state/file,ec)&&!ec&&fs::is_regular_file(prior/file,ec))
                    fs::copy_file(prior/file,state/file,fs::copy_options::none,ec);
            }
        }
        for(auto& p:{data/L"projects/assets",data/L"renders",data/L"User Sounds",data/L"User Plugins",state,state/L"work/catalog",state/L"logs"})fs::create_directories(p);
    }
    std::vector<fs::path> pluginDirectories() const {
        return {knownDirectory(FOLDERID_ProgramFilesCommonX64)/L"VST3",data/L"User Plugins",binaries/L"plugins",knownDirectory(FOLDERID_ProgramFilesX64)/L"VstPlugins",knownDirectory(FOLDERID_ProgramFilesX64)/L"Steinberg/VstPlugins",knownDirectory(FOLDERID_ProgramFilesCommonX64)/L"VST2",knownDirectory(FOLDERID_ProgramFilesCommonX64)/L"Steinberg/VST2",knownDirectory(FOLDERID_LocalAppData)/L"Programs/Common/VST3"};
    }
};
}

#endif

namespace pluto {
inline fs::path workerPythonPath(const fs::path&engineRoot){
#ifdef __APPLE__
return engineRoot/"python/bin/python3";
#else
return engineRoot/L"python/python.exe";
#endif
}
}

namespace pluto {inline fs::path workerModelCache(const fs::path&engineRoot,const fs::path&state){
#ifdef __APPLE__
return state/"stem-models";
#else
return engineRoot/L"models";
#endif
}}

namespace pluto {inline fs::path workerToolsDirectory(const fs::path&binary){
#ifdef __APPLE__
return binary.parent_path()/"Resources/tools";
#else
return binary/L"tools";
#endif
}}
