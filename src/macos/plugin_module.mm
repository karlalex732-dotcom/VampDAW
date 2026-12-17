#include "plugin_module.hpp"
#include "../platform.hpp"
#include <Cocoa/Cocoa.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdexcept>
namespace pluto::mac {
PluginModule::PluginModule(const std::filesystem::path&path,bool vst3){
    auto native=path.u8string();auto url=CFURLCreateFromFileSystemRepresentation(nullptr,reinterpret_cast<const UInt8*>(native.data()),native.size(),true);if(!url)throw std::runtime_error("Invalid plugin bundle path");auto b=CFBundleCreate(nullptr,url);CFRelease(url);if(!b)throw std::runtime_error("Choose a macOS plugin bundle (.vst3 or .vst), not a Windows DLL");
    CFErrorRef error=nullptr;if(!CFBundleLoadExecutableAndReturnError(b,&error)){std::string message="Cannot load native Apple Silicon plugin";if(error){auto description=CFErrorCopyDescription(error);char text[4096]{};CFStringGetCString(description,text,sizeof text,kCFStringEncodingUTF8);message+=" / "+std::string(text);CFRelease(description);CFRelease(error);}CFRelease(b);throw std::runtime_error(message);}bundle=b;
    if(vst3){auto entry=reinterpret_cast<bool(*)(CFBundleRef)>(symbol("bundleEntry"));if(!entry||!entry(b)){CFBundleUnloadExecutable(b);CFRelease(b);bundle=nullptr;throw std::runtime_error("VST3 bundleEntry failed");}entered=true;}
}
PluginModule::~PluginModule(){if(!bundle)return;auto b=static_cast<CFBundleRef>(bundle);if(entered){auto exit=reinterpret_cast<bool(*)()>(symbol("bundleExit"));if(exit)exit();}CFBundleUnloadExecutable(b);CFRelease(b);}
void*PluginModule::symbol(const char*name)const{auto key=CFStringCreateWithCString(nullptr,name,kCFStringEncodingUTF8);auto result=reinterpret_cast<void*>(CFBundleGetFunctionPointerForName(static_cast<CFBundleRef>(bundle),key));CFRelease(key);return result;}
void*pluginEditorParent(void*window){id object=(id)window;return [object isKindOfClass:[NSWindow class]]?(void*)[(NSWindow*)object contentView]:window;}
}
