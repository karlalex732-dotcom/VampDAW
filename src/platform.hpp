#pragma once
// Keep operating-system types out of the musical model and DSP code.
#ifdef _WIN32
#include <windows.h>
#else
#include "swell/swell.h"
#include <chrono>
#include <cstdint>
#include <codecvt>
#include <locale>
#include <string>
#include <unistd.h>
using HMIDIOUT = void*;
using HMIDIIN = void*;
using ULONGLONG = unsigned long long;
using LONGLONG = long long;
using UINT32 = uint32_t;
using UINT64 = uint64_t;
using PWSTR = wchar_t*;
struct LARGE_INTEGER { long long QuadPart=0; };
inline uint64_t GetTickCount64() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline unsigned GetCurrentProcessId(){return static_cast<unsigned>(getpid());}
inline int QueryPerformanceCounter(LARGE_INTEGER* out){out->QuadPart=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();return 1;}
inline int QueryPerformanceFrequency(LARGE_INTEGER* out){out->QuadPart=1000000000;return 1;}
inline HANDLE CreateEventW(void* sa,BOOL manual,BOOL signaled,const wchar_t*){return CreateEvent(sa,manual,signaled,nullptr);}
inline std::string plutoUtf8(const std::wstring& text){return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.to_bytes(text);}
inline std::wstring plutoWide(const std::string& text){return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.from_bytes(text);}
// CoreMIDI owns the endpoint and sends from the rendering thread without a UI hop.
void plutoMidiShortMessage(HMIDIOUT endpoint,uint32_t message);
inline unsigned midiOutShortMsg(HMIDIOUT endpoint,uint32_t message){plutoMidiShortMessage(endpoint,message);return 0;}
#endif

namespace pluto {
inline void enableDenormalFlush(){
#if defined(__aarch64__) || defined(__arm64__)
    uint64_t fpcr;
    __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
    fpcr |= uint64_t(1)<<24;
    __asm__ volatile("msr fpcr, %0" :: "r"(fpcr));
#elif defined(__SSE__) || defined(_M_X64)
    // The architecture-specific intrinsic is included by the callers on Windows.
#endif
}
}
