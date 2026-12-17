#pragma once
#include <spawn.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <filesystem>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <stdexcept>
extern char**environ;
namespace pluto::mac {
// Every worker has its own process group. Cancellation kills only that worker.
class ChildProcess{
    pid_t pid=-1;bool finished=false;int code=-1;
public:~ChildProcess(){cancel();}ChildProcess()=default;ChildProcess(const ChildProcess&)=delete;
    void start(const std::vector<std::string>&args,const std::filesystem::path&log){if(args.empty())throw std::runtime_error("Empty worker command");posix_spawn_file_actions_t actions;posix_spawn_file_actions_init(&actions);posix_spawn_file_actions_addopen(&actions,STDIN_FILENO,"/dev/null",O_RDONLY,0);posix_spawn_file_actions_addopen(&actions,STDERR_FILENO,log.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0600);posix_spawn_file_actions_adddup2(&actions,STDERR_FILENO,STDOUT_FILENO);posix_spawnattr_t attr;posix_spawnattr_init(&attr);posix_spawnattr_setflags(&attr,POSIX_SPAWN_SETPGROUP);posix_spawnattr_setpgroup(&attr,0);std::vector<char*>argv;for(auto&s:args)argv.push_back(const_cast<char*>(s.c_str()));argv.push_back(nullptr);int status=posix_spawn(&pid,args[0].c_str(),&actions,&attr,argv.data(),environ);posix_spawnattr_destroy(&attr);posix_spawn_file_actions_destroy(&actions);if(status){pid=-1;throw std::runtime_error("Cannot start worker: "+std::to_string(status));}}
    bool wait(int ms){if(finished)return true;if(pid<0)throw std::runtime_error("Worker was not started");int status=0;auto end=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms);do{auto result=waitpid(pid,&status,WNOHANG);if(result==pid){finished=true;code=WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status);return true;}if(result<0)throw std::runtime_error("Cannot wait for worker");if(ms<=0)break;std::this_thread::sleep_for(std::chrono::milliseconds(2));}while(std::chrono::steady_clock::now()<end);return false;}
    int exitCode()const{return code;}void cancel(){if(pid>0&&!finished){kill(-pid,SIGKILL);int status=0;while(waitpid(pid,&status,0)<0&&errno==EINTR){}finished=true;code=137;}}
};
}
