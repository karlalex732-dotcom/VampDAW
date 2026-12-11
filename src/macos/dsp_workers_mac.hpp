#pragma once
#include "../platform.hpp"
#include <dispatch/dispatch.h>
#include <pthread.h>
#include <sys/sysctl.h>
#include <array>
#include <atomic>
#include <thread>
#include <vector>
#include <memory>
#include <algorithm>
namespace vamp {
inline int availableDspProcessors(){unsigned n=0;size_t bytes=sizeof n;if(sysctlbyname("hw.logicalcpu",&n,&bytes,nullptr,0))n=std::thread::hardware_concurrency();return std::max(1,int(n));}
inline int resolvedDspProcessors(int requested,int available){return requested<=0?std::max(1,available):std::clamp(requested,1,std::max(1,available));}
class DspWorkers {
    struct Worker {dispatch_semaphore_t start=dispatch_semaphore_create(0),done=dispatch_semaphore_create(0);std::thread thread;};
    std::vector<std::unique_ptr<Worker>> workers;std::atomic<bool>quit{false};
    std::atomic<int>next{0};std::atomic<unsigned>generation{0},failures{0};int jobs=0;void*context=nullptr;void(*task)(void*,int)=nullptr;
    void drain(){generation.load(std::memory_order_acquire);for(;;){int n=next.fetch_add(1,std::memory_order_relaxed);if(n>=jobs)return;try{task(context,n);}catch(...){failures.fetch_add(1,std::memory_order_relaxed);}}}
public:
    ~DspWorkers(){stop();}
    int size()const{return int(workers.size())+1;}
    unsigned faults()const{return failures.load();}
    void stop(){quit=true;for(auto&w:workers)dispatch_semaphore_signal(w->start);for(auto&w:workers){w->thread.join();dispatch_release(w->start);dispatch_release(w->done);}workers.clear();quit=false;}
    void configure(int requested){int total=resolvedDspProcessors(requested,availableDspProcessors());if(total==size())return;stop();
        for(int i=1;i<total;i++){auto w=std::make_unique<Worker>();auto*slot=w.get();try{w->thread=std::thread([this,slot]{pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE,0);enableDenormalFlush();for(;;){dispatch_semaphore_wait(slot->start,DISPATCH_TIME_FOREVER);if(quit)break;drain();dispatch_semaphore_signal(slot->done);}});workers.push_back(std::move(w));}catch(...){dispatch_release(slot->start);dispatch_release(slot->done);break;}}
    }
    void run(int n,void*data,void(*fn)(void*,int),int blockFrames=4096){if(n<2||workers.empty()){for(int i=0;i<n;i++)fn(data,i);return;}jobs=n;context=data;task=fn;next=0;generation.fetch_add(1,std::memory_order_release);int useful=std::max(1,n*std::max(1,blockFrames)/512);int awake=std::min({int(workers.size()),n-1,useful-1});for(int i=0;i<awake;i++)dispatch_semaphore_signal(workers[i]->start);drain();for(int i=0;i<awake;i++)dispatch_semaphore_wait(workers[i]->done,DISPATCH_TIME_FOREVER);}
};
}
