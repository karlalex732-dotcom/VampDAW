#pragma once
#include "../model.hpp"
namespace vamp::mac {
fs::path chooseFolder(HWND);
void initializeApplication();
void showMainWindow(HWND window);
void setNativeAppearance(HWND,COLORREF,COLORREF,COLORREF);
void setControlTooltip(HWND,const std::wstring&,bool);
}
