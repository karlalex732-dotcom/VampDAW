#pragma once
#include <windows.h>
namespace pluto {

#ifndef __APPLE__
inline HMODULE pluginUiModule(){HMODULE module=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&pluginUiModule,&module);return module;}
#else
inline HMODULE pluginUiModule(){return nullptr;}
#endif
#ifdef ORACLE_RACK_BUILD
inline constexpr const char*pluginHostName="Oracle Rack";
inline constexpr const char16_t*pluginHostName16=u"Oracle Rack";
inline constexpr const wchar_t*pluginHostNameW=L"Oracle Rack";
inline constexpr const wchar_t*nativeEffectClass=L"OracleRack.NativeEffect";
inline constexpr const wchar_t*hostedVst3Class=L"OracleRack.Plugin";
inline constexpr const wchar_t*hostedVst2Class=L"OracleRack.VST2";
inline constexpr const wchar_t*pluginPromptClass=L"OracleRack.TextPrompt";
#else
inline constexpr const char*pluginHostName="Pluto";
inline constexpr const char16_t*pluginHostName16=u"Pluto";
inline constexpr const wchar_t*pluginHostNameW=L"Pluto";
inline constexpr const wchar_t*nativeEffectClass=L"Pluto.NativeEffect";
inline constexpr const wchar_t*hostedVst3Class=L"Pluto.Plugin";
inline constexpr const wchar_t*hostedVst2Class=L"Pluto.VST2";
inline constexpr const wchar_t*pluginPromptClass=L"Pluto.TextPrompt";
#endif
}
