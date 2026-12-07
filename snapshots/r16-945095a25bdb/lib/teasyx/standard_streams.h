#ifndef VERYSH_EASYX_STANDARD_STREAMS_H
#define VERYSH_EASYX_STANDARD_STREAMS_H
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <cstdio>
#include <iostream>

// EasyX may reopen the process CRT's stdin/stdout/stderr when it allocates or
// closes a console. Preserve the caller's descriptors and Win32 standard handles.
class StandardStreams {
    int descriptors[3],modes[3];
    FILE* streams[3];
    bool restore_one(int i){
        if(descriptors[i]<0)return true;
        FILE* file=std::freopen("NUL",i==0?"r":"w",streams[i]);if(!file)return false;
        int fd=_fileno(file);if(_dup2(descriptors[i],fd)!=0)return false;
        _setmode(fd,modes[i]);
        if(!SetStdHandle(i==0?STD_INPUT_HANDLE:i==1?STD_OUTPUT_HANDLE:STD_ERROR_HANDLE,(HANDLE)_get_osfhandle(fd)))return false;
        _close(descriptors[i]);descriptors[i]=-1;return true;
    }
public:
    StandardStreams(const StandardStreams&)=delete;
    StandardStreams& operator=(const StandardStreams&)=delete;
    StandardStreams(){
        streams[0]=stdin;streams[1]=stdout;streams[2]=stderr;
        std::cout.flush();std::cerr.flush();std::fflush(NULL);
        for(int i=0;i<3;++i){descriptors[i]=_dup(_fileno(streams[i]));modes[i]=_O_TEXT;
            if(descriptors[i]>=0){int previous=_setmode(descriptors[i],_O_BINARY);if(previous!=-1){modes[i]=previous;_setmode(descriptors[i],previous);}}}
    }
    bool restore(){bool ok=true;for(int i=0;i<3;++i)if(!restore_one(i))ok=false;std::cin.clear();std::cout.clear();std::cerr.clear();return ok;}
    ~StandardStreams(){restore();for(int i=0;i<3;++i)if(descriptors[i]>=0)_close(descriptors[i]);}
};
#endif
