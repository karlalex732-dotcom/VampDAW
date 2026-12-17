#pragma once
#include "host_extensions.hpp"
#include "app_paths.hpp"
#include <thread>
#include <chrono>
#include <cstring>
#include <random>
#ifdef __APPLE__
#include <spawn.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <signal.h>
#include <crt_externs.h>
#endif
namespace pluto {
// One private, fixed-capacity stereo transport per plug-in. No file IO, mutexes
// or heap allocations on the audio thread. An unresponsive worker is muted.
struct BridgePage{
    std::atomic<int>phase{0}; // 0 boot, 1 idle, 2 process, 3 stop, 4 failed
    int frames=0,n=0,m=0;double beat=0,bpm=120,rate=48000;bool playing=false;
    float l[MaxBlock],r[MaxBlock],sl[MaxBlock],sr[MaxBlock];
    PluginNote notes[MaxBlockEvents];uint32_t midi[1024];
    struct Control{uint32_t id;float value;};Control automation[64];int automationCount=0;
    double loopEnd=0,loopStart=0,seconds=-1;
};
struct BridgeMemory{
    BridgePage*page=nullptr;
#ifdef _WIN32
    HANDLE file=INVALID_HANDLE_VALUE,mapping=nullptr;
#else
    int fd=-1;
#endif
    void open(const fs::path&path,bool create){
#ifdef _WIN32
        file=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,
            create?CREATE_NEW:OPEN_EXISTING,FILE_ATTRIBUTE_TEMPORARY,nullptr);
        if(file==INVALID_HANDLE_VALUE)throw std::runtime_error("Bridge file unavailable");
        if(!create&&GetFileSize(file,nullptr)!=sizeof(BridgePage))throw std::runtime_error("Invalid bridge");
        mapping=CreateFileMappingW(file,nullptr,PAGE_READWRITE,0,sizeof(BridgePage),nullptr);
        if(mapping)page=(BridgePage*)MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(BridgePage));
#else
        fd=::open(path.c_str(),O_RDWR|O_NOFOLLOW|(create?(O_CREAT|O_EXCL):0),0600);
        if(fd<0)throw std::runtime_error("Bridge file unavailable");
        struct stat st{};
        if((create&&ftruncate(fd,sizeof(BridgePage)))||fstat(fd,&st)||st.st_size!=sizeof(BridgePage))
            throw std::runtime_error("Invalid bridge");
        auto ptr=mmap(nullptr,sizeof(BridgePage),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
        if(ptr!=MAP_FAILED)page=(BridgePage*)ptr;
#endif
        if(!page)throw std::runtime_error("Bridge mapping failed");
        if(create)new(page)BridgePage();
    }
    void close(){
#ifdef _WIN32
        if(page)UnmapViewOfFile(page);if(mapping)CloseHandle(mapping);if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
        file=INVALID_HANDLE_VALUE;mapping=nullptr;
#else
        if(page)munmap(page,sizeof(BridgePage));if(fd>=0)::close(fd);fd=-1;
#endif
        page=nullptr;
    }
    ~BridgeMemory(){close();}
};
class PluginBridge{
    BridgeMemory mem;
    fs::path directory;
#ifdef _WIN32
    HANDLE worker=nullptr,wake=nullptr;
#else
    pid_t worker=0;
#endif
    uint32_t midiBuffer[1024]{};int pending=0;
public:
    Json snapshot;int delay=0;double rate=0;std::atomic<bool>failed{false};
    void start(const fs::path&module,double hz,const Json&state,PluginInfo&info){
        rate=hz;snapshot=state;
        auto dir=fs::temp_directory_path()/("PlutoWorker-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(std::random_device{}()));
        if(!fs::create_directory(dir))throw std::runtime_error("Cannot create isolated worker directory");
        directory=dir;
#ifndef _WIN32
        fs::permissions(dir,fs::perms::owner_all,fs::perm_options::replace);
#endif
        mem.open(dir/"block",true);mem.page->rate=rate;
        {std::ofstream f(dir/"config.json",std::ios::binary);f<<Json{{"module",module.u8string()},{"state",state},{"parent",GetCurrentProcessId()}}.dump();if(!f)throw std::runtime_error("Cannot pass plugin settings");}
#ifdef _WIN32
        auto eventName=L"Local\\"+dir.filename().wstring();
        wake=CreateEventW(nullptr,FALSE,FALSE,eventName.c_str());
        if(!wake)throw std::runtime_error("Worker notification unavailable");
        std::wstring exe(32768,0);exe.resize(GetModuleFileNameW(nullptr,exe.data(),32768));
        auto cmd=L"\""+exe+L"\" --pluto-worker \""+dir.wstring()+L"\"";
        PROCESS_INFORMATION pi{};STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
        if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))throw std::runtime_error("Cannot start plug-in worker");
        worker=pi.hProcess;CloseHandle(pi.hThread);
#else
        auto exe=(executableDirectory()/"Pluto").string(),arg=dir.string();
        char flag[]="--pluto-worker";char*argv[]={exe.data(),flag,arg.data(),nullptr};
        if(posix_spawn(&worker,exe.c_str(),nullptr,nullptr,argv,*_NSGetEnviron())){worker=0;throw std::runtime_error("Cannot start plug-in worker");}
#endif
        for(int i=0;i<6000&&mem.page->phase==0;i++){
#ifdef _WIN32
            if(WaitForSingleObject(worker,5)==WAIT_OBJECT_0)break;
#else
            if(waitpid(worker,nullptr,WNOHANG)==worker){worker=0;break;}usleep(5000);
#endif
        }
        if(mem.page->phase!=1)throw std::runtime_error("The isolated plug-in did not start");
        Json result;std::ifstream(dir/"result.json")>>result;
        info={result.at("name"),result.at("vendor"),"",result.at("instrument")};delay=(int)clamp(result.at("latency").get<int>(),0,131071);
    }
    void midi(uint32_t msg){if(pending<1024)midiBuffer[pending++]=msg;}
    void process(float*l,float*r,int n,const PluginNote*notes,int count,double beat,double bpm,bool playing,const float*sl,const float*sr,const std::vector<Point>*automation,uint32_t parameter,const std::vector<AutomationLane>*lanes,double loopEnd,double loopStart,double seconds){
        auto*p=mem.page;
        auto mute=[&](){failed=true;pending=0;std::fill_n(l,n,0.f);std::fill_n(r,n,0.f);};
        if(failed||!p||n<1||n>MaxBlock||p->phase!=1){mute();return;}
        p->automationCount=0;p->loopEnd=loopEnd;p->loopStart=loopStart;p->seconds=seconds;
        auto transfer=[&](uint32_t id,const auto&pts){if(!pts.empty()&&p->automationCount<64)p->automation[p->automationCount++]={id,automationAt(pts,beat)};};
        if(lanes)for(auto&lane:*lanes)if(lane.enabled)transfer(lane.parameter,lane.points);
        if(automation)transfer(parameter,*automation);
        p->frames=n;p->beat=beat;p->bpm=bpm;p->playing=playing;p->n=std::min(count,MaxBlockEvents);p->m=pending;
        if(p->n)std::copy_n(notes,p->n,p->notes);std::copy_n(midiBuffer,pending,p->midi);pending=0;
        std::copy_n(l,n,p->l);std::copy_n(r,n,p->r);
        if(sl&&sr){std::copy_n(sl,n,p->sl);std::copy_n(sr,n,p->sr);}else{std::fill_n(p->sl,n,0.f);std::fill_n(p->sr,n,0.f);}
        p->phase.store(2,std::memory_order_release);
#ifdef _WIN32
        SetEvent(wake);
#endif
        auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(5+int(1500*n/rate));
        while(p->phase.load(std::memory_order_acquire)==2){
            if(std::chrono::steady_clock::now()>deadline){mute();return;}
            std::this_thread::yield();
        }
        if(p->phase!=1){mute();return;}
        std::copy_n(p->l,n,l);std::copy_n(p->r,n,r);
    }
    ~PluginBridge(){
        if(mem.page)mem.page->phase=3;
#ifdef _WIN32
        if(wake){SetEvent(wake);CloseHandle(wake);}
        if(worker){if(WaitForSingleObject(worker,500)==WAIT_TIMEOUT)TerminateProcess(worker,1);CloseHandle(worker);}
#else
        if(worker>0){for(int i=0;i<100;i++){if(waitpid(worker,nullptr,WNOHANG)!=0){worker=0;break;}usleep(5000);}
            if(worker>0){kill(worker,SIGKILL);waitpid(worker,nullptr,0);}}
#endif
        mem.close();
        if(!directory.empty()){std::error_code ec;for(auto name:{"block","config.json","result.json"})fs::remove(directory/name,ec);fs::remove(directory,ec);}
    }
};
inline int runBridgeWorker(const fs::path&dir){
    BridgeMemory mapping;
    try{
        mapping.open(dir/"block",false);auto*p=mapping.page;
        Json cfg;std::ifstream(dir/"config.json")>>cfg;
        auto parent=cfg.at("parent").get<unsigned>();
#ifdef _WIN32
        HANDLE host=OpenProcess(SYNCHRONIZE,FALSE,parent);if(!host)return 3;
        auto eventName=L"Local\\"+dir.filename().wstring();
        HANDLE wake=OpenEventW(SYNCHRONIZE,FALSE,eventName.c_str());if(!wake){CloseHandle(host);return 3;}
        HANDLE signals[]={wake,host};
#else
        if((unsigned)getppid()!=parent)return 3;
#endif
        Plugin plug;std::string error;auto file=fs::u8path(cfg.at("module").get<std::string>());
        if(!file.is_absolute()||!plug.load(file,p->rate,error)||plug.native||plug.unit||plug.araActive())throw std::runtime_error("Invalid worker module");
        if(!cfg.at("state").is_null())plug.restore(cfg.at("state"));
        {std::ofstream out(dir/"result.json");out<<Json{{"name",plug.info.name},{"vendor",plug.info.vendor},{"instrument",plug.instrument()},{"latency",plug.latency()}}.dump();}
        p->phase=1;int idle=0;
        for(;;){
            int phase=p->phase.load(std::memory_order_acquire);if(phase==3||phase==4)break;
            if(phase==2){
                int frames=p->frames,count=p->n,m=p->m;if(frames<1||frames>MaxBlock||count<0||count>MaxBlockEvents||m<0||m>1024)break;
                for(int i=0;i<m;i++)plug.midiMessage(p->midi[i]);
                int params=p->automationCount;if(params<0||params>64)break;
                for(int k=0;k<params;k++)plug.setParameter(p->automation[k].id,p->automation[k].value);
                plug.process(p->l,p->r,frames,p->notes,count,p->beat,p->bpm,p->playing,nullptr,0,p->sl,p->sr,nullptr,p->loopEnd,p->loopStart,p->seconds);
                int busy=2;if(!p->phase.compare_exchange_strong(busy,1))break;
            }else{
#ifdef _WIN32
                if(WaitForMultipleObjects(2,signals,FALSE,INFINITE)!=WAIT_OBJECT_0)break;
#else
                if((++idle%400)==0&&(unsigned)getppid()!=parent)break;
                std::this_thread::sleep_for(std::chrono::microseconds(80));
#endif
            }
        }
#ifdef _WIN32
        CloseHandle(wake);CloseHandle(host);
#endif
        return 0;
    }catch(...){if(mapping.page)mapping.page->phase=4;return 1;}
}
}
