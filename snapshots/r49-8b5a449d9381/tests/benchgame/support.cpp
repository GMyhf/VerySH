#include "support.h"
#include "../../include/plugin.h"
namespace {
template<class T>T& value(void* args[],int i){return *static_cast<T*>(args[i]);}
#define BIND0(NAME,TYPE,EXPR) bool __cdecl NAME(void*[],void* out){*static_cast<TYPE*>(out)=(EXPR);return false;}
#define BIND(NAME,TYPE,EXPR) bool __cdecl NAME(void* a[],void* out){*static_cast<TYPE*>(out)=(EXPR);return false;}
BIND(Slice,std::string,Bench::slice(value<std::string>(a,0),value<int>(a,1),value<int>(a,2)))
BIND(Byte,int,Bench::byte_at(value<std::string>(a,0),value<int>(a,1)))
BIND(Upper,std::string,Bench::upper(value<std::string>(a,0)))
BIND(Lower,std::string,Bench::lower(value<std::string>(a,0)))
BIND(Less,bool,value<std::string>(a,0)<value<std::string>(a,1))
BIND(Fixed,std::string,Bench::fixed(value<double>(a,0),value<int>(a,1)))
BIND0(NextLine,std::string,Bench::next_line())
BIND0(LineEOF,bool,Bench::line_eof())
BIND0(ReadAll,std::string,Bench::read_all())
BIND(ReCount,int,Bench::re_count(value<std::string>(a,0),value<std::string>(a,1)))
BIND(ReSub,std::string,Bench::re_sub(value<std::string>(a,0),value<std::string>(a,1),value<std::string>(a,2)))
BIND(BigMul,std::string,Bench::big_mul(value<std::string>(a,0),value<int>(a,1)))
BIND(BigAdd,std::string,Bench::big_add(value<std::string>(a,0),value<std::string>(a,1)))
BIND(BigCmp,int,Bench::big_cmp(value<std::string>(a,0),value<std::string>(a,1)))
BIND(BigDiv,int,Bench::big_div(value<std::string>(a,0),value<std::string>(a,1)))
BIND0(Clock,double,Bench::clock())
bool __cdecl Report(void* a[],void*){Bench::report(value<double>(a,0));return false;}
bool __cdecl Binary(void*[],void*){Bench::binary_output();return false;}
bool __cdecl Write(void* a[],void*){std::cout<<value<std::string>(a,0);return false;}
bool __cdecl Emit(void* a[],void*){std::cout<<value<std::string>(a,0)<<'\n';return false;}
bool __cdecl WriteByte(void* a[],void*){std::cout.put((char)value<int>(a,0));return false;}
}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){
    const PluginFunction entries[]={
        {"BSlice","ssii",Slice,"Benchmark byte slice primitive."},{"BByte","isi",Byte,"Benchmark byte indexing primitive."},
        {"BUpper","ss",Upper,"ASCII upper case."},{"BLower","ss",Lower,"ASCII lower case."},{"BLess","bss",Less,"Byte lexical order."},
        {"BFixed","sdi",Fixed,"Fixed decimal formatting."},{"BNextLine","s",NextLine,"Buffered line input."},{"BLineEOF","b",LineEOF,"Line EOF."},{"BReadAll","s",ReadAll,"Buffered full input."},
        {"BReCount","iss",ReCount,"PCRE2 10.49 JIT non-overlapping match count."},{"BReSub","ssss",ReSub,"PCRE2 10.49 JIT replacement."},
        {"BBigMul","ssi",BigMul,"Decimal big integer times Int."},{"BBigAdd","sss",BigAdd,"Decimal big integer addition."},
        {"BBigCmp","iss",BigCmp,"Big integer comparison."},{"BBigDiv","iss",BigDiv,"Floor division with Int quotient."},
        {"BClock","d",Clock,"High resolution monotonic milliseconds."},{"BReport","bd",Report,"Write timing to stderr."},
        {"BWrite","bs",Write,"Buffered standard output."},{"BEmit","bs",Emit,"Buffered output line."},
        {"BBinary","b",Binary,"Binary standard streams."},{"BWriteByte","bi",WriteByte,"Write one byte."}
    };RegisterFunctions(set,entries,sizeof(entries)/sizeof(entries[0]));return false;
}
extern "C" __declspec(dllexport) void dlleffects(Seteffects set){
    for(const char* name:{"BSlice","BByte","BUpper","BLower","BLess","BFixed","BNextLine","BLineEOF","BReadAll","BReCount","BReSub","BBigMul","BBigAdd","BBigCmp","BBigDiv","BClock","BReport","BWrite","BEmit","BBinary","BWriteByte"})set(name,VSH_EFFECT_NO_HOST_CALLBACKS|VSH_EFFECT_VALUE_INPUTS_READONLY);
}
