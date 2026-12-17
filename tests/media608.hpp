#pragma once
#include "project_media.hpp"
#include <fstream>

// Use the same on-disk fixture on Windows and macOS. No sound device, plug-in,
// user sample library or pre-existing test output is required.
static void portableMedia608Tests(const fs::path&parent){
    const auto base=fs::canonical(parent)/("media608-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    check(fs::create_directory(base),"Media test requires a fresh workspace");
    const auto original=base/"Original",moved=base/"Moved session";
    check(fs::create_directory(original),"Create media fixture");
    auto sample=std::make_shared<Sample>();
    sample->rate=48000;
    sample->left={.25f,0.f,.5f,-.5f,1.125f};
    sample->right={-.25f,.75f,0.f,.125f,-.625f};
    Project project;project.tracks.resize(1);
    auto&track=project.tracks.front();
    track.sample=sample;track.clips={{0,1}};
    track.clips[0].audio=sample;track.clips[0].warpReference=sample;
    track.zones.push_back({60,1,127,sample});
    track.frozen=true;track.freezeAudio=sample;track.freezeBpm=120;
    const auto originalFile=original/"Song.pluto";
    saveProject(project,originalFile);
    check(fs::is_regular_file(sample->path)&&sample->path.parent_path()==original/"assets",
          "Synthetic stereo sample persisted in project assets");
    const auto leaf=sample->path.filename();
    const auto relative="assets/"+leaf.generic_u8string();
    Json encoded;
    {std::ifstream input(originalFile,std::ios::binary);input>>encoded;}
    auto inspectPaths=[](const Json&document,const std::string&expected){
        const auto&t=document.at("tracks").at(0);
        check(t.at("sample")==expected&&t.at("zones").at(0).at(3)==expected&&
              t.at("clips").at(0).at(11)==expected&&t.at("clips").at(0).at(15)==expected&&
              t.at("freeze").at("audio")==expected,
              "Samples, velocity layers, clips, Warp references and freeze caches use portable relative paths");
    };
    inspectPaths(encoded,relative);
    // Relocate the entire session, making any accidental absolute reference
    // to the old WAV unusable. Verify actual decoded content on every route.
    fs::rename(original,moved);
    const auto file=moved/"Song.pluto",wav=moved/"assets"/leaf;
    check(!fs::exists(sample->path)&&fs::is_regular_file(wav),"Only the relocated WAV exists");
    auto verify=[&](const Project&loaded){
        const auto&t=loaded.tracks.at(0);
        check(t.sample&&!t.sample->missing&&t.sample->path==wav&&t.sample->rate==sample->rate&&
              t.sample->left==sample->left&&t.sample->right==sample->right,
              "Relocated media preserves both floating-point channels");
        check(t.clips.at(0).audio==t.sample&&t.clips.at(0).warpReference==t.sample&&
              t.zones.at(0).sample==t.sample,"Shared references resolve to the same relocated sample");
        check(t.frozen&&t.freezeAudio&&t.freezeAudio->path==wav&&t.freezeAudio->right==sample->right,
              "Relocating a project keeps frozen audio online");
    };
    verify(loadProject(file));
    const auto legacy="assets\\"+leaf.generic_u8string();
    auto&old=encoded.at("tracks").at(0);
    old["sample"]=old["clips"][0][11]=old["clips"][0][15]=old["zones"][0][3]=old["freeze"]["audio"]=legacy;
    auto restored=projectFromJson(encoded,file);verify(restored);
    inspectPaths(projectJson(restored,file),relative);
    check(resolveProjectMediaPath({},file).empty()&&resolveProjectMediaPath(wav,file)==wav,
          "Empty and absolute media references keep their meaning");
    const auto nested=moved/"assets"/"nested";
    check(fs::create_directory(nested),"Create nested session directory");
    check(projectMediaPath(wav,nested/"Copy.pluto")=="../"+leaf.generic_u8string(),
          "Parent-directory references stay relative and use forward slashes");
    check(resolveProjectMediaPath(fs::path("..")/leaf,nested/"Copy.pluto")==wav,
          "Parent-directory references load relative to the project, not the current directory");
    const auto name=fs::u8path(u8"Бас 01.wav");
    const auto localized=nested/name;
    check(fs::copy_file(wav,localized),"Create Unicode audio filename");
    const auto portable=projectMediaPath(localized,file);
    check(portable==u8"assets/nested/Бас 01.wav","Portable filenames retain UTF-8 and spaces");
    auto localizedDoc=encoded;
    localizedDoc["tracks"][0]["sample"]=portable;
    const auto localizedSample=projectFromJson(localizedDoc,file).tracks.at(0).sample;
    check(localizedSample&&!localizedSample->missing&&localizedSample->path==localized&&localizedSample->left==sample->left,
          "Project reader resolves a UTF-8 media name");
    fs::remove(localized);
    fs::remove(nested);
#ifdef __APPLE__
    const auto literal=moved/fs::path(legacy);
    check(resolveProjectMediaPath(fs::path("absent\\missing.wav"),file)==moved/"absent\\missing.wav",
          "Missing legacy filenames are preserved for later relinking");
    check(fs::copy_file(wav,literal),"Create macOS filename containing a literal backslash");
    check(resolveProjectMediaPath(fs::path(legacy),file)==literal,
          "A native filename takes precedence over Windows separator conversion");
    fs::remove(literal);
#endif
    // Remove only files and empty folders created in this exclusive run.
    fs::remove(wav);fs::remove(moved/"assets");fs::remove(file);fs::remove(moved);fs::remove(base);
}
