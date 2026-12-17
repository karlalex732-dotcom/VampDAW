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
    {
        auto offlineDoc=encoded;
        auto&sampler=offlineDoc["tracks"][0];
        sampler.erase("freeze");sampler.erase("zones");sampler.erase("clips");
        sampler["sampler"]=true;
        sampler["sample"]="assets/offline-pads.wav";
        const double frame=1./48000,duration=5./48000;
        sampler["slices"]=Json::array({
            Json::array({frame,3*frame,-7.,.5,true}),
            Json::array({1.,2.,3.,.75,false}),
            Json::array({2*frame,7*frame,5.,.25,true})});
        auto offline=projectFromJson(offlineDoc,file);
        const auto&pads=offline.tracks[0].slices;
        check(offline.tracks[0].sample->missing&&pads.size()==3&&pads[1].start==1&&pads[1].end==2,
              "Offline WAVs preserve pad boundaries");
        auto savedOffline=projectFromJson(projectJson(offline,file),file);
        check(savedOffline.tracks[0].slices.size()==3&&savedOffline.tracks[0].slices[1].end==2,
              "Saving while offline does not discard slice metadata");
        relinkProjectMedia(savedOffline,savedOffline.tracks[0].sample,readWav(wav));
        auto linked=projectFromJson(projectJson(savedOffline,file),file);
        const auto&fixed=linked.tracks[0].slices;
        check(fixed.size()==3&&!linked.tracks[0].sample->missing&&fixed[0].start==frame&&
              fixed[0].end==3*frame&&fixed[0].reverse&&fixed[0].semitones==-7&&fixed[0].gain==.5f&&
              fixed[1].start==duration&&fixed[1].end==duration&&fixed[2].start==2*frame&&
              fixed[2].end==duration&&fixed[2].semitones==5&&fixed[2].reverse,
              "Relinking a shorter WAV clips pad boundaries without shifting MIDI assignments");
    }
    {
        auto layerDoc=encoded;
        auto&zones=layerDoc["tracks"][0]["zones"];
        zones.push_back(Json::array({62,1,63,"assets/missing-layer.wav",60,64,.75}));
        zones.push_back(Json::array({62,64,127,"assets/missing-layer.wav",60,64,.5}));
        auto layered=projectFromJson(layerDoc,file);
        const auto missing=missingProjectMedia(layered);
        auto&layers=layered.tracks.at(0).zones;
        check(missing.size()==1&&missing[0].sample==layers.at(1).sample&&
              missing[0].sample==layers.at(2).sample&&missing[0].owner.find("Vel")!=std::string::npos,
              "Offline velocity layers with a shared WAV prompt for one replacement");
        const auto originalLayer=layers.at(0).sample;
        auto before=std::make_shared<Project>(layered);
        layered.versions.push_back({"Before",before});
        layered.abWorking=before;
        const auto replacement=readWav(wav);
        relinkProjectMedia(layered,missing[0].sample,replacement);
        check(missingProjectMedia(layered).empty()&&layers[0].sample==originalLayer&&
              layers[1].sample==replacement&&layers[2].sample==replacement&&
              layered.versions[0].snapshot->tracks[0].zones[1].sample==replacement&&
              layered.abWorking->tracks[0].zones[2].sample==replacement&&before->tracks[0].zones[1].sample->missing,
              "Relinking covers velocity layers and saved versions without changing undo snapshots");
        auto reopened=projectFromJson(projectJson(layered,file),file);
        const auto&layer=reopened.tracks.at(0).zones.at(1);
        check(layer.sample&&!layer.sample->missing&&layer.sample->path==wav&&layer.root==62&&
              layer.first==60&&layer.last==64&&layer.low==1&&layer.high==63&&layer.gain==.75f,
              "Velocity layer audio and the MIDI mapping survive save and reopen");
    }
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
