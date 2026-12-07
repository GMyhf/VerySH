#ifndef VERYSH_NATIVE_H
#define VERYSH_NATIVE_H
#include "verysh.h"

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
void RegisterThreadFunctions();
enum Kind { Number, String, Name, Array, StringRef, ToString, Cast,
            Binary, Not, Random, Call, UserCall };
struct Expr {
    int kind,aux;
    std::string text;
    std::vector<int> children;
    Expr(int k=Number,int a=0,const std::string& t=""):kind(k),aux(a),text(t){}
};
enum StatementKind { Empty, Block, Declare, Assign, Evaluate, If, Else,
                     For, While, Gap, Break, Exit, Sequence, Choice, Return, PrefixWhile, Scope, StopLoop, NextLoop };
struct Statement {
    int kind,line,type;
    std::string name;
    std::vector<int> expressions,children,fields;
    Statement(int k=Empty,int l=0):kind(k),line(l),type(0){}
};
struct PackedLibrary {std::string name;std::vector<unsigned char> bytes;};
struct UserFunction {
    std::string name;
    int type,body;
    unsigned int entry;
    std::vector<std::string> names;
    std::vector<int> types;
    UserFunction():type(N_DOUBLE),body(-1),entry(0){}
};
struct Program {
    std::string source,origin;
    std::vector<Expr> expressions;
    std::vector<Statement> statements;
    std::vector<int> roots;
    std::vector<PackedLibrary> libraries;
    std::vector<UserFunction> user_functions;
    std::vector<std::string> locations;
    bool prefix;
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
    BeginAssignment, ArgumentReady, SetLine, EnterFunction, LeaveFunction, ReturnExpected, SetReturn, ApiCount
};
// Every helper catches errors: no C++ exception crosses generated stack frames.
typedef int (__cdecl *Helper)(void*,int,int);
std::vector<unsigned char> Encode(const Program& program);
Program Decode(const std::vector<unsigned char>& data);
int Execute(Program& program);
#ifndef VERYSH_RUNTIME_ONLY
Program Parse(const std::string& path,const N_Read& source);
bool IsPrefix(const N_Read& source);
Program ParsePrefix(const std::string& path,const N_Read& source);
void Generate(Program& program);
#endif
}
int CompileAndRun(const std::string& path,const N_Read& source);
#ifndef VERYSH_RUNTIME_ONLY
extern bool compile_only;
#endif
#endif
