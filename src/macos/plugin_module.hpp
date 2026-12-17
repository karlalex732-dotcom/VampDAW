#pragma once
#include <filesystem>
#include <memory>
#include <string>
namespace pluto::mac {
class PluginModule {
    void*bundle=nullptr;bool entered=false;
public:
    explicit PluginModule(const std::filesystem::path&,bool vst3=true);
    ~PluginModule();PluginModule(const PluginModule&)=delete;
    void*symbol(const char*)const;
};
void*pluginEditorParent(void*window);
}
