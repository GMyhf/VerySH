#include "../../include/plugin.h"
#include <map>
#include <iostream>
#include <stdexcept>
static std::map<std::string,Func> exports;
static void __cdecl register_function(std::string name,std::string,Func function){exports[name]=function;}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    for(int pass=0;pass<2;++pass){
        HMODULE library=LoadLibraryExA(argv[1],NULL,LOAD_WITH_ALTERED_SEARCH_PATH);if(!library)return 3;
        auto initialize=reinterpret_cast<Initfunc>(GetProcAddress(library,"dllinit"));auto cleanup=reinterpret_cast<Func>(GetProcAddress(library,"Eeg"));if(!initialize||!cleanup)return 4;
        exports.clear();initialize(register_function);int n=2,total=0;void* args[]={&n};exports.at("Add")(args,&total);if(total!=2)return 5;
        bool caught=false;try{int value;exports.at("Fail")(NULL,&value);}catch(const std::exception& e){caught=std::string(e.what()).find("zero")!=std::string::npos;}
        if(!caught)return 6;n=3;exports.at("Add")(args,&total);if(total!=5)return 7;
        bool result;cleanup(NULL,&result);exports.clear();if(!FreeLibrary(library))return 8;
    }
    std::cout<<"DLL recovery and reload passed\n";return 0;
}
