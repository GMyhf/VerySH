#include <termios.h>
#include <poll.h>
#include <fstream>
#include <algorithm>
#include <cwchar>
#include <clocale>
// Only terminal editing is platform-specific. REPL parsing, definitions,
// completion names and persistent runtime state remain in repl.cpp/native.cpp.
class ReplEditor {
 std::vector<std::string> history;std::filesystem::path path;
 static bool continuation(unsigned char c){return (c&0xc0)==0x80;}
 static size_t previous(const std::string& s,size_t p){if(p)--p;while(p&&continuation(s[p]))--p;return p;}
 static size_t next(const std::string& s,size_t p){if(p<s.size())++p;while(p<s.size()&&continuation(s[p]))++p;return p;}
 static int cells(const std::string& s){int result=0;std::mbstate_t state{};for(size_t at=0;at<s.size();){wchar_t c;size_t n=std::mbrtowc(&c,s.data()+at,s.size()-at,&state);if(n==(size_t)-1||n==(size_t)-2){++at;++result;state={};}else{at+=std::max<size_t>(1,n);result+=std::max(0,wcwidth(c));}}return result;}
 void save(){if(path.empty())return;std::error_code e;std::filesystem::create_directories(path.parent_path(),e);std::ofstream out(path);if(!out)return;for(const auto& line:history)out<<line<<'\n';out.close();std::filesystem::permissions(path,std::filesystem::perms::owner_read|std::filesystem::perms::owner_write,std::filesystem::perm_options::replace,e);}
public:
 explicit ReplEditor(bool enabled){if(!enabled)return;std::setlocale(LC_CTYPE,"");auto configured=vsh::environment("VERYSH_REPL_HISTORY");if(configured=="-")return;if(!configured.empty())path=std::filesystem::u8path(configured);else{auto base=vsh::environment("XDG_STATE_HOME");if(base.empty())base=vsh::environment("HOME")+"/.local/state";path=std::filesystem::u8path(base)/"verysh/repl_history.txt";}std::ifstream in(path);std::string line;while(std::getline(in,line))if(!line.empty()&&line.size()<=16384)history.push_back(line);if(history.size()>500)history.erase(history.begin(),history.end()-500);}
 void clear(){history.clear();save();}
 void show(){for(size_t i=0;i<history.size();++i)std::cout<<i+1<<"  "<<history[i]<<'\n';}
 bool read(const std::string& prompt,const std::vector<std::string>& names,std::string& result){
  termios old;if(tcgetattr(STDIN_FILENO,&old))return false;auto raw=old;raw.c_lflag&=~(ICANON|ECHO|ISIG);raw.c_cc[VMIN]=1;raw.c_cc[VTIME]=0;if(tcsetattr(STDIN_FILENO,TCSANOW,&raw))return false;struct Restore{termios t;~Restore(){tcsetattr(STDIN_FILENO,TCSANOW,&t);}}restore{old};std::string line,draft;size_t cursor=0,index=history.size();bool tabbed=false;
  auto draw=[&]{std::cout<<"\r\033[2K"<<prompt<<line;int back=cells(line.substr(cursor));if(back)std::cout<<"\033["<<back<<'D';std::cout.flush();};draw();
  for(;;){unsigned char c;ssize_t n=::read(STDIN_FILENO,&c,1);if(n<0&&errno==EINTR)continue;if(n!=1)return false;
   if(c=='\n'||c=='\r'){std::cout<<"\r\n";result=line;if(!line.empty()&&(history.empty()||history.back()!=line)){history.push_back(line);if(history.size()>500)history.erase(history.begin());save();}return true;}
   if(c==3){std::cout<<"^C\r\n";result=":abort";return true;}
   if(c==4&&line.empty()){std::cout<<"\r\n";return false;}
   if(c==27){char sequence[2];pollfd p{STDIN_FILENO,POLLIN,0};if(poll(&p,1,50)<=0)continue;if(::read(STDIN_FILENO,sequence,1)!=1||sequence[0]!='[')continue;if(::read(STDIN_FILENO,sequence+1,1)!=1)continue;switch(sequence[1]){case 'A':if(index){if(index==history.size())draft=line;line=history[--index];cursor=line.size();}break;case 'B':if(index<history.size()){++index;line=index==history.size()?draft:history[index];cursor=line.size();}break;case 'D':cursor=previous(line,cursor);break;case 'C':cursor=next(line,cursor);break;case 'H':cursor=0;break;case 'F':cursor=line.size();break;case '3':{char end;if(::read(STDIN_FILENO,&end,1)==1&&end=='~'&&cursor<line.size())line.erase(cursor,next(line,cursor)-cursor);break;}}}
   else if(c==127||c==8){size_t at=previous(line,cursor);line.erase(at,cursor-at);cursor=at;}
   else if(c==1)cursor=0;else if(c==5)cursor=line.size();
   else if(c=='\t'){
    size_t start=cursor;auto word=[](unsigned char c){return c>=128||std::isalnum(c)||c=='_'||c==':'||c=='-';};while(start&&word(line[start-1]))--start;auto prefix=line.substr(start,cursor-start);bool quote=false;for(size_t i=0;i<start;++i){if(line[i]=='$')++i;else if(line[i]=='"')quote=!quote;}std::vector<std::string> matches;if(!quote&&!prefix.empty())for(const auto& name:names)if(name.compare(0,prefix.size(),prefix)==0)matches.push_back(name);std::sort(matches.begin(),matches.end());matches.erase(std::unique(matches.begin(),matches.end()),matches.end());if(!matches.empty()){auto common=matches[0];for(const auto& m:matches){size_t i=0;while(i<common.size()&&i<m.size()&&common[i]==m[i])++i;common.resize(i);}while(!common.empty()&&common.size()<matches[0].size()&&continuation(matches[0][common.size()]))common.pop_back();if(common.size()>prefix.size()){line.replace(start,cursor-start,common);cursor=start+common.size();}else if(tabbed){std::cout<<"\r\n";for(size_t i=0;i<std::min<size_t>(20,matches.size());++i)std::cout<<matches[i]<<"  ";std::cout<<"\r\n";}}tabbed=true;draw();continue;
   }else if(c>=32){line.insert(cursor,1,(char)c);++cursor;}
   tabbed=false;draw();
  }
 }
};
