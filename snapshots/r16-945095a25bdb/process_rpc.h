#ifndef VERYSH_PROCESS_RPC_H
#define VERYSH_PROCESS_RPC_H
#include <windows.h>
#include <string>
#include <mutex>
#include "third_party/json.hpp"
class ProcessRpc {
    HANDLE input=NULL,output=NULL,process=NULL,job=NULL;std::mutex mutex;
public:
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
#endif
