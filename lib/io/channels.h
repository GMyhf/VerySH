#ifndef VERYSH_CONSOLE_CHANNELS_H
#define VERYSH_CONSOLE_CHANNELS_H
#include "../../include/platform.h"
#include <streambuf>
#include <istream>
#include <ostream>
#include <iostream>
#include <stdexcept>

namespace VeryShConsole {
// Keep the selected transport independently of EasyX's freopen/console changes.
// The input handle is non-inheritable and belongs to this DLL's I/O session.
class ChannelBuffer:public std::streambuf {
#ifdef _WIN32
    HANDLE handle;
#else
    int handle=-1;
#endif
    bool pending_cr;
    char raw[4096],buffer[4097];
protected:
    int_type underflow(){
        if(gptr()<egptr())return traits_type::to_int_type(*gptr());
        for(;;){
            size_t count=0;
#ifdef _WIN32
            DWORD got=0;bool ok=ReadFile(handle,raw,sizeof(raw),&got,NULL)!=0;count=got;if(!ok&&GetLastError()!=ERROR_BROKEN_PIPE)throw std::runtime_error("Cannot read inherited console input");
#else
            ssize_t got;do{got=read(handle,raw,sizeof(raw));}while(got<0&&errno==EINTR);if(got<0)throw std::runtime_error("Cannot read inherited console input");count=(size_t)got;
#endif
            size_t start=0,out=0;
            if(pending_cr){buffer[out++]='\r';pending_cr=false;if(count&&raw[0]=='\n'){buffer[0]='\n';start=1;}}
            for(size_t i=start;i<count;++i){
                if(raw[i]=='\r'){
                    if(i+1<count){if(raw[i+1]=='\n'){buffer[out++]='\n';++i;}else buffer[out++]='\r';}
                    else pending_cr=true;
                }else buffer[out++]=raw[i];
            }
            if(out){setg(buffer,buffer,buffer+out);return traits_type::to_int_type(*gptr());}
            if(!count)return traits_type::eof();
        }
    }
public:
    explicit ChannelBuffer(int standard):pending_cr(false){
#ifdef _WIN32
        HANDLE source=GetStdHandle((DWORD)standard);handle=nullptr;if(!source||source==INVALID_HANDLE_VALUE||!DuplicateHandle(GetCurrentProcess(),source,GetCurrentProcess(),&handle,0,FALSE,DUPLICATE_SAME_ACCESS))throw std::runtime_error("Console standard channel is unavailable");
#else
        handle=dup(standard);if(handle<0)throw std::runtime_error("Console standard channel is unavailable");fcntl(handle,F_SETFD,FD_CLOEXEC);
#endif
        setg(buffer,buffer,buffer);
    }
    ChannelBuffer(const ChannelBuffer&)=delete;
    ChannelBuffer& operator=(const ChannelBuffer&)=delete;
    ~ChannelBuffer(){
#ifdef _WIN32
if(handle)CloseHandle(handle);
#else
if(handle>=0)::close(handle);
#endif
}
};
inline std::istream& input(){struct Input {ChannelBuffer buffer;std::istream stream;Input():buffer(
#ifdef _WIN32
STD_INPUT_HANDLE
#else
STDIN_FILENO
#endif
),stream(&buffer){stream.exceptions(std::ios::badbit);}};static Input channel;return channel.stream;}
// Output continues to share the process CRT stream, retaining legacy ordering
// with printf/std::cout in existing plugins. The SDK adapter restores that stream.
inline std::ostream& output(){return std::cout;}
}
#endif
