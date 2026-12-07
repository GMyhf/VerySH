#include "native.h"
#include "package.h"
#include <set>
#include <cerrno>
#include <functional>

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
    Loader& loader;Program& p;std::vector<Token> tokens;size_t pos;int depth,function_depth,loop_depth,owner;bool in_constructor;int version;
    struct Depth {int& n;Depth(int& v):n(v){if(++n>256)throw std::runtime_error("Prefix nesting exceeds 256");}~Depth(){--n;}};
    std::string peek()const{return pos<tokens.size()?tokens[pos].text:std::string();}
    Token take(){if(pos>=tokens.size())throw std::runtime_error("Unexpected end of prefix file");return tokens[pos++];}
    void require(const std::string& t){if(take().text!=t)throw std::runtime_error("Expected "+t);}
    int expr(Expr e){p.expressions.push_back(std::move(e));return (int)p.expressions.size()-1;}
    int stmt(Statement s,const Token& t){p.statements.push_back(std::move(s));p.locations.push_back(t.file);return (int)p.statements.size()-1;}
    int statement();
    int statement_list(const Token& t){Statement s(Sequence,t.line);while(peek()!=")")s.children.push_back(statement());take();return stmt(s,t);}
    int body(){Token t=take();if(t.text!="(")throw std::runtime_error("Expected statement list (");return statement_list(t);}
    std::vector<int> arguments(){require("(");std::vector<int> ids;while(peek()!=")"){if(peek()==",")throw std::runtime_error("Prefix 2 lists use whitespace, not commas");ids.push_back(expression());}take();return ids;}
    int call(Expr e){
        if(e.text=="Load"){
            if(e.children.size()!=1&&e.children.size()!=2)throw std::runtime_error("Load needs one or two arguments");bool pack=initial_compile_mode;
            if(e.children.size()==2){const Expr& flag=p.expressions.at(e.children[1]);if(flag.kind!=Name||(flag.text!="True"&&flag.text!="False"&&flag.text!="Compile"))throw std::runtime_error("Load packing flag must be True, False, or Compile");pack=flag.text=="True"||(flag.text=="Compile"&&initial_compile_mode);}
            e.aux=pack?1:0;if(pack){const Expr& library=p.expressions.at(e.children[0]);if(library.kind!=String)throw std::runtime_error("Packed Load needs a literal library name");CollectLibrary(p,library.text);}
        }return expr(e);
    }
    int type_id(const std::string& name)const {auto t=types.find(name);if(t!=types.end())return t->second;for(size_t i=0;i<p.object_types.size();++i)if(p.object_types[i].name==name)return (int)i+6;return 0;}
    int read_type(){std::string name=take().text;int id=type_id(name);if(!id)throw std::runtime_error("Unknown type: "+name);return id;}
    int definition(const Token& t,int access,bool overridden,bool constructor);
    std::vector<int> indices(){require("[");std::vector<int> ids;for(;;){ids.push_back(expression());std::string t=take().text;if(t=="]")return ids;if(t!=",")throw std::runtime_error("Expected comma in indices");}}
    int reference(){if(peek()=="Member")return expression();std::string t=take().text;bool marked=t=="@";if(marked)t=take().text;Expr e(marked?StringRef:Name,0,t);if(peek()=="["){e.children=indices();if(!marked)e.kind=Array;}return expr(std::move(e));}
    int expression(){Depth guard(depth);Token t=take();std::string w=t.text;Expr e;
        if(t.quoted)throw std::runtime_error("String literal requires the & prefix");
        if(version==2&&(w=="("||w==")"||w==","||w=="]"))throw std::runtime_error("Unexpected list delimiter in expression; parentheses are lists, not value grouping");
        if(w=="&"&&pos<tokens.size()&&tokens[pos].quoted){e.kind=String;e.text=take().text;return expr(e);}
        if(version==2&&w=="New"){e.kind=NewObject;e.aux=read_type();if(e.aux<6)throw std::runtime_error("New requires Struct or Class");e.children=arguments();return expr(e);}
        if(w=="New"&&peek()=="("){e.kind=NewObject;take();e.aux=read_type();if(e.aux<6)throw std::runtime_error("New requires Struct or Class");while(peek()==","){take();e.children.push_back(expression());}require(")");return expr(e);}
        if(w=="Member"){e.kind=Member;e.text=take().text;e.children.push_back(expression());return expr(e);}
        if(w=="Call"){
            if(version==2){e.kind=Call;e.text=take().text;if(e.text=="Member"){e.kind=MethodCall;e.text=take().text;e.children.push_back(expression());}
                std::vector<int> args=arguments();e.children.insert(e.children.end(),args.begin(),args.end());return e.kind==Call?call(e):expr(e);}
            e.kind=MethodCall;e.text=take().text;require("(");e.children.push_back(expression());while(peek()==","){take();e.children.push_back(expression());}require(")");return expr(e);
        }
        if((w=="Self"||w=="Base")&&owner){return expr(Expr(w=="Self"?SelfValue:BaseValue,owner));}
        if(w=="Null")return expr(Expr(NullValue));
        if(w=="IsNull"){e.kind=IsNullValue;e.children.push_back(expression());return expr(e);}
        if(w=="IsA"){e.kind=IsAValue;e.aux=read_type();if(e.aux<6)throw std::runtime_error("IsA requires Struct or Class type");e.children.push_back(expression());return expr(e);}
        if(w=="@"){e.kind=StringRef;e.text=take().text;if(peek()=="[")e.children=indices();return expr(e);}
        if(w=="$"){e.kind=ToString;e.children.push_back(expression());return expr(e);}
        if(types.count(w)){e.kind=Cast;e.aux=types.at(w);e.children.push_back(expression());return expr(e);}
        if(w=="!"){e.kind=Not;e.children.push_back(expression());return expr(e);}
        if(w=="Random")return expr(Expr(Random));
        if(operators.count(w)){e.kind=Binary;e.aux=operators.at(w);e.children.push_back(expression());e.children.push_back(expression());return expr(e);}
        e.text=w;
        if(version==1&&peek()=="("){take();e.kind=Call;if(peek()==")")take();else for(;;){e.children.push_back(expression());std::string sep=take().text;if(sep==")")break;if(sep!=",")throw std::runtime_error("Expected comma in call to "+w);}
            return call(e);
        }
        if(peek()=="["){e.kind=Array;e.children=indices();return expr(e);}
        char* end=NULL;errno=0;std::strtod(w.c_str(),&end);e.kind=!w.empty()&&end&&!*end&&!errno?Number:Name;return expr(e);
    }
public:
    PrefixParser(Loader& l,Program& program,const std::string& path,const N_Read& source):loader(l),p(program),tokens(lex(path,source)),pos(0),depth(0),function_depth(0),loop_depth(0),owner(0),in_constructor(false),version(1){}
    std::vector<int> parse(){std::vector<int> roots;try{require("Prefix");if(peek()=="2"){take();version=2;}while(pos<tokens.size())roots.push_back(statement());}
        catch(const std::exception& e){size_t i=pos?pos-1:0;throw std::runtime_error((tokens.empty()?p.source:tokens[i].file)+":"+std::to_string(tokens.empty()?1:tokens[i].line)+": "+e.what());}return roots;}
};
struct Loader {
    Program p;std::set<std::string> loaded,active,scanned;
    bool repl;
    Loader(bool interactive=false):repl(interactive){}
    void scan(const std::string& path,const N_Read* existing=NULL){
        std::string full=AbsolutePath(path),key=full;for(char& c:key)c=(char)std::tolower((unsigned char)c);if(!scanned.insert(key).second)return;if(scanned.size()>256)throw std::runtime_error("Too many imported files");
        N_Read source;if(!existing){std::ifstream in(full.c_str());if(!in)throw std::runtime_error("Cannot Import: "+full);source.CreateRead(in);existing=&source;}
        std::vector<Token> words=lex(full,*existing);size_t pos=0;int depth=0;bool v2=words.size()>1&&words[1].text=="2";std::vector<std::string> imports;
        struct ScanDepth {int& value;ScanDepth(int& v):value(v){if(++value>256)throw std::runtime_error("Prefix declaration nesting exceeds 256");}~ScanDepth(){--value;}};
        auto peek=[&](){return pos<words.size()?words[pos].text:std::string();};
        auto take=[&](){if(pos>=words.size())throw std::runtime_error(full+": Unexpected end of declarations");return words[pos++];};
        auto expect=[&](const std::string& token){if(take().text!=token)throw std::runtime_error(full+": Expected "+token);};
        std::function<void()> expression,statement,indices,arguments,signature,body;
        indices=[&](){expect("[");expression();while(peek()==","){take();expression();}expect("]");};
        arguments=[&](){expect("(");if(v2){while(peek()!=")"){if(peek()==",")throw std::runtime_error(full+": Prefix 2 lists use whitespace, not commas");expression();}}else if(peek()!=")"){expression();while(peek()==","){take();expression();}}expect(")");};
        expression=[&](){ScanDepth guard(depth);Token token=take();std::string w=token.text;
            if(v2&&(w=="("||w==")"||w==","||w=="]"))throw std::runtime_error(full+": Unexpected list delimiter in expression");
            if(w=="&"&&pos<words.size()&&words[pos].quoted){take();return;}
            if(v2&&w=="New"){take();arguments();return;}
            if(v2&&w=="Call"){if(take().text=="Member"){take();expression();}arguments();return;}
            if(w=="New"&&peek()=="("){take();take();while(peek()==","){take();expression();}expect(")");return;}if(w=="Member"){take();expression();return;}if(w=="Call"){take();arguments();return;}
            if(w=="IsA"){take();expression();return;}if(w=="@")take();
            else if(w=="$"||w=="!"||w=="IsNull"||types.count(w)){expression();return;}
            else if(operators.count(w)&&w!="Random"){expression();expression();return;}
            if(peek()=="[")indices();else if(!v2&&peek()=="(")arguments();
        };
        body=[&](){expect("(");while(peek()!=")")statement();expect(")");};
        signature=[&](){if(v2){while(peek()!="(")take();take();while(peek()!=")")take();take();body();}else{while(peek()!="EndDef")take();take();statement();}};
        statement=[&](){ScanDepth guard(depth);std::string w=take().text;
            if(v2&&w=="("){while(peek()!=")")statement();expect(")");return;}
            if(w=="=-="){statement();statement();return;}
            if(w=="Struct"||w=="Class"){
                std::string name=take().text;if(!identifier(name)||types.count(name))throw std::runtime_error("Invalid custom type: "+name);for(const auto& old:p.object_types)if(old.name==name)throw std::runtime_error("Duplicate type: "+name);
                ObjectType type;type.name=name;type.is_class=w=="Class";p.object_types.push_back(type);
                if(peek()=="Extends"){take();take();}std::string end=v2?")":w=="Class"?"EndClass":"EndStruct";if(v2)expect("(");
                while(peek()!=end){std::string item=take().text;if(item=="Public"||item=="Protected"||item=="Private")item=take().text;if(item=="Override")item=take().text;
                    if(item=="Field"){take();take();}else if(item=="Def"||item=="Init")signature();else if(item=="Document"){take();expect("&");take();}else throw std::runtime_error(full+": Invalid type declaration");}
                take();return;
            }
            if(w=="Def"){signature();return;}
            if(w=="Var"){take();std::string name=take().text;if(name=="@"){take();indices();}else expression();return;}
            if(w=="Assign"){if(peek()=="Member")expression();else{if(peek()=="@")take();take();if(peek()=="[")indices();}expression();return;}
            if(w=="Do"||w=="-"||w=="Return"){expression();return;}
            if(w=="If"){expression();if(v2){body();body();}else{statement();statement();}return;}if(w=="While"){expression();if(v2)body();else statement();return;}if(w=="Scope"){if(v2)body();else statement();return;}
            if(v2&&w=="For"){expect("Int");take();expect("From");expression();expect("To");expression();if(peek()=="Step"){take();expression();}body();return;}
            if(w=="Import"){expect("&");Token file=take();if(!file.quoted||file.text.empty())throw std::runtime_error("Import requires a literal path");imports.push_back(file.text);return;}
            if(w=="Library"){expect("&");take();return;}if(w=="Document"){take();expect("&");take();return;}if(w=="Export"){take();return;}
            if(w!="Nop"&&w!="Exit"&&w!="Break"&&w!="Gap")throw std::runtime_error(full+": Unknown prefix statement: "+w);
        };
        expect("Prefix");if(v2)take();while(pos<words.size())statement();
        for(std::string file:imports){if(file.find(':')==std::string::npos&&file[0]!='/'&&file[0]!='\\')file=full.substr(0,full.find_last_of("/\\")+1)+file;scan(file);}
    }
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
    if(version==2&&w=="(")return statement_list(t);
    if(w=="=-="){s.kind=Sequence;s.children.push_back(statement());s.children.push_back(statement());}
    else if(w=="Import"){
        if(function_depth)throw std::runtime_error("Import is a top-level declaration");require("&");Token file=take();if(!file.quoted)throw std::runtime_error("Import requires a literal path");
        std::string path=file.text;if(path.empty())throw std::runtime_error("Import path cannot be empty");if(path.find(':')==std::string::npos&&path[0]!='/'&&path[0]!='\\')path=t.file.substr(0,t.file.find_last_of("/\\")+1)+path;
        s.kind=Sequence;s.children=loader.load(path);
    }
    else if(w=="Library"){
        if(function_depth)throw std::runtime_error("Library must be at file scope");require("&");Token name=take();if(!name.quoted||!identifier(name.text)||(!p.module_name.empty()&&p.module_name!=name.text))throw std::runtime_error("Invalid or conflicting Library name");p.module_name=name.text;
    }
    else if(w=="Document"){
        if(function_depth)throw std::runtime_error("Document is a declaration");ScriptDocument doc;doc.topic=take().text;require("&");Token text=take();if(!text.quoted)throw std::runtime_error("Document requires literal text");doc.text=text.text;p.documents.push_back(doc);
    }
    else if(w=="Export"){
        if(function_depth||owner)throw std::runtime_error("Export requires a global function");s.name=take().text;s.type=-99;
    }
    else if(w=="Struct"||w=="Class"){
        if(function_depth||owner)throw std::runtime_error("Types must be file-level declarations");int id=read_type();int saved=owner;owner=id;ObjectType& type=p.object_types.at(id-6);
        if(peek()=="Extends"){take();type.base=read_type();if(!type.is_class||type.base<6||!p.object_types.at(type.base-6).is_class)throw std::runtime_error("Extends requires a Class");}
        std::string end=version==2?")":w=="Class"?"EndClass":"EndStruct";if(version==2)require("(");
        while(peek()!=end){Token item=take();int access=type.is_class?2:0;bool overridden=false,explicit_access=false;
            if(item.text=="Public"||item.text=="Protected"||item.text=="Private"){explicit_access=true;access=item.text=="Public"?0:item.text=="Protected"?1:2;item=take();}
            if(item.text=="Override"){overridden=true;item=take();}
            if(item.text=="Field"){ObjectField field;field.type=read_type();field.name=take().text;field.owner=id;field.access=access;if(!identifier(field.name))throw std::runtime_error("Invalid field name");if(!type.is_class&&access)throw std::runtime_error("Struct fields are public");for(const auto& old:type.fields)if(old.name==field.name)throw std::runtime_error("Duplicate field");type.fields.push_back(field);}
            else if(item.text=="Def"||item.text=="Init"){if(item.text=="Init"&&(overridden||(explicit_access&&access!=0)))throw std::runtime_error("Init is public and cannot use Override");if(!type.is_class)throw std::runtime_error("Struct contains fields only; use Class for methods");definition(item,access,overridden,item.text=="Init");}
            else if(item.text=="Document"){ScriptDocument doc;doc.topic=type.name+"."+take().text;require("&");Token text=take();if(!text.quoted)throw std::runtime_error("Document needs text");doc.text=text.text;p.documents.push_back(doc);}
            else throw std::runtime_error("Expected Field, Def, Init or Document");
        }
        take();owner=saved;
    }
    else if(w=="Def"){return definition(t,0,false,false);}
    else if(w=="Var"){
        s.kind=Declare;s.type=read_type();s.name=take().text;
        if(s.name=="@"){s.name=take().text;if(!identifier(s.name))throw std::runtime_error("Invalid array name");s.expressions=indices();return stmt(s,t);}
        if(!identifier(s.name))throw std::runtime_error("Invalid variable name");
        int decl=stmt(s,t);Statement assign(Assign,t.line);assign.expressions.push_back(expr(Expr(Name,0,s.name)));assign.expressions.push_back(expression());int init=stmt(assign,t);
        s=Statement(Sequence,t.line);s.children.push_back(decl);s.children.push_back(init);
    }
    else if(w=="Assign"){s.kind=Assign;s.expressions.push_back(reference());s.expressions.push_back(expression());}
    else if(w=="Do"||w=="-"){s.kind=Evaluate;s.expressions.push_back(expression());}
    else if(w=="If"){s.kind=Choice;s.expressions.push_back(expression());s.children.push_back(version==2?body():statement());s.children.push_back(version==2?body():statement());}
    else if(w=="While"){s.kind=PrefixWhile;s.expressions.push_back(expression());++loop_depth;s.children.push_back(version==2?body():statement());--loop_depth;}
    else if(version==2&&w=="For"){
        s.kind=For;s.type=N_INT;require("Int");s.name=take().text;if(!identifier(s.name))throw std::runtime_error("Invalid For variable");
        require("From");s.fields.push_back(0);s.expressions.push_back(expression());require("To");s.fields.push_back(1);s.expressions.push_back(expression());
        if(peek()=="Step"){take();s.fields.push_back(2);s.expressions.push_back(expression());}++loop_depth;s.children.push_back(body());--loop_depth;
    }
    else if(w=="Scope"){s.kind=Scope;s.children.push_back(version==2?body():statement());}
    else if(w=="Return"){if(!function_depth||in_constructor)throw std::runtime_error("Return requires a non-constructor Def");s.kind=Return;s.expressions.push_back(expression());}
    else if(w=="Break"||w=="Gap"){if(!loop_depth)throw std::runtime_error(w+" requires While");s.kind=w=="Break"?StopLoop:NextLoop;}
    else if(w=="Exit"){if(function_depth)throw std::runtime_error("Use Return to leave a Def function");s.kind=Exit;}
    else if(w!="Nop")throw std::runtime_error("Unknown prefix statement: "+w);
    return stmt(s,t);
}
int PrefixParser::definition(const Token& t,int access,bool overridden,bool constructor){
    if(function_depth)throw std::runtime_error("Nested Def is not supported");UserFunction f;f.owner=owner;f.access=constructor?0:access;f.override_method=overridden;f.constructor=constructor;
    std::string name;if(constructor){name="Init";f.type=owner;}else{name=take().text;int type=type_id(name);if(type){f.type=type;name=take().text;}}
    if((!constructor&&!identifier(name))||keywords.count(name)||types.count(name)||(!owner&&functions.count(name))||name=="Random")throw std::runtime_error("Invalid function name: "+name);
    f.name=owner?p.object_types.at(owner-6).name+"."+name:name;size_t id=p.user_functions.size();
    for(size_t i=0;i<p.user_functions.size();++i)if(p.user_functions[i].name==f.name){if(owner||!loader.repl)throw std::runtime_error("Duplicate Def: "+f.name);id=i;break;}
    if(version==2)require("(");std::set<std::string> names;while(peek()!=(version==2?")":"EndDef")){std::string param=take().text;int type=type_id(param);if(type)param=take().text;else type=N_DOUBLE;if(!identifier(param)||(owner&&(param=="Self"||param=="Base"))||!names.insert(param).second)throw std::runtime_error("Invalid parameter");f.names.push_back(param);f.types.push_back(type);}take();
    if(id==p.user_functions.size())p.user_functions.push_back(f);else p.user_functions[id]=f;if(owner){ObjectType& type=p.object_types.at(owner-6);if(constructor){if(type.constructor>=0)throw std::runtime_error("Duplicate Init");type.constructor=(int)id;}else type.methods[name]=(int)id;}
    int saved_loop=loop_depth;bool saved_ctor=in_constructor;in_constructor=constructor;loop_depth=0;++function_depth;int root=version==2?body():statement();--function_depth;loop_depth=saved_loop;in_constructor=saved_ctor;p.user_functions[id].body=root;return stmt(Statement(Empty,t.line),t);
}

}
Program ParsePrefix(const std::string& path,const N_Read& source,bool repl){
    Loader loader(repl);loader.p.prefix=true;loader.p.source=path;loader.p.origin=AbsolutePath(path);loader.scan(path,&source);loader.p.roots=loader.load(path,&source);
    for(Expr& e:loader.p.expressions)if(e.kind==Call)for(size_t i=0;i<loader.p.user_functions.size();++i)if(!loader.p.user_functions[i].owner&&e.text==loader.p.user_functions[i].name){e.kind=UserCall;e.aux=(int)i;if(!repl&&e.children.size()!=loader.p.user_functions[i].names.size())throw std::runtime_error("Function argument count: "+e.text);break;}
    Program& p=loader.p;
    std::vector<int> visited(p.object_types.size());std::function<void(int)> resolve=[&](int id){int& flag=visited.at(id-6);if(flag==2)return;if(flag==1)throw std::runtime_error("Cyclic class inheritance");flag=1;ObjectType& type=p.object_types.at(id-6);if(type.base){resolve(type.base);const ObjectType& base=p.object_types.at(type.base-6);std::vector<ObjectField> fields=base.fields;for(const auto& f:type.fields){for(const auto& b:fields)if(b.name==f.name)throw std::runtime_error("Inherited field cannot be redeclared");fields.push_back(f);}type.fields.swap(fields);auto methods=base.methods;for(const auto& m:type.methods){auto old=methods.find(m.first);const UserFunction& f=p.user_functions.at(m.second);if(old!=methods.end()){const UserFunction& b=p.user_functions.at(old->second);if(!f.override_method||b.access==2||f.types!=b.types||f.type!=b.type||f.access>b.access)throw std::runtime_error("Invalid Override: "+f.name);}else if(f.override_method)throw std::runtime_error("Override has no base method: "+f.name);methods[m.first]=m.second;}type.methods.swap(methods);if(base.constructor>=0&&!p.user_functions.at(base.constructor).types.empty())throw std::runtime_error("This version requires parameterless base constructors");}else for(const auto& m:type.methods)if(p.user_functions.at(m.second).override_method)throw std::runtime_error("Override requires a base method");flag=2;};
    for(size_t i=0;i<p.object_types.size();++i)resolve((int)i+6);
    std::fill(visited.begin(),visited.end(),0);std::function<void(int)> structure=[&](int id){if(p.object_types.at(id-6).is_class)return;int& flag=visited.at(id-6);if(flag==2)return;if(flag==1)throw std::runtime_error("Recursive value struct");flag=1;for(const auto& f:p.object_types.at(id-6).fields)if(f.type>=6)structure(f.type);flag=2;};for(size_t i=0;i<p.object_types.size();++i)structure((int)i+6);
    for(Statement& st:p.statements)if(st.type==-99){bool found=false;for(UserFunction& f:p.user_functions)if(!f.owner&&f.name==st.name){f.exported=true;found=true;if(f.type>5)throw std::runtime_error("DLL exports support primitive ABI types only");for(int t:f.types)if(t>5)throw std::runtime_error("DLL exports support primitive ABI types only");}if(!found)throw std::runtime_error("Unknown Export: "+st.name);st.type=0;st.name.clear();}
    for(auto& doc:p.documents)if(doc.topic=="Library")doc.topic=p.module_name.empty()?"script":p.module_name;
    return std::move(loader.p);
}
}
