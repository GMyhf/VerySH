#ifndef VERYSH_REPL_EDITOR_H
#define VERYSH_REPL_EDITOR_H
#include "../include/platform.h"
#ifdef _WIN32
#include <algorithm>
#include <string>
#include <stdexcept>
#include <vector>

// Console-only editor. Redirected input continues through io.TryReadLine so
// language input and REPL input never compete for a buffered pipe.
class ReplEditor {
    HANDLE input,output;
    std::wstring path;
    std::vector<std::wstring> history;
    static std::wstring wide(const std::string& s,UINT cp){
        int n=MultiByteToWideChar(cp,0,s.data(),(int)s.size(),NULL,0);std::wstring r(n,L' ');
        if(n)MultiByteToWideChar(cp,0,s.data(),(int)s.size(),&r[0],n);return r;
    }
    static std::string bytes(const std::wstring& s,UINT cp){
        BOOL lost=FALSE;BOOL* check=cp==CP_UTF8?NULL:&lost;DWORD flags=cp==CP_UTF8?0:WC_NO_BEST_FIT_CHARS;
        int n=WideCharToMultiByte(cp,flags,s.data(),(int)s.size(),NULL,0,NULL,check);std::string r(n,' ');
        if(n)WideCharToMultiByte(cp,flags,s.data(),(int)s.size(),&r[0],n,NULL,check);
        if(lost)throw std::runtime_error("Input contains characters outside UTF-8");return r;
    }
    static std::wstring env(const wchar_t* name){DWORD n=GetEnvironmentVariableW(name,NULL,0);if(!n)return L"";std::vector<wchar_t> s(n);GetEnvironmentVariableW(name,&s[0],n);return &s[0];}
    void write(const std::wstring& s){DWORD n;WriteConsoleW(output,s.data(),(DWORD)s.size(),&n,NULL);}
    void save(){
        if(path.empty())return;std::wstring all;for(const auto& line:history)all+=line+L"\n";std::string data=bytes(all,CP_UTF8);
        HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f==INVALID_HANDLE_VALUE)return;DWORD n;WriteFile(f,data.data(),(DWORD)data.size(),&n,NULL);CloseHandle(f);
    }
    // Match the Windows console's usual full-width CJK cell layout.
    static int width(wchar_t c){return (c>=0x1100&&(c<=0x115f||c==0x2329||c==0x232a||(c>=0x2e80&&c<=0xa4cf)||(c>=0xac00&&c<=0xd7a3)||(c>=0xf900&&c<=0xfaff)||(c>=0xfe10&&c<=0xfe6f)||(c>=0xff01&&c<=0xff60)||(c>=0xffe0&&c<=0xffe6)))?2:1;}
    static int cells(const std::wstring& s,size_t a,size_t b){int n=0;while(a<b)n+=width(s[a++]);return n;}
    static bool word(wchar_t c){return c>=128||(c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'_'||c==L':'||c==L'.'||c==L'-';}
public:
    explicit ReplEditor(bool enabled):input(GetStdHandle(STD_INPUT_HANDLE)),output(GetStdHandle(STD_OUTPUT_HANDLE)){
        if(!enabled)return;
        path=env(L"VERYSH_REPL_HISTORY");if(path==L"-"){path.clear();return;}
        if(path.empty()){path=env(L"LOCALAPPDATA");if(path.empty())return;path+=L"\\VerySh";CreateDirectoryW(path.c_str(),NULL);path+=L"\\repl_history.txt";}
        HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f==INVALID_HANDLE_VALUE)return;DWORD size=GetFileSize(f,NULL),n=0;
        if(size<=2*1024*1024){std::string data(size,' ');if(!size||ReadFile(f,&data[0],size,&n,NULL)){data.resize(n);std::wstring all=wide(data,CP_UTF8);size_t a=0,b;while((b=all.find(L'\n',a))!=std::wstring::npos){std::wstring line=all.substr(a,b-a);if(!line.empty()&&line.back()==L'\r')line.pop_back();if(!line.empty()&&line.size()<=16384)history.push_back(line);a=b+1;}}}
        CloseHandle(f);if(history.size()>500)history.erase(history.begin(),history.end()-500);
    }
    void clear(){history.clear();save();}
    void show(){for(size_t i=0;i<history.size();++i)write(std::to_wstring(i+1)+L"  "+history[i]+L"\r\n");}
    bool read(const std::string& prompt,const std::vector<std::string>& names,std::string& result){
        DWORD mode;if(!GetConsoleMode(input,&mode))return false;
        struct Restore {HANDLE h;DWORD mode;~Restore(){SetConsoleMode(h,mode);}} restore={input,mode};
        if(!SetConsoleMode(input,(mode&~(ENABLE_LINE_INPUT|ENABLE_ECHO_INPUT|ENABLE_PROCESSED_INPUT|ENABLE_QUICK_EDIT_MODE))|ENABLE_EXTENDED_FLAGS))return false;
        CONSOLE_SCREEN_BUFFER_INFO info;if(!GetConsoleScreenBufferInfo(output,&info))return false;COORD anchor=info.dwCursorPosition;
        const std::wstring label=wide(prompt,CP_UTF8);std::wstring line,draft;size_t cursor=0,start=0,index=history.size();bool tabbed=false;
        auto redraw=[&](){
            GetConsoleScreenBufferInfo(output,&info);anchor.Y=info.dwCursorPosition.Y;
            int available=std::max(1,(int)info.dwSize.X-anchor.X-(int)label.size()-1);
            start=std::min(start,cursor);while(start<cursor&&cells(line,start,cursor)>available)++start;
            size_t end=start;int used=0;while(end<line.size()&&used+width(line[end])<=available)used+=width(line[end++]);
            DWORD n;FillConsoleOutputCharacterW(output,L' ',info.dwSize.X-anchor.X,anchor,&n);SetConsoleCursorPosition(output,anchor);write(label+line.substr(start,end-start));
            COORD pos=anchor;pos.X+=(SHORT)(label.size()+cells(line,start,cursor));SetConsoleCursorPosition(output,pos);
        };
        redraw();
        for(;;){INPUT_RECORD event;DWORD count;if(!ReadConsoleInputW(input,&event,1,&count)||!count)return false;if(event.EventType!=KEY_EVENT||!event.Event.KeyEvent.bKeyDown)continue;
            KEY_EVENT_RECORD k=event.Event.KeyEvent;bool control=(k.dwControlKeyState&(LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED))!=0;
            if(k.wVirtualKeyCode==VK_RETURN){write(L"\r\n");result=bytes(line,CP_UTF8);if(!line.empty()&&(history.empty()||history.back()!=line)){history.push_back(line);if(history.size()>500)history.erase(history.begin());save();}return true;}
            if(control&&(k.wVirtualKeyCode=='D'||k.wVirtualKeyCode=='Z')&&line.empty()){write(L"\r\n");return false;}
            if(control&&k.wVirtualKeyCode=='C'){write(L"^C\r\n");result=":abort";return true;}
            if(k.wVirtualKeyCode==VK_TAB){
                size_t begin=cursor;while(begin&&word(line[begin-1]))--begin;std::wstring prefix=line.substr(begin,cursor-begin);std::vector<std::wstring> matches;
                // Strings are literal text, not completion targets ($ escapes).
                bool quoted=false;for(size_t i=0;i<begin;++i){if(line[i]==L'$')++i;else if(line[i]==L'"')quoted=!quoted;}
                if(!prefix.empty()&&!quoted)for(const auto& name:names){std::wstring w=wide(name,CP_UTF8);if(w.compare(0,prefix.size(),prefix)==0)matches.push_back(w);}
                std::sort(matches.begin(),matches.end());matches.erase(std::unique(matches.begin(),matches.end()),matches.end());
                if(!matches.empty()){
                    std::wstring common=matches[0];for(const auto& m:matches){size_t i=0;while(i<common.size()&&i<m.size()&&common[i]==m[i])++i;common.resize(i);}
                    if(common.size()>prefix.size()){line.replace(begin,cursor-begin,common);cursor=begin+common.size();}
                    else if(tabbed&&matches.size()>1){write(L"\r\n");for(size_t i=0;i<std::min((size_t)20,matches.size());++i)write(matches[i]+L"  ");if(matches.size()>20)write(L"... ("+std::to_wstring(matches.size())+L" matches)");write(L"\r\n");GetConsoleScreenBufferInfo(output,&info);anchor=info.dwCursorPosition;}
                }
                tabbed=true;redraw();continue;
            }
            tabbed=false;
            for(WORD repeat=0;repeat<std::max((WORD)1,k.wRepeatCount);++repeat){
                switch(k.wVirtualKeyCode){
                case VK_UP:if(index){if(index==history.size())draft=line;line=history[--index];cursor=line.size();start=0;}break;
                case VK_DOWN:if(index<history.size()){++index;line=index==history.size()?draft:history[index];cursor=line.size();start=0;}break;
                case VK_LEFT:if(cursor)--cursor;break;
                case VK_RIGHT:if(cursor<line.size())++cursor;break;
                case VK_HOME:cursor=0;break;
                case VK_END:cursor=line.size();break;
                case VK_BACK:if(cursor)line.erase(--cursor,1);break;
                case VK_DELETE:if(cursor<line.size())line.erase(cursor,1);break;
                case VK_ESCAPE:line.clear();cursor=start=0;break;
                default:if(control&&k.wVirtualKeyCode=='U'){line.clear();cursor=start=0;}
                    else if(k.uChar.UnicodeChar>=32&&line.size()<16384){line.insert(cursor++,1,k.uChar.UnicodeChar);}break;
                }
            }
            redraw();
        }
    }
};
#else
#include "repl_posix.h"
#endif
#endif
