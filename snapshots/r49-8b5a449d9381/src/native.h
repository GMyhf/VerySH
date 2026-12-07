#ifndef VERYSH_NATIVE_H
#define VERYSH_NATIVE_H
#include "verysh.h"
#include "../include/abi.h"
#include "ir.h"

struct HeaderSetting {
    size_t line;
    bool enabled;
    HeaderSetting():line((size_t)-1),enabled(false){}
};
HeaderSetting ReadHeader(const N_Read& source);
void RegisterRuntimeFunctions();
void SetRuntimeArguments(int argc,char** argv,int start);
const std::vector<std::string>& RuntimeArguments();

namespace native {
bool DebugRequested();
void SetModuleHost(class Module*,const VshHost&);
void RegisterThreadFunctions();
enum Kind { Number, String, Name, Array, StringRef, ToString, Cast,
            Binary, Not, Random, Call, UserCall, NewObject, Member, MethodCall, SelfValue, BaseValue, NullValue, IsNullValue, IsAValue, Collection,FunctionValue,LambdaValue,ValueCall,CodeValue,ParseCodeValue,CompileValue,LoadArtifactValue,DynamicCall,ForeignCall };
enum BuiltinType { ListType=6,MapType=7,ErrorType=8,LongType=9,FuncType=10,CodeType=11,ArtifactType=12,ModuleType=13,PythonType=14,NativeType=15,AnyValue=127 };
enum CollectionOp { MakeList,MakeMap,ListGet,ListSet,ListPush,ListPop,ListSize,MapGet,MapSet,MapHas,MapRemove,MapSize,MakeError };
struct Expr {
    int kind,aux;
    std::string text;
    std::string space;
    std::vector<int> children;
    Expr(int k=Number,int a=0,const std::string& t=""):kind(k),aux(a),text(t){}
};
enum StatementKind { Empty, Block, Declare, Assign, Evaluate, If, Else,
                     For, While, Gap, Break, Exit, Sequence, Choice, Return, PrefixWhile, Scope, StopLoop, NextLoop, TryCatch, Throw, ForEach };
struct Statement {
    int kind,line,type;
    std::string name;
    std::vector<std::string> bindings;
    std::vector<int> expressions,children,fields;
    Statement(int k=Empty,int l=0):kind(k),line(l),type(0){}
};
struct PackedLibrary {std::string name;std::vector<unsigned char> bytes;};
struct DebugSpan {std::string file;size_t start=0,end=0;int line=1;};
struct UserFunction {
    std::string name;
    int type,body,owner,access;
    bool override_method,constructor,exported;
    unsigned int entry;
    std::vector<std::string> names;
    std::vector<int> types;
    std::vector<std::string> captures;
    std::string source;
    UserFunction():type(N_DOUBLE),body(-1),owner(0),access(0),override_method(false),constructor(false),exported(false),entry(0){}
};
struct ObjectField {std::string name;int type,owner,access;};
struct ObjectType {
    std::string name;bool is_class;int base,constructor;
    std::vector<ObjectField> fields;std::map<std::string,int> methods;
    ObjectType():is_class(false),base(0),constructor(-1){}
};
struct ScriptDocument {std::string topic,text;};
struct SourceModule {
    std::string prefix,path;
    std::map<std::string,std::string> imports;
    std::vector<std::string> exports;
};
struct Program {
    // Source-session metadata only; standalone artifacts keep their existing ABI.
    std::vector<DebugSpan> debug_expressions,debug_statements;
    std::map<std::string,std::string> debug_sources;
    struct UnwindEntry {unsigned begin,end,info;};
    std::vector<UnwindEntry> unwind;
    std::string source,origin;
    std::vector<Expr> expressions;
    std::vector<Statement> statements;
    std::vector<int> roots;
    std::vector<PackedLibrary> libraries;
    std::vector<UserFunction> user_functions;
    std::vector<ObjectType> object_types;
    std::vector<ScriptDocument> documents;
    std::vector<SourceModule> modules;
    std::string module_name;
    std::string definitions;
    std::map<std::string,std::string> definition_sources;
    std::string initial_graph;
    std::string entry_function;
    std::vector<std::string> locations;
    int target_bits=sizeof(void*)*8;
    bool prefix;
    IR ir;
    std::vector<unsigned char> code;
    unsigned int entry;
    Program():prefix(false),entry(0){}
};
enum Api {
    BeginExpr, ChildExpected, Literal, Variable, StringVariable, Convert,
    Stringify, Negate, RandomValue, Invoke,
    Add, Subtract, Multiply, Divide, Modulo, BitAnd, BitOr, BitXor,
    Greater, GreaterEqual, Less, LessEqual, Equal, NotEqual, And, Or,
    BeginStatement, EnterBlock, LeaveScope, DeclareVariable, AssignVariable,
    Discard, TestIf, TestElse, BeginFor, SetForField, EnterLoop,
    TestFor, AdvanceFor, EndFor, TestCondition, TestBreak, SetGap, SetBreak,
    BeginAssignment, ArgumentReady, SetLine, EnterFunction, LeaveFunction, ReturnExpected, SetReturn, ObjectOperation,
    EnterTry,CatchError,LeaveTry,RaiseError,EnterEach,NextEach,LeaveEach,FusedValue,FusedStatement,FusedStatus,ApiCount
};
// Every helper catches errors: no C++ exception crosses generated stack frames.
typedef int (__cdecl *Helper)(void*,int,int);
std::vector<unsigned char> Encode(const Program& program);
Program Decode(const std::vector<unsigned char>& data);
int Execute(Program& program);
class Module;
Module* OpenModule(Program& program);
void CallModule(Module* module,int function,void* arguments[],void* result);
void CloseModule(Module* module);
std::string CallModuleJson(Module*,const std::string&,const std::string&);
#ifndef VERYSH_RUNTIME_ONLY
bool IsPrefix(const N_Read& source);
Program ParsePrefix(const std::string& path,const N_Read& source,bool repl=false);
std::vector<std::string> ReplNames(Module* module);
void Generate(Program& program);
int UpdateRepl(Module* module,Program program,size_t first_root);
#endif
}
#ifndef VERYSH_RUNTIME_ONLY
int RunRepl();
#endif
int CompileAndRun(const std::string& path,const N_Read& source);
#ifndef VERYSH_RUNTIME_ONLY
extern bool compile_only;
extern bool compile_dll;
#endif
#endif
