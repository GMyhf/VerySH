#ifndef VERYSH_PLATFORM_H
#define VERYSH_PLATFORM_H
#include <string>
#include <vector>
#include <stdexcept>
#include <filesystem>
#include <chrono>
#include <thread>
#include <cstring>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <dlfcn.h>
#include <spawn.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#ifndef __APPLE__
#include <link.h>
#endif
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#define __cdecl
#define __declspec(x) __attribute__((visibility("default")))
using HMODULE=void*;
extern char** environ;
#endif
namespace vsh {
#ifdef _WIN32
inline std::wstring wide(const std::string& s){int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),(int)s.size(),nullptr,0);if(!n&&!s.empty())throw std::runtime_error("Invalid UTF-8");std::wstring r(n,0);if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),r.data(),n);return r;}
inline std::string utf8(const std::wstring& s){int n=WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0,nullptr,nullptr);std::string r(n,0);if(n)WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),r.data(),n,nullptr,nullptr);return r;}
inline std::wstring command_line(const std::vector<std::string>& args){std::wstring out;for(const auto& arg:args){if(!out.empty())out+=L' ';out+=L'"';size_t slashes=0;for(wchar_t c:wide(arg)){if(c==L'\\'){++slashes;continue;}out.append(c==L'"'?slashes*2+1:slashes,L'\\');slashes=0;out+=c;}out.append(slashes*2,L'\\');out+=L'"';}return out;}
#endif
inline std::string executable(){
#ifdef _WIN32
 wchar_t buffer[32768];DWORD n=GetModuleFileNameW(nullptr,buffer,32768);if(!n||n>=32768)throw std::runtime_error("Cannot locate runtime");return utf8(std::wstring(buffer,n));
#elif defined(__APPLE__)
 uint32_t n=0;_NSGetExecutablePath(nullptr,&n);std::vector<char> buffer(n);if(_NSGetExecutablePath(buffer.data(),&n))throw std::runtime_error("Cannot locate runtime");return std::filesystem::canonical(buffer.data()).u8string();
#else
 char buffer[32768];ssize_t n=readlink("/proc/self/exe",buffer,sizeof(buffer));if(n<0||n==(ssize_t)sizeof(buffer))throw std::runtime_error("Cannot locate runtime");return std::string(buffer,n);
#endif
}
inline const char* executable_name(){
#ifdef _WIN32
 return "vwtcc.exe";
#else
 return "vwtcc";
#endif
}
inline const char* library_suffix(){
#ifdef _WIN32
 return ".dll";
#elif defined(__APPLE__)
 return ".dylib";
#else
 return ".so";
#endif
}
inline const char* system_name(){
#ifdef _WIN32
 return "Windows";
#elif defined(__APPLE__)
 return "Darwin";
#else
 return "Linux";
#endif
}
inline const char* architecture(){
#if defined(__aarch64__) || defined(_M_ARM64)
 return "ARM64";
#else
 return sizeof(void*)==8?"X64":"X86";
#endif
}
inline uint64_t ticks(){return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
inline unsigned process_id(){
#ifdef _WIN32
 return GetCurrentProcessId();
#else
 return (unsigned)getpid();
#endif
}
inline std::string environment(const std::string& name,bool* exists=nullptr){
#ifdef _WIN32
 auto key=wide(name);SetLastError(ERROR_SUCCESS);DWORD n=GetEnvironmentVariableW(key.c_str(),nullptr,0);bool found=n||GetLastError()!=ERROR_ENVVAR_NOT_FOUND;if(exists)*exists=found;if(!n)return "";std::wstring value(n,0);DWORD length=GetEnvironmentVariableW(key.c_str(),value.data(),n);if(length>=n)throw std::runtime_error("Environment changed during read");value.resize(length);return utf8(value);
#else
 const char* p=std::getenv(name.c_str());if(exists)*exists=p!=nullptr;return p?p:"";
#endif
}
inline void environment(const std::string& name,const std::string* value){
 if(name.empty()||name.find_first_of("=\0",0,2)!=std::string::npos||(value&&value->find('\0')!=std::string::npos))throw std::runtime_error("Invalid environment variable name or value");
#ifdef _WIN32
 auto key=wide(name),text=wide(value?*value:"");if(_wputenv_s(key.c_str(),text.c_str())||!SetEnvironmentVariableW(key.c_str(),value?text.c_str():nullptr))throw std::runtime_error("Cannot update process environment");
#else
 if(value?setenv(name.c_str(),value->c_str(),1):unsetenv(name.c_str()))throw std::runtime_error("Cannot update process environment");
#endif
}
inline HMODULE open_library(const std::string& path){
#ifdef _WIN32
 return LoadLibraryExW(wide(path).c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);
#else
 return dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
#endif
}
inline void* symbol(HMODULE module,const char* name){
#ifdef _WIN32
 return reinterpret_cast<void*>(GetProcAddress(module,name));
#else
 return dlsym(module,name);
#endif
}
inline bool close_library(HMODULE module){
#ifdef _WIN32
 return FreeLibrary(module)!=0;
#else
 return dlclose(module)==0;
#endif
}
inline std::string library_error(){
#ifdef _WIN32
 return "Windows error "+std::to_string(GetLastError());
#else
 const char* error=dlerror();return error?error:"dynamic library error";
#endif
}
inline std::string address_path(const void* address){
#ifdef _WIN32
 HMODULE module=nullptr;if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(address),&module))throw std::runtime_error("Cannot locate module");wchar_t path[32768];DWORD n=GetModuleFileNameW(module,path,32768);return utf8(std::wstring(path,n));
#else
 Dl_info info={};if(!dladdr(address,&info)||!info.dli_fname)throw std::runtime_error("Cannot locate module");return std::filesystem::absolute(info.dli_fname).u8string();
#endif
}
inline HMODULE loaded_library(const std::string& name){
#ifdef _WIN32
 HMODULE found=GetModuleHandleW(wide(name).c_str());if(!found)return nullptr;wchar_t path[32768];DWORD n=GetModuleFileNameW(found,path,32768);return n&&n<32768?LoadLibraryW(path):nullptr;
#elif defined(__APPLE__)
 for(uint32_t i=0;i<_dyld_image_count();++i){const char* path=_dyld_get_image_name(i);if(path&&std::filesystem::path(path).filename()==name)return dlopen(path,RTLD_NOW|RTLD_NOLOAD);}return nullptr;
#else
 struct Search{const std::string& name;std::string path;}search{name,{}};
 dl_iterate_phdr([](dl_phdr_info* info,size_t,void* data){auto& search=*static_cast<Search*>(data);if(info->dlpi_name&&std::filesystem::path(info->dlpi_name).filename()==search.name){search.path=info->dlpi_name;return 1;}return 0;},&search);
 return search.path.empty()?nullptr:dlopen(search.path.c_str(),RTLD_NOW|RTLD_NOLOAD);
#endif
}
inline int run_process(const std::vector<std::string>& args){
 if(args.empty())throw std::runtime_error("Missing process executable");
#ifdef _WIN32
 static HANDLE family=[](){HANDLE job=CreateJobObjectW(nullptr,nullptr);JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={};limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;if(!job||!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits))||!AssignProcessToJobObject(job,GetCurrentProcess())){if(job)CloseHandle(job);throw std::runtime_error("Cannot supervise process family");}return job;}();(void)family;
 auto command=command_line(args);STARTUPINFOW si={};si.cb=sizeof(si);PROCESS_INFORMATION pi={};if(!CreateProcessW(nullptr,command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))throw std::runtime_error("Cannot start "+args[0]);CloseHandle(pi.hThread);WaitForSingleObject(pi.hProcess,INFINITE);DWORD status=1;GetExitCodeProcess(pi.hProcess,&status);CloseHandle(pi.hProcess);return (int)status;
#else
 std::vector<char*> argv;for(const auto& s:args)argv.push_back(const_cast<char*>(s.c_str()));argv.push_back(nullptr);pid_t pid;int error=posix_spawnp(&pid,args[0].c_str(),nullptr,nullptr,argv.data(),environ);if(error)throw std::runtime_error("Cannot start "+args[0]+": "+std::strerror(error));int status;while(waitpid(pid,&status,0)<0){if(errno!=EINTR)throw std::runtime_error("Cannot wait for process");}return WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status);
#endif
}
}
#endif
