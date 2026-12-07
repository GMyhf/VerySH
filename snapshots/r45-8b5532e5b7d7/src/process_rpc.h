#ifndef VERYSH_PROCESS_RPC_H
#define VERYSH_PROCESS_RPC_H
#include "../include/platform.h"
#include <string>
#include <mutex>
#include "../third_party/json.hpp"
#ifdef _WIN32
class ProcessRpc {
    HANDLE input=NULL,output=NULL,process=NULL,job=NULL;std::mutex mutex;
public:
    explicit ProcessRpc(const std::vector<std::string>& args):ProcessRpc(vsh::utf8(vsh::command_line(args))){}
    ProcessRpc(const std::string& command,const std::string& cwd=""){
        SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};HANDLE child_in=NULL,child_out=NULL;
        if(!CreatePipe(&child_in,&input,&sa,0)||!CreatePipe(&output,&child_out,&sa,0))throw std::runtime_error("Cannot create worker pipes");
        SetHandleInformation(input,HANDLE_FLAG_INHERIT,0);SetHandleInformation(output,HANDLE_FLAG_INHERIT,0);
        STARTUPINFOA si={};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;si.hStdInput=child_in;si.hStdOutput=child_out;si.hStdError=GetStdHandle(STD_ERROR_HANDLE);
        PROCESS_INFORMATION pi={};std::vector<char> text(command.begin(),command.end());text.push_back(0);
        job=CreateJobObjectA(NULL,NULL);JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={};limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;if(!job||!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits))){CloseHandle(child_in);CloseHandle(child_out);CloseHandle(input);CloseHandle(output);if(job)CloseHandle(job);throw std::runtime_error("Cannot supervise Python worker");}
        BOOL ok=CreateProcessA(NULL,text.data(),NULL,NULL,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,NULL,cwd.empty()?NULL:cwd.c_str(),&si,&pi);CloseHandle(child_in);CloseHandle(child_out);
        if(!ok){CloseHandle(input);CloseHandle(output);CloseHandle(job);throw std::runtime_error("Cannot start worker: "+command);}process=pi.hProcess;if(!AssignProcessToJobObject(job,process)){TerminateProcess(process,1);CloseHandle(pi.hThread);CloseHandle(process);CloseHandle(input);CloseHandle(output);CloseHandle(job);throw std::runtime_error("Cannot supervise worker lifetime");}ResumeThread(pi.hThread);CloseHandle(pi.hThread);
    }
    ~ProcessRpc(){if(input)CloseHandle(input);if(output)CloseHandle(output);if(job)CloseHandle(job);if(process){if(WaitForSingleObject(process,1000)==WAIT_TIMEOUT){TerminateProcess(process,1);WaitForSingleObject(process,1000);}CloseHandle(process);}}
    nlohmann::json call(const nlohmann::json& request){std::lock_guard<std::mutex> lock(mutex);std::string data=request.dump()+"\n";DWORD count;
        size_t at=0;while(at<data.size()){if(!WriteFile(input,data.data()+at,(DWORD)(data.size()-at),&count,NULL)||!count)throw std::runtime_error("Worker input closed");at+=count;}
        std::string reply;char c;while(ReadFile(output,&c,1,&count,NULL)&&count){if(c=='\n')break;reply+=c;if(reply.size()>64*1024*1024)throw std::runtime_error("Worker message too large");}
        if(reply.empty())throw std::runtime_error("Worker exited without a response");auto result=nlohmann::json::parse(reply);if(!result.value("ok",false))throw std::runtime_error(result.value("error","Worker error")+"\n"+result.value("traceback",""));return result["value"];
    }
};
#else
class ProcessRpc {
    int input=-1,output=-1;pid_t process=-1;std::mutex mutex;
public:
    explicit ProcessRpc(const std::vector<std::string>& args){
        int in[2],out[2];if(pipe(in))throw std::runtime_error("Cannot create worker pipe");if(pipe(out)){close(in[0]);close(in[1]);throw std::runtime_error("Cannot create worker pipe");}
        for(int fd:{in[0],in[1],out[0],out[1]})fcntl(fd,F_SETFD,FD_CLOEXEC);
        posix_spawn_file_actions_t actions;posix_spawn_file_actions_init(&actions);posix_spawn_file_actions_adddup2(&actions,in[0],STDIN_FILENO);posix_spawn_file_actions_adddup2(&actions,out[1],STDOUT_FILENO);for(int fd:{in[0],in[1],out[0],out[1]})posix_spawn_file_actions_addclose(&actions,fd);
        posix_spawnattr_t attr;posix_spawnattr_init(&attr);
        std::vector<char*> argv;for(const auto& a:args)argv.push_back(const_cast<char*>(a.c_str()));argv.push_back(nullptr);
        int error=posix_spawnp(&process,args.at(0).c_str(),&actions,&attr,argv.data(),environ);posix_spawn_file_actions_destroy(&actions);posix_spawnattr_destroy(&attr);close(in[0]);close(out[1]);if(error){close(in[1]);close(out[0]);throw std::runtime_error("Cannot start Python worker: "+std::string(strerror(error)));}input=in[1];output=out[0];
    }
    ~ProcessRpc(){if(input>=0)close(input);if(output>=0)close(output);if(process>0){kill(process,SIGTERM);int status;while(waitpid(process,&status,0)<0&&errno==EINTR){}}}
    nlohmann::json call(const nlohmann::json& request){std::lock_guard<std::mutex> lock(mutex);std::string data=request.dump()+"\n";for(size_t p=0;p<data.size();){ssize_t n=write(input,data.data()+p,data.size()-p);if(n<0&&errno==EINTR)continue;if(n<=0)throw std::runtime_error("Python worker write failed");p+=n;}std::string reply;for(;;){char c;ssize_t n=read(output,&c,1);if(n<0&&errno==EINTR)continue;if(n<=0)throw std::runtime_error("Python worker exited");if(c=='\n')break;reply+=c;if(reply.size()>64*1024*1024)throw std::runtime_error("Python response too large");}auto result=nlohmann::json::parse(reply);if(!result.value("ok",false))throw std::runtime_error(result.value("error","Python error")+"\n"+result.value("traceback",""));return result.at("value");}
};
#endif
#endif
