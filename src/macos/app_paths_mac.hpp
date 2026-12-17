#pragma once
#include "../model.hpp"
#include "compat/windows.h"
#include <mach-o/dyld.h>
#include <cstdlib>
#include <stdexcept>
namespace pluto {
enum MacKnownFolder{FOLDERID_Documents,FOLDERID_LocalAppData,FOLDERID_RoamingAppData,FOLDERID_ProgramFilesCommonX64,FOLDERID_ProgramFilesX64};
inline fs::path macHome(){const char*home=getenv("HOME");if(!home)throw std::runtime_error("User home folder is unavailable");return fs::u8path(home);}
inline fs::path knownDirectory(MacKnownFolder id){switch(id){case FOLDERID_Documents:return macHome()/"Documents";case FOLDERID_LocalAppData:case FOLDERID_RoamingAppData:return macHome()/"Library/Application Support";case FOLDERID_ProgramFilesCommonX64:return"/Library/Audio/Plug-Ins";default:return"/Applications";}}
inline fs::path executableDirectory(){char path[8192]{};uint32_t count=sizeof path;if(_NSGetExecutablePath(path,&count))throw std::runtime_error("Cannot locate Pluto executable");return fs::weakly_canonical(fs::u8path(path)).parent_path();}
struct AppPaths{
    fs::path binaries,data,state;bool installed=true;
    static AppPaths resolve(const fs::path&executable,const fs::path&documents,const fs::path&local,bool installedMode){AppPaths out;out.binaries=executable;out.installed=installedMode;out.data=installedMode?documents/"Pluto":executable;out.state=installedMode?local/"Pluto":out.data/"projects";return out;}
    static AppPaths current(){
        auto out=resolve(executableDirectory(),knownDirectory(FOLDERID_Documents),knownDirectory(FOLDERID_LocalAppData),true);
        // Decide before App derives its project, recording and recovery filenames.
        std::error_code ec;
        for(const auto& part:{"projects/assets","renders","User Sounds","User Plugins"}){
            fs::create_directories(out.data/part,ec);
            if(ec){out.data=out.state/"Workspace";break;}
        }
        return out;
    }
    void prepare()const{
        for(auto&p:{data/"projects/assets",data/"renders",data/"User Sounds",data/"User Plugins",state,state/"work/catalog",state/"logs"})
            fs::create_directories(p);
        // Read old settings only for installed apps. Never replace Pluto's own files.
        if(!installed)return;
        constexpr char legacySettingsDirectory[]="VampDAW";
        const auto legacy=knownDirectory(FOLDERID_LocalAppData)/legacySettingsDirectory;
        for(auto file:{"settings.json","plugin-catalog.json"}){
            std::error_code ec;
            if(!fs::exists(state/file,ec)&&!ec&&fs::is_regular_file(legacy/file,ec))
                fs::copy_file(legacy/file,state/file,fs::copy_options::none,ec);
        }
    }
    std::vector<fs::path>pluginDirectories()const{return{fs::path("/Library/Audio/Plug-Ins/VST3"),macHome()/"Library/Audio/Plug-Ins/VST3",fs::path("/Library/Audio/Plug-Ins/VST"),macHome()/"Library/Audio/Plug-Ins/VST",data/"User Plugins",binaries.parent_path()/"PlugIns"};}
};
}
