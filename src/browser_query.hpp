#pragma once
#include <algorithm>
#include <cwctype>
#include <sstream>
#include <string>
#include <vector>

namespace pluto {
// The C locale used by the host does not always fold Cyrillic characters.
inline std::wstring libraryLower(std::wstring text){
    for(auto& c:text){
        if(c>=L'А'&&c<=L'Я')c+=L'а'-L'А';
        else if(c==L'Ё')c=L'ё';
        else c=static_cast<wchar_t>(std::towlower(c));
    }
    return text;
}
struct LibraryQuery {
    std::vector<std::wstring> terms;
    explicit LibraryQuery(const std::wstring&search){
        std::wistringstream words(libraryLower(search));
        for(std::wstring term;words>>term;)terms.push_back(term);
    }
    bool matches(const std::wstring&text)const{
        if(terms.empty())return true;
        auto value=libraryLower(text);
        for(const auto& term:terms)if(value.find(term)==std::wstring::npos)return false;
        return true;
    }
};
inline std::wstring libraryFormat(const std::wstring&extension){
    auto ext=libraryLower(extension);
    if(ext==L".dll"||ext==L".vst")return L"VST2";
    if(ext==L".vst3")return L"VST3";
    if(ext==L".plutoau")return L"AU";
    return L"Pluto";
}
}
