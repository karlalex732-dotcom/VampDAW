#pragma once
#include "../model.hpp"
#include <utility>
namespace pluto::mac {
fs::path chooseFolder(HWND);
void initializeApplication();
void showMainWindow(HWND window);
struct MenuCommand { int id; std::wstring title, shortcut; };
using MenuGroup = std::pair<std::wstring,std::vector<MenuCommand>>;
inline constexpr UINT MenuCommandMessage=WM_APP+37;
void setApplicationMenus(const std::vector<MenuGroup>& groups,bool russian);
void setNativeAppearance(HWND,COLORREF,COLORREF,COLORREF);
void setControlTooltip(HWND,const std::wstring&,bool);
}
