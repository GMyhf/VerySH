#include "native.h"
#include "package.h"
#include <set>
#include <cerrno>
#include <functional>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include "syntax_frontend.h"
#include "generic_checks.h"

namespace native {
bool IsPrefix(const N_Read& source){
    const size_t header=ReadHeader(source).line;
    for(size_t i=0;i<source.Size();++i){std::string t=source.First(i);if(t=="##"){i=source.StatementEnd(i)-1;continue;}
        if(t.empty()||t[0]=='#'||i==header)continue;return t=="Prefix";}
    return false;
}
namespace {
struct Token {std::string text,file;int line;bool quoted;size_t start,end;std::shared_ptr<std::string> source;};
bool identifier(const std::string& name){if(name.empty())return false;unsigned char c=name[0];if(c<128&&!std::isalpha(c)&&c!='_')return false;for(unsigned char v:name)if(v<128&&!std::isalnum(v)&&v!='_')return false;return true;}

std::vector<Token> lex(const std::string& path,const N_Read& source,std::vector<std::string>* generic_definitions=nullptr){
    std::string text;for(size_t i=0;i<source.Size();++i)text+=source.Line(i)+"\n";auto result=SyntaxTree(text);if(!result.value("ok",false))throw std::runtime_error(path+":"+result.value("error","Invalid syntax"));
    if(result.contains("generic_error"))throw std::runtime_error(path+":"+result["generic_error"].get<std::string>());
    if(generic_definitions&&result.contains("generic_definitions"))*generic_definitions=result["generic_definitions"].get<std::vector<std::string>>();
    const size_t header=ReadHeader(source).line;std::vector<Token> tokens;auto original=std::make_shared<std::string>(text);
    for(const auto& raw:result.contains("lowered_tokens")?result["lowered_tokens"]:result["tokens"]){if(raw["trivia"].get<bool>()||raw["line"].get<size_t>()==header+1)continue;Token t;t.text=raw["text"].get<std::string>();t.line=raw["line"].get<int>();t.file=path;t.source=original;t.start=raw["start"].get<size_t>();t.end=raw["end"].get<size_t>();t.quoted=raw["quoted"].get<bool>();tokens.push_back(t);}return tokens;
}
// 语义分析错误也携带与 Rust 节点相同的字节范围和稳定标识。
std::string located(const std::string& path,const std::vector<Token>& tokens,size_t at,const std::string& message){
    if(tokens.empty())return path+":1:1: "+message;
    const auto& t=tokens.at(std::min(at,tokens.size()-1));size_t column=1;
    if(t.source){size_t line=t.source->rfind('\n',t.start?t.start-1:0);size_t begin=line==std::string::npos?0:line+1;for(size_t i=begin;i<t.start;++i)if((static_cast<unsigned char>((*t.source)[i])&0xc0)!=0x80)++column;}
    std::string raw=t.source?t.source->substr(t.start,t.end-t.start):t.text;
    unsigned long long hash=14695981039346656037ull;for(unsigned char c:std::string(t.quoted?"string:":"symbol:")+raw){hash^=c;hash*=1099511628211ull;}
    std::ostringstream id;id<<std::hex<<std::setfill('0')<<std::setw(16)<<hash;
    std::string detail=message;if(detail.rfind(path+": ",0)==0)detail.erase(0,path.size()+2);
    return path+":"+std::to_string(t.line)+":"+std::to_string(column)+": "+detail+" [node "+t.text+" "+id.str()+" bytes="+std::to_string(t.start)+".."+std::to_string(t.end)+"]";
}
struct Context {
    SourceModule meta;std::set<std::string> functions,globals,types,exports;std::vector<Token> words;
};
std::string key(const std::string& path){std::string s=AbsolutePath(path);
#ifdef _WIN32
for(char& c:s)c=(char)std::tolower((unsigned char)c);
#endif
return s;}
struct Loader;
class PrefixParser {
    Loader& loader;Program& p;Context& module;std::vector<Token> tokens;size_t pos;
    std::vector<Token> debug_tokens;
    struct DebugOrigin {std::vector<Token>& stack;DebugOrigin(std::vector<Token>& s,const Token& t):stack(s){stack.push_back(t);}~DebugOrigin(){stack.pop_back();}};
    DebugSpan debug_span(const Token& t){p.debug_sources.emplace(t.file,*t.source);return {t.file,t.start,pos?tokens[pos-1].end:t.end,t.line};}
    int depth,function_depth,loop_depth,owner,generic_depth;bool in_constructor;
    std::vector<std::set<std::string> > locals;
    struct Depth {int& n;Depth(int& v):n(v){if(++n>256)throw std::runtime_error("Prefix nesting exceeds 256");}~Depth(){--n;}};
    std::string peek()const{return pos<tokens.size()?tokens[pos].text:std::string();}
    Token take(){if(pos>=tokens.size())throw std::runtime_error("Unexpected end of prefix file");return tokens[pos++];}
    void require(const std::string& word){if(take().text!=word)throw std::runtime_error("Expected "+word);}
    bool local(const std::string& n)const{for(auto i=locals.rbegin();i!=locals.rend();++i)if(i->count(n))return true;return false;}
    std::string qualify(const std::string& n)const{return module.meta.prefix+n;}
    std::string value_name(const std::string& n)const{if(!identifier(n))throw std::runtime_error("Invalid value name; use From for module access: "+n);return local(n)||module.meta.prefix.empty()||(!module.globals.count(n)&&(n=="True"||n=="False"||n=="Compile"))?n:qualify(n);}
    const Context& select_module();
    std::string foreign(int category);
    int type_id(const std::string& n)const{auto b=types.find(n);if(b!=types.end())return b->second;for(size_t i=0;i<p.object_types.size();++i)if(p.object_types[i].name==n||p.object_types[i].name==qualify(n))return (int)i+6;return 0;}
    int read_type(){std::string n=take().text;if(n=="From")n=foreign(2);else if(!identifier(n))throw std::runtime_error("Invalid type name; use From");int id=type_id(n);if(!id)throw std::runtime_error("Unknown type: "+n);return id;}
    int expr(Expr e){p.expressions.push_back(std::move(e));p.debug_expressions.push_back(debug_tokens.empty()?DebugSpan{}:debug_span(debug_tokens.back()));return (int)p.expressions.size()-1;}
    int stmt(Statement s,const Token& t){p.statements.push_back(std::move(s));p.locations.push_back(t.file);p.debug_statements.push_back(debug_span(t));return (int)p.statements.size()-1;}
    int statement();
    int body(){Token t=take();if(t.text!="(")throw std::runtime_error("Expected statement list (");return list(t);}
    int list(const Token& t){Statement s(Sequence,t.line);while(peek()!=")")s.children.push_back(statement());take();return stmt(s,t);}
    std::vector<int> arguments(){require("(");std::vector<int> out;while(peek()!=")"){if(peek()==",")throw std::runtime_error("Lists use whitespace, not commas");out.push_back(expression());}take();return out;}
    std::vector<int> indices(){require("[");std::vector<int> ids;for(;;){ids.push_back(expression());std::string s=take().text;if(s=="]")return ids;if(s!=",")throw std::runtime_error("Expected comma in indices");}}
    int reference(){if(peek()=="Member")return expression();DebugOrigin debug_origin(debug_tokens,tokens.at(pos));bool marked=peek()=="@";if(marked)take();std::string n=take().text;n=n=="From"?foreign(0):value_name(n);Expr e(marked?StringRef:Name,local(n)?1:0,n);if(peek()=="["){e.children=indices();if(!marked)e.kind=Array;}return expr(e);}
    int definition(const Token&,int,bool,bool);
    std::string token_source(size_t a,size_t b){std::string out;for(size_t i=a;i<b;++i){if(!out.empty())out+=" ";const auto& t=tokens[i];out+=t.quoted?t.source->substr(t.start,t.end-t.start):t.text;}return out;}
    void record(const std::string& name,const std::string& text);

    std::vector<int> join_arguments(std::vector<int> ids){auto a=arguments();ids.insert(ids.end(),a.begin(),a.end());return ids;}
    std::string quote_tokens(){Token open=take();if(open.text!="(")throw std::runtime_error("Code requires a list");int nesting=1;while(nesting){Token t=take();if(t.text=="("&&!t.quoted)++nesting;if(t.text==")"&&!t.quoted&&!--nesting)return open.source->substr(open.end,t.start-open.end);}return "";}


    int call(Expr e){if(e.text=="Load"){
        if(e.children.size()!=1&&e.children.size()!=2)throw std::runtime_error("Load needs one or two arguments");bool pack=initial_compile_mode;
        if(e.children.size()==2){const Expr& flag=p.expressions.at(e.children[1]);if(flag.kind!=Name||(flag.text!="True"&&flag.text!="False"&&flag.text!="Compile"))throw std::runtime_error("Load packing flag must be True, False, or Compile");pack=flag.text=="True"||(flag.text=="Compile"&&initial_compile_mode);}
        e.aux=pack?1:0;if(pack){const Expr& lib=p.expressions.at(e.children[0]);if(lib.kind!=String)throw std::runtime_error("Packed Load needs a literal library name");CollectLibrary(p,lib.text);}
    }return expr(e);}
    int expression(){Depth guard(depth);Token t=take();DebugOrigin debug_origin(debug_tokens,t);const std::string w=t.text;Expr e;
        if(t.quoted)throw std::runtime_error("String literal requires the & prefix");
        if(w=="("||w==")"||w==","||w=="]")throw std::runtime_error("Unexpected list delimiter in expression");
        if(w=="&"&&pos<tokens.size()&&tokens[pos].quoted)return expr(Expr(String,0,take().text));
        if(w=="Function"){std::string name=take().text;if(name=="From")name=foreign(1);else{if(!identifier(name)||!module.functions.count(name))throw std::runtime_error("Unknown script function: "+name);name=qualify(name);}return expr(Expr(FunctionValue,0,name));}
        if(w=="Compile"){
            e.kind=CompileValue;e.text=take().text;if(e.text!="EXE"&&e.text!="DLL")throw std::runtime_error("Compile requires EXE or DLL");e.children.push_back(expression());std::vector<std::string> keys;require("(");
            while(peek()!=")"){std::string option=take().text;if(option=="Output"){keys.push_back("output");e.children.push_back(expression());}else if(option=="Target"){std::string target=take().text;if(target!="X64"&&target!="X86")throw std::runtime_error("Target requires X64 or X86");keys.push_back("target");e.children.push_back(expr(Expr(Number,0,target=="X64"?"64":"32")));}else if(option=="Entry"){keys.push_back("entry");e.children.push_back(expr(Expr(String,0,take().text)));}else if(option=="Capture"){require("(");while(peek()!=")"){require("Pair");std::string name=take().text;if(!identifier(name))throw std::runtime_error("Capture requires a binding name");keys.push_back("capture:"+name);e.children.push_back(expression());}take();}else throw std::runtime_error("Unknown Compile option: "+option);}take();for(const auto& k:keys)e.space+=k+"\n";return expr(e);
        }
        if(w=="Native"){e.kind=ForeignCall;e.space=take().text;e.children=arguments();return expr(e);}
        if(w=="Code"){e.kind=CodeValue;e.text=quote_tokens();e.space=module.meta.path;return expr(e);}
        if(w=="ParseCode"){e.kind=ParseCodeValue;e.children.push_back(expression());e.children.push_back(expression());return expr(e);}
        if(w=="LoadArtifact"){e.kind=LoadArtifactValue;e.children.push_back(expression());return expr(e);}
        if(w=="Lambda"){
            size_t lambda_start=pos-1;bool generic_lambda=generic_depth>0;UserFunction f;f.name=qualify("__lambda_pending"+std::to_string(pos));f.type=read_type();require("(");std::set<std::string> bound;
            while(peek()!=")"){int t=read_type();std::string n=take().text;if(!identifier(n)||!bound.insert(n).second)throw std::runtime_error("Invalid lambda parameter");f.names.push_back(n);f.types.push_back(t);}take();require("(");
            e.kind=LambdaValue;e.text=f.name;while(peek()!=")"){std::string n=take().text;if(!identifier(n)||bound.count(n))throw std::runtime_error("Invalid lambda capture");bound.insert(n);f.captures.push_back(n);e.children.push_back(expr(n=="Self"&&owner?Expr(SelfValue,owner):Expr(Name,local(n)?1:0,value_name(n))));}take();
            size_t id=p.user_functions.size();p.user_functions.push_back(f);int saved_loop=loop_depth,saved_owner=owner;bool saved_ctor=in_constructor;owner=0;loop_depth=0;in_constructor=false;++function_depth;locals.push_back(bound);
            int root=body();locals.pop_back();--function_depth;loop_depth=saved_loop;owner=saved_owner;in_constructor=saved_ctor;p.user_functions[id].body=root;p.user_functions[id].owner=saved_owner;std::string raw=token_source(lambda_start,pos);unsigned long long hash=14695981039346656037ull;for(unsigned char c:raw){hash^=c;hash*=1099511628211ull;}p.user_functions[id].name=qualify(std::string(generic_lambda?"__vshg_lambda_":"__lambda_")+std::to_string(hash));p.user_functions[id].source=raw;e.text=p.user_functions[id].name;return expr(e);
        }
        if(w=="List"||w=="Map"){
            e.kind=Collection;e.aux=w=="List"?MakeList:MakeMap;
            if(w=="List")e.children=arguments();else{require("(");while(peek()!=")"){require("Pair");e.children.push_back(expression());e.children.push_back(expression());}take();}return expr(e);
        }
        static const char* ops[]={"ListGet","ListSet","ListPush","ListPop","ListSize","MapGet","MapSet","MapHas","MapRemove","MapSize","Error"};
        static const int counts[]={2,3,2,1,1,2,3,2,2,1,1};
        for(int i=0;i<11;++i)if(w==ops[i]){e.kind=Collection;e.aux=ListGet+i;for(int j=0;j<counts[i];++j)e.children.push_back(expression());return expr(e);}
        if(w=="New"){e.kind=NewObject;e.aux=read_type();if(e.aux<16)throw std::runtime_error("New requires a user Struct or Class");e.children=arguments();return expr(e);}
        if(w=="Member"){e.kind=Member;e.text=take().text;e.children.push_back(expression());return expr(e);}
        if(w=="Call"){
            e.kind=Call;e.text=take().text;if(e.text=="Value"){e.kind=ValueCall;e.children.push_back(expression());e.children=join_arguments(e.children);return expr(e);}
            if(e.text=="Member"){e.kind=MethodCall;e.text=take().text;e.children.push_back(expression());}
            else if(e.text=="From"){
                if(peek()=="From"||module.meta.imports.count(peek()))e.text=foreign(1);else{std::string name=take().text;e.kind=DynamicCall;e.text=take().text;e.children.push_back(expr(Expr(Name,local(name)?1:0,value_name(name))));}
            }
            else{if(!identifier(e.text))throw std::runtime_error("Invalid function name; use Call From for modules");e.space=module.meta.prefix;if(module.functions.count(e.text))e.text=qualify(e.text);}
            auto args=arguments();e.children.insert(e.children.end(),args.begin(),args.end());return e.kind==Call?call(e):expr(e);
        }
        if((w=="Self"||w=="Base")&&owner)return expr(Expr(w=="Self"?SelfValue:BaseValue,owner));
        if(w=="Null")return expr(Expr(NullValue));
        if(w=="IsNull"){e.kind=IsNullValue;e.children.push_back(expression());return expr(e);}
        if(w=="IsA"){e.kind=IsAValue;e.aux=read_type();if(e.aux<6)throw std::runtime_error("IsA requires an object type");e.children.push_back(expression());return expr(e);}
        if(w=="@"||w=="From"){
            e.kind=w=="@"?StringRef:Name;std::string n=w=="@"?take().text:"From";e.aux=n!="From"&&local(n)?1:0;e.text=n=="From"?foreign(0):value_name(n);
            if(peek()=="["){e.children=indices();if(w!="@")e.kind=Array;}return expr(e);
        }
        if(w=="$"||w=="!"){e.kind=w=="$"?ToString:Not;e.children.push_back(expression());return expr(e);}
        if(types.count(w)){e.kind=Cast;e.aux=types.at(w);e.children.push_back(expression());return expr(e);}
        if(w=="Random")return expr(Expr(Random));
        if(operators.count(w)){e.kind=Binary;e.aux=operators.at(w);e.children.push_back(expression());e.children.push_back(expression());return expr(e);}
        char* end=NULL;errno=0;std::strtod(w.c_str(),&end);if(!w.empty()&&end&&!*end&&!errno)return expr(Expr(Number,0,w));
        if(keywords.count(w)||w=="Return"||w=="Throw"||w=="Def"||w=="Catch"||w=="Export"||w=="Import"||w=="Scope")throw std::runtime_error("Statement keyword cannot be used as a value: "+w);
        e.kind=Name;e.aux=local(w)?1:0;e.text=value_name(w);
        if(peek()=="["){e.kind=Array;e.children=indices();}
        // An unresolved module name can denote a plugin constant, never a caller's global.
        if(!local(w)&&!module.globals.count(w)&&!module.meta.prefix.empty()&&w!="True"&&w!="False"&&w!="Compile"){e.text=w;e.space=module.meta.prefix;}
        return expr(e);
    }
public:
    PrefixParser(Loader& l,Program& program,Context& c,const N_Read& source):loader(l),p(program),module(c),tokens(c.words),pos(0),depth(0),function_depth(0),loop_depth(0),owner(0),generic_depth(0),in_constructor(false){}
    std::vector<int> parse(){std::vector<int> roots;try{require("Prefix");while(pos<tokens.size()){int root=statement();if(p.statements.at(root).name!="__generic_definition")roots.push_back(root);}}catch(const std::exception& e){throw std::runtime_error(located(module.meta.path,tokens,pos?pos-1:0,e.what()));}return roots;}
};
struct Loader {
    Program p;std::map<std::string,std::vector<std::pair<std::string,std::string>>> declarations;std::map<std::string,Context> contexts;std::set<std::string> active,loaded;bool repl;
    Loader(bool r):repl(r){
        for(const char* name:{"List","Map","Error","Long","Func","Code","Artifact","Module","PythonObject","NativeObject"}){ObjectType t;t.name=name;t.is_class=true;p.object_types.push_back(t);}
        const char* names[]={"Message","File","Line","Trace"};for(int i=0;i<4;++i){ObjectField f={names[i],i==2?N_INT:N_STRING,ErrorType,0};p.object_types[2].fields.push_back(f);}
    }
    std::string path(const std::string& parent,const std::string& file){
        namespace fs=std::filesystem;if(file.empty())throw std::runtime_error("Import path is empty");fs::path requested=fs::u8path(file);std::vector<fs::path> bases;
        if(requested.is_absolute())bases.push_back(requested);else{bases.push_back(fs::u8path(parent).parent_path()/requested);if(file[0]!='.'){
            if(const char* configured=std::getenv("VERYSH_MODULE_DIR")){bases.push_back(fs::u8path(configured)/requested);if(file.find("generated/")==0)bases.push_back(fs::u8path(configured).parent_path()/requested);}
            {fs::path folder=fs::u8path(vsh::executable()).parent_path();bases.push_back(folder/"modules"/requested);bases.push_back(folder.parent_path()/"modules"/requested);if(file.find("generated/")==0){bases.push_back(folder/requested);bases.push_back(folder.parent_path()/requested);}}
        }}
        for(const auto& base:bases){std::vector<fs::path> choices={base,base/"module.verysh",base/"index.verysh",fs::u8path(base.u8string()+".verysh")};for(const auto& candidate:choices){std::error_code error;if(fs::is_regular_file(candidate,error))return key(candidate.u8string());}}
        throw std::runtime_error("Cannot Import library or package: "+file+" (from "+parent+")");
    }
    void scan(const std::string& file,const N_Read* existing=NULL,bool root=false){
        std::string full=key(file);if(contexts.count(full))return;if(contexts.size()>=256)throw std::runtime_error("Too many imported modules");Context& c=contexts[full];c.meta.path=full;c.meta.prefix=root?"":full+"::";
        N_Read source;if(!existing){std::ifstream in(full.c_str());if(!in)throw std::runtime_error("Cannot Import: "+full);source.CreateRead(in);existing=&source;}
        std::vector<std::string> generic_definitions;auto words=lex(full,*existing,&generic_definitions);c.words=words;for(size_t i=0;i<generic_definitions.size();++i)declarations[full].push_back({"generic:"+std::to_string(i),generic_definitions[i]});size_t pos=0;int depth=0,scope=0,function=0,blocks=0;std::vector<std::string> imports;
        struct Depth {int& n;Depth(int& v):n(v){if(++n>256)throw std::runtime_error("Declaration nesting exceeds 256");}~Depth(){--n;}};
        auto peek=[&](){return pos<words.size()?words[pos].text:std::string();};
        auto take=[&](){if(pos>=words.size())throw std::runtime_error(full+": Unexpected end of declarations");return words[pos++];};
        auto expect=[&](const std::string& t){if(take().text!=t)throw std::runtime_error(full+": Expected "+t);};
        std::function<void()> selector;selector=[&](){Depth guard(depth);if(take().text=="From"){selector();take();}};
        auto type=[&](){if(take().text=="From"){selector();take();}};
        std::function<void()> expr,stmt,body,args,indices;std::function<void(bool,bool)> signature;
        args=[&](){expect("(");while(peek()!=")"){if(peek()==",")throw std::runtime_error(full+": Lists use whitespace, not commas");expr();}take();};
        indices=[&](){expect("[");expr();while(peek()==","){take();expr();}expect("]");};
        expr=[&](){Depth guard(depth);Token t=take();std::string w=t.text;
            if(t.quoted)throw std::runtime_error("String literal requires &");
            if(w=="("||w==")"||w==","||w=="]")throw std::runtime_error(full+": Unexpected list delimiter in expression");
            if(w=="&"&&pos<words.size()&&words[pos].quoted){take();return;}
            if(w=="Function"){if(take().text=="From"){selector();take();}return;}
            if(w=="Compile"){take();expr();expect("(");while(peek()!=")"){std::string option=take().text;if(option=="Output")expr();else if(option=="Target"||option=="Entry")take();else if(option=="Capture"){expect("(");while(peek()!=")"){expect("Pair");take();expr();}take();}else throw std::runtime_error("Invalid Compile option");}take();return;}
            if(w=="Native"){take();args();return;}
            if(w=="Code"){expect("(");int nesting=1;while(nesting){Token t=take();if(!t.quoted&&t.text=="(")++nesting;if(!t.quoted&&t.text==")")--nesting;}return;}
            if(w=="ParseCode"){expr();expr();return;}if(w=="LoadArtifact"){expr();return;}
            if(w=="Lambda"){type();expect("(");while(peek()!=")")take();take();expect("(");while(peek()!=")")take();take();++function;body();--function;return;}
            if(w=="List"){args();return;}if(w=="Map"){expect("(");while(peek()!=")"){expect("Pair");expr();expr();}take();return;}
            static const char* ops[]={"ListGet","ListSet","ListPush","ListPop","ListSize","MapGet","MapSet","MapHas","MapRemove","MapSize","Error"};static const int counts[]={2,3,2,1,1,2,3,2,2,1,1};
            for(int i=0;i<11;++i)if(w==ops[i]){for(int j=0;j<counts[i];++j)expr();return;}
            if(w=="New"){type();args();return;}if(w=="Call"){std::string name=take().text;if(name=="Value"){expr();args();return;}if(name=="Member"){take();expr();}else if(name=="From"){selector();take();}args();return;}
            if(w=="Member"){take();expr();return;}if(w=="IsA"){type();expr();return;}
            if(w=="@")w=take().text;if(w=="From"){selector();take();}
            else if(w=="$"||w=="!"||w=="IsNull"||types.count(w)){expr();return;}
            else if(operators.count(w)&&w!="Random"){expr();expr();return;}
            if(peek()=="[")indices();
        };
        body=[&](){expect("(");++blocks;while(peek()!=")")stmt();take();--blocks;};
        signature=[&](bool ctor,bool method){if(!ctor){std::string name=take().text;if(name=="From"){selector();take();name=take().text;}else if(peek()!="(")name=take().text;if(!method)c.functions.insert(name);}expect("(");while(peek()!=")")take();take();++function;body();--function;};
        stmt=[&](){Depth guard(depth);std::string w=take().text;
            if(w=="("){++blocks;while(peek()!=")")stmt();take();--blocks;return;}
            if(w=="Class"||w=="Struct"){
                std::string n=take().text;if(!identifier(n)||types.count(n)||n=="List"||n=="Map"||n=="Error"||n=="Func"||n=="Code"||n=="Artifact"||n=="Module"||n=="PythonObject"||n=="NativeObject"||!c.types.insert(n).second)throw std::runtime_error("Invalid or duplicate type: "+n);
                if(p.object_types.size()+6==AnyValue)throw std::runtime_error("Type limit reached before reserved Any type");ObjectType t;t.name=c.meta.prefix+n;t.is_class=w=="Class";p.object_types.push_back(t);if(peek()=="Extends"){take();type();}expect("(");
                while(peek()!=")"){std::string member=take().text;if(member=="Public"||member=="Private"||member=="Protected")member=take().text;if(member=="Override")member=take().text;
                    if(member=="Field"){type();take();}else if(member=="Def"||member=="Init")signature(member=="Init",true);else if(member=="Document"){take();expect("&");take();}else throw std::runtime_error("Invalid class member: "+member);}
                take();return;
            }
            if(w=="Def"){signature(false,false);return;}
            if(w=="Var"){type();std::string n=take().text;bool array=n=="@";if(array)n=take().text;if(!function&&!scope)c.globals.insert(n);if(array)indices();else expr();return;}
            if(w=="Assign"){if(peek()=="Member")expr();else{std::string n=take().text;if(n=="@")n=take().text;if(n=="From"){take();take();}if(peek()=="[")indices();}expr();return;}
            if(w=="Do"||w=="Return"||w=="Throw"){expr();return;}if(w=="If"){expr();body();body();return;}
            if(w=="While"){expr();++scope;body();--scope;return;}if(w=="Scope"){++scope;body();--scope;return;}
            if(w=="For"){expect("Int");take();expect("From");expr();expect("To");expr();if(peek()=="Step"){take();expr();}++scope;body();--scope;return;}
            if(w=="ForEach"){expect("(");while(peek()!=")")take();take();expr();++scope;body();--scope;return;}
            if(w=="Try"){body();expect("Catch");expect("Error");take();++scope;body();--scope;return;}
            if(w=="Import"){
                if(function||scope||blocks)throw std::runtime_error("Import is a file-level declaration");std::string alias=take().text;if(!identifier(alias))throw std::runtime_error("Import requires a module name before its path");expect("&");Token f=take();if(!f.quoted)throw std::runtime_error("Import requires a literal path");std::string target=path(full,f.text);if(c.meta.imports.count(alias))throw std::runtime_error("Duplicate module name: "+alias);c.meta.imports[alias]=target;imports.push_back(target);return;
            }
            if(w=="Export"){if(function||scope||blocks)throw std::runtime_error("Export is a file-level declaration");expect("(");while(peek()!=")"){std::string n=take().text;if(!identifier(n)||!c.exports.insert(n).second)throw std::runtime_error("Invalid or duplicate Export: "+n);c.meta.exports.push_back(n);}take();return;}
            if(w=="Document"){take();expect("&");take();return;}if(w=="Library"){if(function||scope||blocks)throw std::runtime_error("Library is a file-level declaration");expect("&");take();return;}
            if(w!="Nop"&&w!="Break"&&w!="Gap"&&w!="Exit")throw std::runtime_error(full+": Unknown statement: "+w);
        };
        try{expect("Prefix");while(pos<words.size())stmt();}catch(const std::exception& e){throw std::runtime_error(located(full,words,pos?pos-1:0,e.what()));}for(const auto& f:imports)scan(f);
        for(const auto& n:c.exports)if(!c.functions.count(n)&&!c.globals.count(n)&&!c.types.count(n)&&!c.meta.imports.count(n))throw std::runtime_error("Unknown Export: "+n);
    }
    std::vector<int> load(const std::string& file,const N_Read* existing=NULL){std::string full=key(file);if(active.count(full))throw std::runtime_error("Circular Import: "+full);if(loaded.count(full))return {};if(active.size()>=64)throw std::runtime_error("Import depth exceeds 64");active.insert(full);
        N_Read source;if(!existing){std::ifstream in(full.c_str());if(!in)throw std::runtime_error("Cannot Import: "+full);source.CreateRead(in);existing=&source;}
        auto roots=PrefixParser(*this,p,contexts.at(full),*existing).parse();active.erase(full);loaded.insert(full);return roots;
    }
};
void PrefixParser::record(const std::string& name,const std::string& text){auto& defs=loader.declarations[module.meta.path];for(auto& d:defs)if(d.first==name){d.second=text;return;}defs.push_back({name,text});}
const Context& PrefixParser::select_module(){Depth guard(depth);std::string alias=take().text;if(alias=="From"){const Context& parent=select_module();std::string child=take().text;if(!parent.exports.count(child))throw std::runtime_error("Submodule is not exported: "+child);auto found=parent.meta.imports.find(child);if(found==parent.meta.imports.end())throw std::runtime_error("Not a submodule: "+child);return loader.contexts.at(found->second);}auto found=module.meta.imports.find(alias);if(found==module.meta.imports.end())throw std::runtime_error("Unknown module: "+alias);return loader.contexts.at(found->second);}
std::string PrefixParser::foreign(int category){const Context& target=select_module();std::string name=take().text;
    if(!target.exports.count(name))throw std::runtime_error("Module does not export "+name);
    if(!(category==0?target.globals.count(name):category==1?target.functions.count(name):target.types.count(name)))throw std::runtime_error("Wrong exported symbol kind: "+name);
    return target.meta.prefix+name;
}
int PrefixParser::statement(){Depth guard(depth);Token t=take();const std::string w=t.text;size_t statement_start=pos-1;Statement s(Empty,t.line);
    if(w=="(")return list(t);
    if(w=="Import"){if(function_depth||owner||!locals.empty())throw std::runtime_error("Import is file-level");std::string alias=take().text;require("&");Token file=take();if(!file.quoted||!module.meta.imports.count(alias))throw std::runtime_error("Invalid Import");s.kind=Sequence;s.children=loader.load(module.meta.imports.at(alias));record("import:"+alias,"Import "+alias+" & \""+module.meta.imports.at(alias)+"\" ");}
    else if(w=="Export"){require("(");while(peek()!=")")take();take();}
    else if(w=="Library"){if(function_depth||owner||!module.meta.prefix.empty())throw std::runtime_error("Library belongs in the main file");require("&");Token name=take();if(!name.quoted||!identifier(name.text)||(!p.module_name.empty()&&p.module_name!=name.text))throw std::runtime_error("Invalid Library");p.module_name=name.text;}
    else if(w=="Document"){if(function_depth)throw std::runtime_error("Document is a declaration");ScriptDocument d;d.topic=take().text;if(d.topic!="Library"||!module.meta.prefix.empty())d.topic=qualify(d.topic);require("&");Token text=take();if(!text.quoted)throw std::runtime_error("Document requires literal text");d.text=text.text;p.documents.push_back(d);}
    else if(w=="Struct"||w=="Class"){
        if(function_depth||owner)throw std::runtime_error("Types must be file-level");int id=read_type(),saved=owner;owner=id;ObjectType& type=p.object_types.at(id-6);
        if(peek()=="Extends"){take();type.base=read_type();if(!type.is_class||type.base<16||!p.object_types.at(type.base-6).is_class)throw std::runtime_error("Extends requires a user Class");}
        require("(");while(peek()!=")"){Token item=take();int access=type.is_class?2:0;bool overridden=false,explicit_access=false;
            if(item.text=="Public"||item.text=="Private"||item.text=="Protected"){explicit_access=true;access=item.text=="Public"?0:item.text=="Protected"?1:2;item=take();}if(item.text=="Override"){overridden=true;item=take();}
            if(item.text=="Field"){ObjectField f;f.type=read_type();f.name=take().text;f.owner=id;f.access=access;if(!identifier(f.name)||(!type.is_class&&access))throw std::runtime_error("Invalid field");for(const auto& old:type.fields)if(old.name==f.name)throw std::runtime_error("Duplicate field");type.fields.push_back(f);}
            else if(item.text=="Def"||item.text=="Init"){if(!type.is_class)throw std::runtime_error("Struct has no methods");if(item.text=="Init"&&(overridden||(explicit_access&&access)))throw std::runtime_error("Init is public");definition(item,access,overridden,item.text=="Init");}
            else if(item.text=="Document"){ScriptDocument d;d.topic=type.name+"."+take().text;require("&");Token text=take();if(!text.quoted)throw std::runtime_error("Document requires text");d.text=text.text;p.documents.push_back(d);}
            else throw std::runtime_error("Expected Field, Def, Init or Document");
        }take();owner=saved;record("type:"+type.name,token_source(statement_start,pos));if(type.name.find("__vshg_")!=std::string::npos)s.name="__generic_definition";
    }
    else if(w=="Def")return definition(t,0,false,false);
    else if(w=="Var"){
        s.kind=Declare;s.type=read_type();std::string name=take().text;bool array=name=="@";if(array)name=take().text;if(!identifier(name))throw std::runtime_error("Invalid variable name");
        if(!locals.empty())locals.back().insert(name);s.name=locals.empty()?qualify(name):name;
        if(array){s.expressions=indices();if(locals.empty())record("var:"+name,token_source(statement_start,pos));return stmt(s,t);}int decl=stmt(s,t);Statement a(Assign,t.line);a.name="__init:"+s.name;a.expressions.push_back(expr(Expr(Name,locals.empty()?0:1,s.name)));a.expressions.push_back(expression());int assign=stmt(a,t);s=Statement(Sequence,t.line);s.children={decl,assign};if(locals.empty())record("var:"+name,token_source(statement_start,pos));
    }
    else if(w=="Assign"){s.kind=Assign;s.expressions.push_back(reference());s.expressions.push_back(expression());}
    else if(w=="Do"||w=="Return"||w=="Throw"){if(w=="Return"&&(!function_depth||in_constructor))throw std::runtime_error("Return requires a non-constructor Def");s.kind=w=="Do"?Evaluate:w=="Return"?Return:Throw;s.expressions.push_back(expression());}
    else if(w=="If"){s.kind=Choice;s.expressions.push_back(expression());s.children.push_back(body());s.children.push_back(body());}
    else if(w=="While"){s.kind=PrefixWhile;s.expressions.push_back(expression());locals.push_back({});++loop_depth;s.children.push_back(body());--loop_depth;locals.pop_back();}
    else if(w=="For"){
        s.kind=For;s.type=N_INT;require("Int");s.name=take().text;if(!identifier(s.name))throw std::runtime_error("Invalid For variable");require("From");s.fields.push_back(0);s.expressions.push_back(expression());require("To");s.fields.push_back(1);s.expressions.push_back(expression());if(peek()=="Step"){take();s.fields.push_back(2);s.expressions.push_back(expression());}
        locals.push_back({s.name});++loop_depth;s.children.push_back(body());--loop_depth;locals.pop_back();
    }
    else if(w=="ForEach"){
        s.kind=ForEach;require("(");while(peek()!=")"){std::string n=take().text;if(!identifier(n)||std::find(s.bindings.begin(),s.bindings.end(),n)!=s.bindings.end())throw std::runtime_error("Invalid ForEach binding");s.bindings.push_back(n);}take();if(s.bindings.empty()||s.bindings.size()>2)throw std::runtime_error("ForEach requires one or two bindings");s.expressions.push_back(expression());locals.push_back(std::set<std::string>(s.bindings.begin(),s.bindings.end()));++loop_depth;s.children.push_back(body());--loop_depth;locals.pop_back();
    }
    else if(w=="Try"){s.kind=TryCatch;s.children.push_back(body());require("Catch");require("Error");s.name=take().text;if(!identifier(s.name))throw std::runtime_error("Invalid Catch name");locals.push_back({s.name});s.children.push_back(body());locals.pop_back();}
    else if(w=="Scope"){s.kind=Scope;locals.push_back({});s.children.push_back(body());locals.pop_back();}
    else if(w=="Break"||w=="Gap"){if(!loop_depth)throw std::runtime_error(w+" requires a loop");s.kind=w=="Break"?StopLoop:NextLoop;}
    else if(w=="Exit"){if(function_depth)throw std::runtime_error("Use Return in Def");s.kind=Exit;}
    else if(w!="Nop")throw std::runtime_error("Unknown statement: "+w);
    return stmt(s,t);
}
int PrefixParser::definition(const Token& t,int access,bool overridden,bool ctor){
    size_t start=pos-1;if(function_depth)throw std::runtime_error("Nested Def is not supported");UserFunction f;f.owner=owner;f.access=ctor?0:access;f.constructor=ctor;f.override_method=overridden;std::string name;
    if(ctor){name="Init";f.type=owner;}else{if(peek()=="From"){f.type=read_type();name=take().text;}else{name=take().text;int type=type_id(name);if(type){f.type=type;name=take().text;}}}
    if(!identifier(name)||(!ctor&&(keywords.count(name)||types.count(name)||name=="Member"||name=="Random"||(!owner&&module.meta.prefix.empty()&&functions.count(name)))))throw std::runtime_error("Invalid function name: "+name);
    f.name=owner?p.object_types.at(owner-6).name+"."+name:qualify(name);size_t id=p.user_functions.size();for(size_t i=0;i<p.user_functions.size();++i)if(p.user_functions[i].name==f.name){if(owner||!loader.repl||!module.meta.prefix.empty())throw std::runtime_error("Duplicate Def: "+name);id=i;break;}
    require("(");std::set<std::string> names;while(peek()!=")"){std::string n;int type=N_DOUBLE;if(peek()=="From"){type=read_type();n=take().text;}else{n=take().text;int typed=type_id(n);if(typed){type=typed;n=take().text;}}if(!identifier(n)||(owner&&(n=="Self"||n=="Base"))||!names.insert(n).second)throw std::runtime_error("Invalid parameter");f.names.push_back(n);f.types.push_back(type);}take();
    if(id==p.user_functions.size())p.user_functions.push_back(f);else p.user_functions[id]=f;if(owner){ObjectType& type=p.object_types.at(owner-6);if(ctor){if(type.constructor>=0)throw std::runtime_error("Duplicate Init");type.constructor=(int)id;}else type.methods[name]=(int)id;}
    int saved_loop=loop_depth;bool saved_ctor=in_constructor;loop_depth=0;in_constructor=ctor;++function_depth;bool generic=f.name.find("__vshg_")!=std::string::npos;if(generic)++generic_depth;locals.push_back(names);int root=body();locals.pop_back();if(generic)--generic_depth;--function_depth;loop_depth=saved_loop;in_constructor=saved_ctor;p.user_functions[id].body=root;p.user_functions[id].source=token_source(start,pos);if(!owner)record("fn:"+name,p.user_functions[id].source);Statement empty(Empty,t.line);if(!owner&&f.name.find("__vshg_")!=std::string::npos)empty.name="__generic_definition";return stmt(empty,t);
}
}
Program ParsePrefix(const std::string& path,const N_Read& source,bool repl){
    Loader loader(repl);loader.p.prefix=true;loader.p.source=path;loader.p.origin=AbsolutePath(path);loader.scan(path,&source,true);loader.p.roots=loader.load(path,&source);
    for(Expr& e:loader.p.expressions)if(e.kind==Call)for(size_t i=0;i<loader.p.user_functions.size();++i){const auto& f=loader.p.user_functions[i];if(!f.owner&&e.text==f.name&&(e.space.empty()||f.name.find(e.space)==0)){e.kind=UserCall;e.aux=(int)i;if(!repl&&e.children.size()!=f.names.size())throw std::runtime_error("Function argument count: "+e.text);break;}}
    Context& root=loader.contexts.at(key(path));loader.p.modules.push_back(root.meta);for(const auto& c:loader.contexts)if(c.first!=key(path))loader.p.modules.push_back(c.second.meta);
    if(!loader.p.module_name.empty())for(const auto& name:root.exports){bool found=false;for(auto& f:loader.p.user_functions)if(!f.owner&&f.name==name){found=true;f.exported=true;}if(!found)throw std::runtime_error("DLL Export requires a global function: "+name);}
    for(const auto& file:loader.declarations){std::string source;for(const auto& d:file.second)source+=d.second+"\n";loader.p.definition_sources[file.first]=source;}loader.p.definitions=loader.p.definition_sources[key(path)];
    Program& p=loader.p;
    for(auto& type:p.object_types){size_t at=type.name.rfind("::");std::string name=at==std::string::npos?type.name:type.name.substr(at+2);
        if(name.rfind("__vshg_List_",0)==0){if(type.fields.size()!=1||type.fields[0].name!="__element")throw std::runtime_error("Invalid typed List descriptor");type.is_class=true;type.base=ListType;}
        if(name.rfind("__vshg_Map_",0)==0){if(type.fields.size()!=2||type.fields[0].type!=N_STRING)throw std::runtime_error("Invalid typed Map descriptor");type.is_class=true;type.base=MapType;}}
    std::vector<int> visited(p.object_types.size());std::function<void(int)> resolve=[&](int id){int& flag=visited.at(id-6);if(flag==2)return;if(flag==1)throw std::runtime_error("Cyclic class inheritance");flag=1;ObjectType& type=p.object_types.at(id-6);if(type.base){resolve(type.base);const ObjectType& base=p.object_types.at(type.base-6);std::vector<ObjectField> fields=base.fields;for(const auto& f:type.fields){for(const auto& b:fields)if(b.name==f.name)throw std::runtime_error("Inherited field cannot be redeclared");fields.push_back(f);}type.fields.swap(fields);auto methods=base.methods;for(const auto& m:type.methods){auto old=methods.find(m.first);const UserFunction& f=p.user_functions.at(m.second);if(old!=methods.end()){const UserFunction& b=p.user_functions.at(old->second);if(!f.override_method||b.access==2||f.types!=b.types||f.type!=b.type||f.access>b.access)throw std::runtime_error("Invalid Override: "+f.name);}else if(f.override_method)throw std::runtime_error("Override has no base method: "+f.name);methods[m.first]=m.second;}type.methods.swap(methods);if(base.constructor>=0&&!p.user_functions.at(base.constructor).types.empty())throw std::runtime_error("This version requires parameterless base constructors");}else for(const auto& m:type.methods)if(p.user_functions.at(m.second).override_method)throw std::runtime_error("Override requires a base method");flag=2;};
    for(size_t i=0;i<p.object_types.size();++i)resolve((int)i+6);
    std::fill(visited.begin(),visited.end(),0);std::function<void(int)> structure=[&](int id){if(p.object_types.at(id-6).is_class)return;int& flag=visited.at(id-6);if(flag==2)return;if(flag==1)throw std::runtime_error("Recursive value struct");flag=1;for(const auto& f:p.object_types.at(id-6).fields)if(f.type>=6&&f.type!=AnyValue&&f.type!=N_LONG)structure(f.type);flag=2;};for(size_t i=0;i<p.object_types.size();++i)structure((int)i+6);
    GenericChecks(p).run();
    for(auto& doc:p.documents)if(doc.topic=="Library")doc.topic=p.module_name.empty()?"script":p.module_name;
    return std::move(loader.p);
}
}

