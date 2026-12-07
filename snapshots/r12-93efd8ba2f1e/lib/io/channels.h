#ifndef VERYSH_CONSOLE_CHANNELS_H
#define VERYSH_CONSOLE_CHANNELS_H
#include <windows.h>
#include <streambuf>
#include <istream>
#include <ostream>
#include <iostream>
#include <stdexcept>

namespace VeryShConsole {
// Keep the selected transport independently of EasyX's freopen/console changes.
// The input handle is non-inheritable and belongs to this DLL's I/O session.
class ChannelBuffer:public std::streambuf {
    HANDLE handle;
    bool pending_cr;
    char raw[4096],buffer[4097];
protected:
    int_type underflow(){
        if(gptr()<egptr())return traits_type::to_int_type(*gptr());
        for(;;){
            DWORD count=0;bool ok=ReadFile(handle,raw,sizeof(raw),&count,NULL)!=0;
            if(!ok&&GetLastError()!=ERROR_BROKEN_PIPE)throw std::runtime_error("Cannot read inherited console input");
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
    explicit ChannelBuffer(DWORD standard):handle(NULL),pending_cr(false){
        HANDLE source=GetStdHandle(standard);
        if(!source||source==INVALID_HANDLE_VALUE||!DuplicateHandle(GetCurrentProcess(),source,GetCurrentProcess(),&handle,0,FALSE,DUPLICATE_SAME_ACCESS))throw std::runtime_error("Console standard channel is unavailable");
        setg(buffer,buffer,buffer);
    }
    ChannelBuffer(const ChannelBuffer&)=delete;
    ChannelBuffer& operator=(const ChannelBuffer&)=delete;
    ~ChannelBuffer(){if(handle)CloseHandle(handle);}
};
inline std::istream& input(){struct Input {ChannelBuffer buffer;std::istream stream;Input():buffer(STD_INPUT_HANDLE),stream(&buffer){stream.exceptions(std::ios::badbit);}};static Input channel;return channel.stream;}
// Output continues to share the process CRT stream, retaining legacy ordering
// with printf/std::cout in existing plugins. The SDK adapter restores that stream.
inline std::ostream& output(){return std::cout;}
}
#endif
