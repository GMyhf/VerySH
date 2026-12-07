#pragma once
#include "../../src/objects.h"
#include <iomanip>
#include <locale>
#include <set>
#include <limits>

// Read-only access through the existing Any plugin ABI; no host values escape.
namespace VeryShFormat {
constexpr size_t MaxOutput=16*1024*1024;
inline void append(std::string& out,const std::string& text){
    if(text.size()>MaxOutput-out.size())throw std::runtime_error("格式化结果超过 16 MiB");
    out+=text;
}
inline std::string scalar(const N_Value& v){
    std::ostringstream out;out.imbue(std::locale::classic());
    switch(v.type){case 0:return "Null";case N_STRING:return v.s;case N_BOOL:return v.b?"True":"False";
    case N_CHAR:return std::string(1,(char)v.c);case N_INT:out<<v.i;break;case N_LONG:out<<v.l;break;
    case N_DOUBLE:out<<v.d;break;default:return "Null";}return out.str();
}
inline std::string quoted(const std::string& s){std::string out="& \"";for(char c:s){if(c=='\n')append(out,"$n");else if(c=='\t')append(out,"$t");else{if(c=='$'||c=='\"')append(out,"$");append(out,std::string(1,c));}}append(out,"\"");return out;}
inline std::string display(const N_Value& v,std::set<const N_Object*>& path,int depth=0){
    if(v.type<=5||v.type==N_LONG)return scalar(v);
    if(!v.object)return "Null";
    const auto& o=*v.object;
    if(!path.insert(&o).second)return "<cycle>";
    struct Pop{std::set<const N_Object*>& p;const N_Object* o;~Pop(){p.erase(o);}}pop{path,&o};
    if(depth>=16)return "<depth-limit>";
    const bool list=ContainerKind(v)==native::ListType,map=ContainerKind(v)==native::MapType;
    const auto& def=o.definition();std::string out=list?"List (":map?"Map (":def.name+" (";
    for(size_t i=0;i<o.fields.size();++i){if(map&&o.fields[i].type==0)continue;if(i>=128){append(out," ...");break;}
        // Private object fields remain private even when formatted.
        if(!list&&!map&&(i>=def.fields.size()||def.fields[i].access!=0))continue;
        append(out," ");if(map&&i%2==0)append(out,"Pair ");
        if(!list&&!map)append(out,def.fields[i].name+" ");
        append(out,o.fields[i].type==N_STRING?quoted(o.fields[i].s):display(o.fields[i],path,depth+1));
    }append(out," )");return out;
}
// Width counts Unicode scalar values, never UTF-8 bytes. Combining/emoji display
// cells depend on the font; this deliberately does not promise terminal wcwidth.
inline size_t width(const std::string& text){size_t n=0;for(unsigned char c:text)if((c&0xc0)!=0x80)++n;return n;}
inline int digits(const std::string& text,size_t& at,int limit){int value=0;while(at<text.size()&&text[at]>='0'&&text[at]<='9'){value=value*10+text[at++]-'0';if(value>limit)throw std::runtime_error("宽度、精度或索引超出限制");}return value;}
struct Spec{char align=0,type=0;bool zero=false;int width=0,precision=-1;};
inline Spec spec(const std::string& text){Spec s;size_t i=0;if(i<text.size()&&(text[i]=='<'||text[i]=='>'))s.align=text[i++];
    if(i<text.size()&&text[i]=='0'){s.zero=true;++i;}s.width=digits(text,i,10000);
    if(i<text.size()&&text[i]=='.'){++i;if(i==text.size()||text[i]<'0'||text[i]>'9')throw std::runtime_error("小数精度必须是整数，例如 .2f");s.precision=digits(text,i,100);}
    if(i<text.size())s.type=text[i++];
    if(i!=text.size()||(s.type&&s.type!='d'&&s.type!='f'&&s.type!='x'&&s.type!='X')||(s.precision>=0&&s.type!='f')||(s.zero&&(!s.width||s.align||!s.type)))throw std::runtime_error("无效格式；支持 .2f、04d、x、X、>8、<8，补零不可与对齐组合");
    return s;
}
inline std::string formatValue(const N_Value& v,const Spec& s){
    const bool integer=v.type==N_INT||v.type==N_LONG;
    if((s.type=='d'||s.type=='x'||s.type=='X')&&!integer)throw std::runtime_error("整数格式 d/x/X 需要 Int 或 Long");
    if(s.type=='f'&&!integer&&v.type!=N_DOUBLE)throw std::runtime_error("小数格式 f 需要 Int、Long 或 Double");
    std::string text;
    if(s.type){std::ostringstream out;out.imbue(std::locale::classic());const long long n=v.type==N_LONG?v.l:v.i;
        if(s.type=='f'){int precision=s.precision<0?6:s.precision;if(integer){out<<n;if(precision)out<<'.'<<std::string(precision,'0');}else out<<std::fixed<<std::setprecision(precision)<<v.d;}
        else if(s.type=='d')out<<n;
        else{if(n<0)out<<'-';const auto magnitude=n<0?0ull-static_cast<unsigned long long>(n):static_cast<unsigned long long>(n);if(s.type=='X')out<<std::uppercase;out<<std::hex<<magnitude;}
        text=out.str();
    }else{std::set<const N_Object*> seen;text=display(v,seen);}
    const size_t size=width(text);if(size<(size_t)s.width){std::string pad(s.width-size,s.zero?'0':' ');if(s.align=='<')text+=pad;else if(s.zero&&!text.empty()&&text[0]=='-')text="-"+pad+text.substr(1);else text=pad+text;}
    return text;
}
inline std::string run(const N_Value& pattern,const N_Value& values,bool named){
    const std::string function=named?"FormatMap":"Format";
    try{
        if(pattern.type!=N_STRING)throw std::runtime_error("Template 必须是 String（使用 & 开启字符串）");
        if(ContainerKind(values)!=(named?native::MapType:native::ListType)||!values.object)throw std::runtime_error(named?"Values 必须是 Map":"Values 必须是 List");
        const auto& fields=values.object->fields;const auto& input=pattern.s;std::string result;size_t automatic=0,placeholder=0;bool autoMode=false,indexMode=false;
        for(size_t i=0;i<input.size();){char c=input[i++];if(c!='{'&&c!='}'){append(result,std::string(1,c));continue;}
            if(i<input.size()&&input[i]==c){append(result,std::string(1,c));++i;continue;}
            if(c=='}')throw std::runtime_error("孤立的 }；输出花括号请写 }}");
            const size_t end=input.find('}',i);if(end==std::string::npos)throw std::runtime_error("占位符缺少右花括号 }");
            const std::string body=input.substr(i,end-i);i=end+1;++placeholder;
            try{const auto colon=body.find(':');const auto key=body.substr(0,colon);const auto format=spec(colon==std::string::npos?"":body.substr(colon+1));const N_Value* value=nullptr;
                if(named){if(key.empty()||key.find_first_of("{}")!=std::string::npos)throw std::runtime_error("命名占位符需要 Map 键，例如 {name}");
                    for(size_t k=0;k+1<fields.size();k+=2)if(fields[k].type==N_STRING&&fields[k].s==key){value=&fields[k+1];break;}
                    if(!value)throw std::runtime_error("Map 缺少键："+key);
                }else{size_t index;if(key.empty()){autoMode=true;index=automatic++;}else{indexMode=true;size_t at=0;index=digits(key,at,1000000);if(at!=key.size()||at==0)throw std::runtime_error("位置占位符只能是 {} 或从 0 开始的索引，例如 {0}");}
                    if(autoMode&&indexMode)throw std::runtime_error("不能混用 {} 与 {0} 编号方式");
                    if(index>=fields.size())throw std::runtime_error("List 缺少索引 "+std::to_string(index)+"（实际 "+std::to_string(fields.size())+" 项）");value=&fields[index];
                }append(result,formatValue(*value,format));
            }catch(const std::exception& e){throw std::runtime_error("占位符 #"+std::to_string(placeholder)+" {"+body+"}："+e.what());}
        }return result;
    }catch(const std::exception& e){throw std::runtime_error(function+"："+e.what());}
}
inline bool __cdecl positional(void* args[],void* result){*static_cast<std::string*>(result)=run(*static_cast<N_Value*>(args[0]),*static_cast<N_Value*>(args[1]),false);return false;}
inline bool __cdecl named(void* args[],void* result){*static_cast<std::string*>(result)=run(*static_cast<N_Value*>(args[0]),*static_cast<N_Value*>(args[1]),true);return false;}
}
