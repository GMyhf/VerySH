#include "third_party/json.hpp"
static nlohmann::json SyntaxTree(const std::string& source){
    typedef char*(*Parse)(const char*);typedef void(*Free)(char*);
    struct Frontend {HMODULE dll;Parse parse;Free free;Frontend(){char own[32768];GetModuleFileNameA(NULL,own,sizeof(own));std::string path=own;path.resize(path.find_last_of("/\\")+1);dll=LoadLibraryA((path+"verysh_syntax.dll").c_str());if(!dll)throw std::runtime_error("Missing Rust syntax frontend: verysh_syntax.dll");parse=reinterpret_cast<Parse>(GetProcAddress(dll,"vsh_syntax_parse"));free=reinterpret_cast<Free>(GetProcAddress(dll,"vsh_syntax_free"));if(!parse||!free)throw std::runtime_error("Invalid syntax frontend ABI");}~Frontend(){FreeLibrary(dll);}};
    static Frontend frontend;char* text=frontend.parse(source.c_str());if(!text)throw std::runtime_error("Syntax frontend failed");std::string copy=text;frontend.free(text);return nlohmann::json::parse(copy);
}
