#pragma once
#include <string>
#include <array>
namespace vamp {
inline constexpr const char*ProductName="Pluto";
inline constexpr const wchar_t*ProductNameW=L"Pluto";
inline constexpr const char*ProductVersion="0.6.0-alpha";
inline const std::array<std::pair<const char*,const char*>,47>&plutoEffectNames(){
    static const std::array<std::pair<const char*,const char*>,47>names={{
        {"Blood EQ","Orbit EQ"},{"Veil Dynamic EQ","Nebula Dynamic EQ"},{"Night Filter","Event Horizon Filter"},
        {"Fang Compressor","Gravity Compressor"},{"Fang FET","Pulsar FET"},{"Velvet Opto","Aurora Opto"},
        {"Triad Multiband","Trinary Multiband"},{"Crypt Gate","Airlock Gate"},{"Veil Expander","Nebula Expander"},
        {"Silk De-Esser","Starlight De-Esser"},{"Claw Transient","Impact Transient"},{"Obsidian Clipper","Meteor Clipper"},
        {"Blood Saturator","Solar Saturator"},{"Nocturnal Tape","Voyager Tape"},{"Crimson Tube","Corona Tube"},
        {"Grave Crusher","Asteroid Crusher"},{"Echo Delay","Orbit Delay"},{"Twin Echo","Binary Echo"},
        {"Crypt Room","Capsule Room"},{"Silver Plate","Lunar Plate"},{"Cathedral Hall","Cosmos Hall"},
        {"Mist Chorus","Nebula Chorus"},{"Wing Flanger","Comet Flanger"},{"Moon Phaser","Lunar Phaser"},
        {"Pulse Tremolo","Pulsar Tremolo"},{"Orbit Pan","Orbital Pan"},{"Night Width","Galaxy Width"},
        {"Vamp Utility","Pluto Utility"},{"Shade Pitch","Redshift Pitch"},{"Night Scope","Deep Space Scope"},
        {"Crown Master","Zenith Master"},{"Eclipse Limiter","Eclipse Limiter"},{"Grave DC","Zero-G DC"},
        {"Hex De-Hum","Signal De-Hum"},{"Dusk Tilt EQ","Horizon Tilt EQ"},{"Halo Exciter","Stellar Exciter"},
        {"Abyss Sub","Dark Matter Sub"},{"Silk De-Plosive","Atmosphere De-Plosive"},{"Whisper Breath","Vacuum Breath"},
        {"Velvet Rider","Satellite Rider"},{"Time Align","Phase Align"},{"Echo Duck","Orbit Duck"},
        {"Prism Resonator","Spectra Resonator"},{"Ritual Ring","Saturn Ring"},{"Shadow Crossfeed","Stereo Constellation"},
        {"Scar Parallel","Supernova Parallel"},{"Oracle Assist","Quasar Assist"}
    }};return names;
}
inline std::string plutoEffectName(std::string name){for(auto&item:plutoEffectNames())if(name==item.first)return item.second;return name;}
inline void replaceBrandText(std::wstring&text,const std::wstring&from,const std::wstring&to){size_t at=0;while((at=text.find(from,at))!=text.npos){text.replace(at,from.size(),to);at+=to.size();}}
inline std::wstring plutoDisplayText(std::wstring text){
    replaceBrandText(text,L"VampDAW",L"Pluto");replaceBrandText(text,L"VAMPDAW",L"PLUTO");
    replaceBrandText(text,L"VAMP PLUGINS",L"PLUTO PLUGINS");replaceBrandText(text,L"BLOOD STEMS",L"NOVA STEMS");replaceBrandText(text,L"ORACLE ASSIST",L"QUASAR ASSIST");
    replaceBrandText(text,L"Vamp Plugins",L"Pluto Plugins");replaceBrandText(text,L"Vamp плагин",L"Pluto плагин");
    replaceBrandText(text,L"Vamp",L"Pluto");replaceBrandText(text,L"THE NIGHT IS YOURS",L"MAKE SPACE FOR YOUR SOUND");
    replaceBrandText(text,L"THE CRYPT",L"EXPLORER");replaceBrandText(text,L"СКЛЕП",L"БИБЛИОТЕКА");
    replaceBrandText(text,L"Replay Dracula intro",L"Replay Pluto intro");replaceBrandText(text,L"Показать появление Дракулы",L"Показать появление Плутона");
    replaceBrandText(text,L"ЭТА НОЧЬ ТВОЯ",L"ВСЕЛЕННАЯ ТВОЕГО ЗВУКА");replaceBrandText(text,L"ДОБРО ПОЖАЛОВАТЬ В НОЧЬ",L"ДОБРО ПОЖАЛОВАТЬ В PLUTO");replaceBrandText(text,L"Night Desk",L"Mission Control");
    replaceBrandText(text,L"Blood Stems",L"Nova Stems");replaceBrandText(text,L"Blood Beat",L"Orbit Beat");
    replaceBrandText(text,L"Палитры ночи",L"Космические палитры");replaceBrandText(text,L"Welcome to the night",L"Welcome to Pluto");
    for(auto&item:plutoEffectNames()){std::string a=item.first,b=item.second;replaceBrandText(text,std::wstring(a.begin(),a.end()),std::wstring(b.begin(),b.end()));}
#ifdef __APPLE__
    replaceBrandText(text,L"WASAPI audio input / microphone, interface, USB Audio",L"Separate input: use an Aggregate Device in Audio MIDI Setup");replaceBrandText(text,L"Аудиовход WASAPI  /  микрофон, интерфейс, USB Audio",L"Отдельный вход: Aggregate Device в Audio MIDI Setup");
    replaceBrandText(text,L"WASAPI or ASIO",L"Core Audio");replaceBrandText(text,L"WASAPI или ASIO",L"Core Audio");replaceBrandText(text,L"WASAPI",L"Core Audio");replaceBrandText(text,L"ASIO",L"Core Audio");
#endif
    return text;
}
}
