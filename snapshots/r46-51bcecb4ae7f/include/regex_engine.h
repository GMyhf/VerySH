#pragma once
#ifndef PCRE2_CODE_UNIT_WIDTH
#define PCRE2_CODE_UNIT_WIDTH 8
#endif
#include <pcre2.h>
#include <climits>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
namespace verysh_regex {
inline std::string message(int error){PCRE2_UCHAR data[256];int n=pcre2_get_error_message(error,data,sizeof(data));return n>=0?std::string((char*)data,n):"PCRE2 error "+std::to_string(error);}
struct Pattern {
    pcre2_code* code=nullptr;bool jit=false;
    explicit Pattern(const std::string& text){
        if(text.size()>1024*1024)throw std::runtime_error("Regex pattern exceeds one MiB");
        int error;PCRE2_SIZE offset;code=pcre2_compile((PCRE2_SPTR)text.data(),text.size(),PCRE2_UTF|PCRE2_UCP,&error,&offset,nullptr);
        if(!code)throw std::runtime_error("Regex pattern at byte "+std::to_string(offset)+": "+message(error));
        jit=pcre2_jit_compile(code,PCRE2_JIT_COMPLETE)==0;
    }
    ~Pattern(){if(code)pcre2_code_free(code);}
};
inline std::shared_ptr<Pattern> compile(const std::string& pattern){
    thread_local std::unordered_map<std::string,std::shared_ptr<Pattern>> cache;
    auto found=cache.find(pattern);if(found!=cache.end())return found->second;
    auto result=std::make_shared<Pattern>(pattern);if(cache.size()>=64)cache.clear();cache.emplace(pattern,result);return result;
}
struct Match {
    pcre2_match_data* data;explicit Match(pcre2_code* code):data(pcre2_match_data_create_from_pattern(code,nullptr)){if(!data)throw std::bad_alloc();}
    ~Match(){pcre2_match_data_free(data);}
};
inline int count(const std::string& pattern,const std::string& text){
    auto compiled=compile(pattern);Match match(compiled->code);PCRE2_SIZE start=0;unsigned options=0;int result=0;bool validated=false;
    while(start<=text.size()){
        int status=pcre2_match(compiled->code,(PCRE2_SPTR)text.data(),text.size(),start,options|(validated?PCRE2_NO_UTF_CHECK:0),match.data,nullptr);
        if(status>=0||status==PCRE2_ERROR_NOMATCH)validated=true;
        if(status==PCRE2_ERROR_NOMATCH){
            if(!options||start>=text.size())break;
            ++start;while(start<text.size()&&((unsigned char)text[start]&0xc0)==0x80)++start;options=0;continue;
        }
        if(status<0)throw std::runtime_error("Regex match: "+message(status));
        if(result==INT_MAX)throw std::runtime_error("Regex match count exceeds Int");++result;
        auto* positions=pcre2_get_ovector_pointer(match.data);start=positions[1];options=positions[0]==positions[1]?PCRE2_NOTEMPTY_ATSTART|PCRE2_ANCHORED:0;
    }return result;
}
inline std::string replace(const std::string& pattern,const std::string& replacement,const std::string& text){
    if(text.size()>64*1024*1024-256)throw std::runtime_error("Regex input exceeds replacement limit");
    auto compiled=compile(pattern);std::string output(text.size()+256,'\0');PCRE2_SIZE size=output.size();
    auto execute=[&](){return pcre2_substitute(compiled->code,(PCRE2_SPTR)text.data(),text.size(),0,PCRE2_SUBSTITUTE_GLOBAL|PCRE2_SUBSTITUTE_EXTENDED|PCRE2_SUBSTITUTE_OVERFLOW_LENGTH,nullptr,nullptr,(PCRE2_SPTR)replacement.data(),replacement.size(),(PCRE2_UCHAR*)output.data(),&size);};
    int status=execute();if(status==PCRE2_ERROR_NOMEMORY){if(size>64*1024*1024)throw std::runtime_error("Regex replacement exceeds 64 MiB");output.resize(size);size=output.size();status=execute();}
    if(status<0)throw std::runtime_error("Regex replacement: "+message(status));output.resize(size);return output;
}
inline std::string version(){PCRE2_UCHAR value[64];pcre2_config(PCRE2_CONFIG_VERSION,value);return (char*)value;}
inline bool has_jit(){int value=0;pcre2_config(PCRE2_CONFIG_JIT,&value);return value!=0;}
}
