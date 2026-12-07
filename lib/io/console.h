#ifndef VERYSH_CONSOLE_H
#define VERYSH_CONSOLE_H
#include "../../include/plugin.h"
#include "channels.h"
#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <poll.h>
inline int _getch(){termios old;if(tcgetattr(STDIN_FILENO,&old))throw std::runtime_error("GetKey requires an interactive console");auto raw=old;raw.c_lflag&=~(ICANON|ECHO);tcsetattr(STDIN_FILENO,TCSANOW,&raw);struct Restore{termios mode;~Restore(){tcsetattr(STDIN_FILENO,TCSANOW,&mode);}}restore{old};unsigned char c;ssize_t n;do{n=read(STDIN_FILENO,&c,1);}while(n<0&&errno==EINTR);return n==1?c:-1;}
inline int _kbhit(){pollfd p{STDIN_FILENO,POLLIN,0};return poll(&p,1,0)>0;}
#endif
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace VeryShConsole {
inline bool token(std::string& text){output().flush();return bool(input()>>text);}
enum ReadStatus {ReadOk,ReadEnd,ReadInvalid};
template<class T> ReadStatus number(T& value){
    std::string text;if(!token(text))return ReadEnd;
    std::istringstream in(text);T parsed;char extra;
    if(!(in>>parsed)||(in>>extra))return ReadInvalid;value=parsed;return ReadOk;
}
template<class T> bool __cdecl read_number(void*[],void* result){
    T value;ReadStatus status=number(value);if(status!=ReadOk)throw std::runtime_error(status==ReadEnd?"Console input reached EOF":"Invalid console numeric token");
    *static_cast<T*>(result)=value;return false;
}
template<class T> bool __cdecl try_number(void* a[],void* result){T value;bool ok=number(value)==ReadOk;if(ok)*static_cast<T*>(a[0])=value;*static_cast<bool*>(result)=ok;return false;}
inline bool __cdecl read_line(void*[],void* result){output().flush();if(!std::getline(input(),*static_cast<std::string*>(result)))throw std::runtime_error("Console input reached EOF");return false;}
inline bool __cdecl try_line(void* a[],void* result){output().flush();std::string text;bool ok=bool(std::getline(input(),text));if(ok)*static_cast<std::string*>(a[0])=text;*static_cast<bool*>(result)=ok;return false;}
inline bool __cdecl read_token(void*[],void* result){if(!token(*static_cast<std::string*>(result)))throw std::runtime_error("Console input reached EOF");return false;}
inline bool __cdecl read_char(void*[],void* result){output().flush();char c;if(!input().get(c))throw std::runtime_error("Console input reached EOF");*static_cast<signed char*>(result)=(signed char)c;return false;}
inline bool __cdecl try_char(void* a[],void* result){output().flush();char c;bool ok=bool(input().get(c));if(ok)*static_cast<signed char*>(a[0])=(signed char)c;*static_cast<bool*>(result)=ok;return false;}
inline bool boolean(bool& value){std::string t;if(!token(t))return false;if(t=="True"||t=="true"||t=="1")value=true;else if(t=="False"||t=="false"||t=="0")value=false;else return false;return true;}
inline bool __cdecl read_bool(void*[],void* result){if(!boolean(*static_cast<bool*>(result)))throw std::runtime_error("Expected console Bool token (True/False/1/0)");return false;}
inline bool __cdecl try_bool(void* a[],void* result){bool value;bool ok=boolean(value);if(ok)*static_cast<bool*>(a[0])=value;*static_cast<bool*>(result)=ok;return false;}
inline bool __cdecl eof(void*[],void* result){*static_cast<bool*>(result)=input().eof();return false;}
inline bool __cdecl clear(void*[],void* result){input().clear();*static_cast<bool*>(result)=false;return false;}
inline bool __cdecl discard_line(void*[],void* result){input().ignore(std::numeric_limits<std::streamsize>::max(),'\n');*static_cast<bool*>(result)=false;return false;}
inline bool __cdecl get_key(void*[],void* result){output().flush();*static_cast<int*>(result)=_getch();return false;}
inline bool __cdecl key_hit(void*[],void* result){*static_cast<bool*>(result)=_kbhit()!=0;return false;}
inline bool __cdecl echo_line(void* a[],void* result){output()<<*static_cast<std::string*>(a[0])<<'\n';*static_cast<bool*>(result)=false;return false;}
inline bool __cdecl flush(void*[],void* result){output().flush();*static_cast<bool*>(result)=false;return false;}
}
#endif
