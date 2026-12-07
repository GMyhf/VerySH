#include "../third_party/json.hpp"
#include <filesystem>
static nlohmann::json SyntaxTree(const std::string& source){
    typedef char*(*Parse)(const char*);typedef void(*Free)(char*);
    struct Frontend {HMODULE dll;Parse parse;Free free;Frontend(){auto path=std::filesystem::u8path(vsh::executable()).parent_path()/(std::string("verysh_syntax")+vsh::library_suffix());dll=vsh::open_library(path.u8string());if(!dll)throw std::runtime_error("Missing Rust syntax frontend: "+path.u8string());parse=reinterpret_cast<Parse>(vsh::symbol(dll,"vsh_syntax_parse"));free=reinterpret_cast<Free>(vsh::symbol(dll,"vsh_syntax_free"));if(!parse||!free)throw std::runtime_error("Invalid syntax frontend ABI");}~Frontend(){vsh::close_library(dll);}};
    static Frontend frontend;char* text=frontend.parse(source.c_str());if(!text)throw std::runtime_error("Syntax frontend failed");std::string copy=text;frontend.free(text);return nlohmann::json::parse(copy);
}
