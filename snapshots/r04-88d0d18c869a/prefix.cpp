#include "native.h"
#include "package.h"
#include <set>
#include <cerrno>

namespace native {
bool IsPrefix(const N_Read& source){
    const size_t header=ReadHeader(source).line;
    for(size_t i=0;i<source.Size();++i){std::string t=source.First(i);if(t=="##"){i=source.StatementEnd(i)-1;continue;}
        if(t.empty()||t[0]=='#'||i==header)continue;return t=="Prefix";}
    return false;
}
namespace {
struct Token {std::string text,file;int line;bool quoted;};
bool identifier(const std::string& name){if(name.empty())return false;unsigned char c=name[0];if(c<128&&!std::isalpha(c)&&c!='_')return false;for(unsigned char v:name)if(v<128&&!std::isalnum(v)&&v!='_')return false;return true;}
std::vector<Token> lex(const std::string& path,const N_Read& source){
    std::vector<Token> out;bool comment=false;const size_t header=ReadHeader(source).line;
    for(size_t line=0;line<source.Size();++line){if(line==header)continue;const std::string& s=source.Line(line);size_t p=0;
        while(p<s.size()){
            if(s.compare(p,2,"##")==0){comment=!comment;p+=2;continue;}
            if(comment){++p;continue;}if(s[p]=='#')break;
            if(std::isspace((unsigned char)s[p])){++p;continue;}
            Token t;t.file=path;t.line=(int)line+1;t.quoted=false;
            if(s[p]=='"'){t.quoted=true;++p;bool closed=false;
                while(p<s.size()){char c=s[p++];if(c=='"'){closed=true;break;}if(c=='$'){
                    if(p==s.size())break;c=s[p++];switch(c){case 'n':c='\n';break;case 't':c='\t';break;case 'a':c='\a';break;case 'b':c='\b';break;}}
                    t.text+=c;}
                if(!closed)throw std::runtime_error(path+":"+std::to_string(line+1)+": Unclosed quoted string");
            }else if(std::string("(),[]").find(s[p])!=std::string::npos)t.text=s[p++];
            else {size_t start=p;while(p<s.size()&&!std::isspace((unsigned char)s[p])&&std::string("(),[]\"#").find(s[p])==std::string::npos)++p;t.text=s.substr(start,p-start);}
            out.push_back(t);
        }
    }
    if(comment)throw std::runtime_error(path+": Unclosed ## comment");return out;
}
struct Loader;
class PrefixParser {
    Loader& loader;Program& p;std::vector<Token> tokens;size_t pos;int depth,function_depth,loop_depth;
    struct Depth {int& n;Depth(int& v):n(v){if(++n>256)throw std::runtime_error("Prefix nesting exceeds 256");}~Depth(){--n;}};
    std::string peek()const{return pos<tokens.size()?tokens[pos].text:std::string();}
    Token take(){if(pos>=tokens.size())throw std::runtime_error("Unexpected end of prefix file");return tokens[pos++];}
    void require(const std::string& t){if(take().text!=t)throw std::runtime_error("Expected "+t);}
    int expr(Expr e){p.expressions.push_back(std::move(e));return (int)p.expressions.size()-1;}
    int stmt(Statement s,const Token& t){p.statements.push_back(std::move(s));p.locations.push_back(t.file);return (int)p.statements.size()-1;}
    int statement();
    std::vector<int> indices(){require("[");std::vector<int> ids;for(;;){ids.push_back(expression());std::string t=take().text;if(t=="]")return ids;if(t!=",")throw std::runtime_error("Expected comma in indices");}}
    int reference(){std::string t=take().text;bool marked=t=="@";if(marked)t=take().text;Expr e(marked?StringRef:Name,0,t);if(peek()=="["){e.children=indices();if(!marked)e.kind=Array;}return expr(std::move(e));}
    int expression(){Depth guard(depth);Token t=take();std::string w=t.text;Expr e;
        if(t.quoted)throw std::runtime_error("String literal requires the & prefix");
        if(w=="&"&&pos<tokens.size()&&tokens[pos].quoted){e.kind=String;e.text=take().text;return expr(e);}
        if(w=="@"){e.kind=StringRef;e.text=take().text;if(peek()=="[")e.children=indices();return expr(e);}
        if(w=="$"){e.kind=ToString;e.children.push_back(expression());return expr(e);}
        if(types.count(w)){e.kind=Cast;e.aux=types.at(w);e.children.push_back(expression());return expr(e);}
        if(w=="!"){e.kind=Not;e.children.push_back(expression());return expr(e);}
        if(w=="Random")return expr(Expr(Random));
        if(operators.count(w)){e.kind=Binary;e.aux=operators.at(w);e.children.push_back(expression());e.children.push_back(expression());return expr(e);}
        e.text=w;
        if(peek()=="("){take();e.kind=Call;if(peek()==")")take();else for(;;){e.children.push_back(expression());std::string sep=take().text;if(sep==")")break;if(sep!=",")throw std::runtime_error("Expected comma in call to "+w);}
            if(w=="Load"){
                if(e.children.size()!=1&&e.children.size()!=2)throw std::runtime_error("Load needs one or two arguments");
                bool pack=initial_compile_mode;
                if(e.children.size()==2){const Expr& flag=p.expressions.at(e.children[1]);if(flag.kind!=Name||(flag.text!="True"&&flag.text!="False"&&flag.text!="Compile"))throw std::runtime_error("Load packing flag must be True, False, or Compile");pack=flag.text=="True"||(flag.text=="Compile"&&initial_compile_mode);}
                e.aux=pack?1:0;
                if(pack){const Expr& library=p.expressions.at(e.children[0]);if(library.kind!=String)throw std::runtime_error("Packed Load needs a literal library name");CollectLibrary(p,library.text);}
            }return expr(e);
        }
        if(peek()=="["){e.kind=Array;e.children=indices();return expr(e);}
        char* end=NULL;errno=0;std::strtod(w.c_str(),&end);e.kind=!w.empty()&&end&&!*end&&!errno?Number:Name;return expr(e);
    }
public:
    PrefixParser(Loader& l,Program& program,const std::string& path,const N_Read& source):loader(l),p(program),tokens(lex(path,source)),pos(0),depth(0),function_depth(0),loop_depth(0){}
    std::vector<int> parse(){std::vector<int> roots;try{require("Prefix");while(pos<tokens.size())roots.push_back(statement());}
        catch(const std::exception& e){size_t i=pos?pos-1:0;throw std::runtime_error((tokens.empty()?p.source:tokens[i].file)+":"+std::to_string(tokens.empty()?1:tokens[i].line)+": "+e.what());}return roots;}
};
struct Loader {
    Program p;std::set<std::string> loaded,active;
    std::vector<int> load(const std::string& path,const N_Read* existing=NULL){
        std::string full=AbsolutePath(path),key=full;for(char& c:key)c=(char)std::tolower((unsigned char)c);
        if(active.count(key))throw std::runtime_error("Circular Import: "+full);if(loaded.count(key))return std::vector<int>();
        if(active.size()>=64||loaded.size()>=256)throw std::runtime_error("Import graph exceeds bounded file limit");active.insert(key);
        N_Read source;if(!existing){std::ifstream input(full.c_str());if(!input)throw std::runtime_error("Cannot Import: "+full);source.CreateRead(input);existing=&source;}
        if(!IsPrefix(*existing))throw std::runtime_error("Imported files must start with Prefix: "+full);
        std::vector<int> roots=PrefixParser(*this,p,full,*existing).parse();active.erase(key);loaded.insert(key);return roots;
    }
};
int PrefixParser::statement(){
    Depth guard(depth);Token t=take();Statement s(Empty,t.line);std::string w=t.text;
    if(w=="=-="){s.kind=Sequence;s.children.push_back(statement());s.children.push_back(statement());}
    else if(w=="Import"){
        if(function_depth)throw std::runtime_error("Import is a top-level declaration");require("&");Token file=take();if(!file.quoted)throw std::runtime_error("Import requires a literal path");
        std::string path=file.text;if(path.empty())throw std::runtime_error("Import path cannot be empty");if(path.find(':')==std::string::npos&&path[0]!='/'&&path[0]!='\\')path=t.file.substr(0,t.file.find_last_of("/\\")+1)+path;
        s.kind=Sequence;s.children=loader.load(path);
    }
    else if(w=="Def"){
        if(function_depth)throw std::runtime_error("Nested Def is not supported; define functions at file scope");
        UserFunction f;std::string name=take().text;if(types.count(name)){f.type=types.at(name);name=take().text;}f.name=name;
        if(!identifier(name)||keywords.count(name)||types.count(name)||functions.count(name)||name=="Random")throw std::runtime_error("Invalid or reserved function name: "+name);
        for(const UserFunction& old:p.user_functions)if(old.name==name)throw std::runtime_error("Duplicate Def: "+name);
        std::set<std::string> names;
        while(peek()!="EndDef"){std::string param=take().text;int type=N_DOUBLE;if(types.count(param)){type=types.at(param);param=take().text;}
            if(!identifier(param)||!names.insert(param).second||param=="EndDef")throw std::runtime_error("Invalid or duplicate parameter");f.names.push_back(param);f.types.push_back(type);}
        take();size_t id=p.user_functions.size();p.user_functions.push_back(f);int saved_loop=loop_depth;loop_depth=0;++function_depth;int body=statement();--function_depth;loop_depth=saved_loop;p.user_functions[id].body=body;
    }
    else if(w=="Var"){
        std::string type=take().text;if(!types.count(type))throw std::runtime_error("Variable type expected");s.kind=Declare;s.type=types.at(type);s.name=take().text;
        if(s.name=="@"){s.name=take().text;if(!identifier(s.name))throw std::runtime_error("Invalid array name");s.expressions=indices();return stmt(s,t);}
        if(!identifier(s.name))throw std::runtime_error("Invalid variable name");
        int decl=stmt(s,t);Statement assign(Assign,t.line);assign.expressions.push_back(expr(Expr(Name,0,s.name)));assign.expressions.push_back(expression());int init=stmt(assign,t);
        s=Statement(Sequence,t.line);s.children.push_back(decl);s.children.push_back(init);
    }
    else if(w=="Assign"){s.kind=Assign;s.expressions.push_back(reference());s.expressions.push_back(expression());}
    else if(w=="Do"||w=="-"){s.kind=Evaluate;s.expressions.push_back(expression());}
    else if(w=="If"){s.kind=Choice;s.expressions.push_back(expression());s.children.push_back(statement());s.children.push_back(statement());}
    else if(w=="While"){s.kind=PrefixWhile;s.expressions.push_back(expression());++loop_depth;s.children.push_back(statement());--loop_depth;}
    else if(w=="Scope"){s.kind=Scope;s.children.push_back(statement());}
    else if(w=="Return"){if(!function_depth)throw std::runtime_error("Return requires Def");s.kind=Return;s.expressions.push_back(expression());}
    else if(w=="Break"||w=="Gap"){if(!loop_depth)throw std::runtime_error(w+" requires While");s.kind=w=="Break"?StopLoop:NextLoop;}
    else if(w=="Exit"){if(function_depth)throw std::runtime_error("Use Return to leave a Def function");s.kind=Exit;}
    else if(w!="Nop")throw std::runtime_error("Unknown prefix statement: "+w);
    return stmt(s,t);
}
}
Program ParsePrefix(const std::string& path,const N_Read& source){
    Loader loader;loader.p.prefix=true;loader.p.source=path;loader.p.origin=AbsolutePath(path);loader.p.roots=loader.load(path,&source);
    for(Expr& e:loader.p.expressions)if(e.kind==Call)for(size_t i=0;i<loader.p.user_functions.size();++i)if(e.text==loader.p.user_functions[i].name){e.kind=UserCall;e.aux=(int)i;if(e.children.size()!=loader.p.user_functions[i].names.size())throw std::runtime_error("Function argument count: "+e.text);break;}
    return std::move(loader.p);
}
}
