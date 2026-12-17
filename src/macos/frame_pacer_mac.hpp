#pragma once
#include "compat/windows.h"
#include <array>
#include <atomic>
#include <algorithm>
#include <thread>
#include <chrono>
namespace pluto {
inline constexpr UINT FramePulseMessage=WM_APP+35;
inline constexpr std::array<int,8>UiFrameLimits{60,90,120,144,165,180,210,240};
inline int normalizedFrameLimit(int n){return*std::min_element(UiFrameLimits.begin(),UiFrameLimits.end(),[&](int a,int b){return std::abs(a-n)<std::abs(b-n);});}
class FramePacer{
    std::thread worker;std::atomic<bool>quit{false},continuous{false},requested{false},posted{false},background{false};std::atomic<int>fps{60};HWND target=nullptr;std::chrono::steady_clock::time_point last{};
public:~FramePacer(){stop();}bool running()const{return worker.joinable();}int limit()const{return fps;}void stop(){quit=true;if(worker.joinable())worker.join();target=nullptr;posted=false;}void setLimit(int n){fps=normalizedFrameLimit(n);}void setContinuous(bool v){continuous=v;}void setBackground(bool v){background=v;}void request(){requested=true;}void acknowledge(){posted=false;}bool allowPaint(){auto now=std::chrono::steady_clock::now();if(now-last<std::chrono::microseconds(1000000/(background?std::min(30,fps.load()):fps.load()))){request();return false;}last=now;return true;}void paintComplete(){acknowledge();}bool start(HWND h,int n){stop();target=h;setLimit(n);quit=false;try{worker=std::thread([this]{while(!quit){auto duration=std::chrono::microseconds(1000000/(background?std::min(30,fps.load()):fps.load()));if((continuous||requested)&&!posted.exchange(true)){requested=false;PostMessageW(target,FramePulseMessage,0,0);}std::this_thread::sleep_for(duration);}});return true;}catch(...){return false;}}
};
}
