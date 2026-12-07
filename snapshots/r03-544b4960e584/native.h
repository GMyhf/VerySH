#ifndef VERYSH_NATIVE_H
#define VERYSH_NATIVE_H
#include "verysh.h"

struct HeaderSetting {
    size_t line;
    bool enabled;
    HeaderSetting():line((size_t)-1),enabled(false){}
};
HeaderSetting ReadHeader(const N_Read& source);

namespace native {
enum Kind { Number, String, Name, Array, StringRef, ToString, Cast,
            Binary, Not, Random, Call };
struct Expr {
    int kind,aux;
    std::string text;
    std::vector<int> children;
    Expr(int k=Number,int a=0,const std::string& t=""):kind(k),aux(a),text(t){}
};
enum StatementKind { Empty, Block, Declare, Assign, Evaluate, If, Else,
                     For, While, Gap, Break, Exit };
struct Statement {
    int kind,line,type;
    std::string name;
    std::vector<int> expressions,children,fields;
    Statement(int k=Empty,int l=0):kind(k),line(l),type(0){}
};
struct PackedLibrary {std::string name;std::vector<unsigned char> bytes;};
struct Program {
    std::string source,origin;
    std::vector<Expr> expressions;
    std::vector<Statement> statements;
    std::vector<int> roots;
    std::vector<PackedLibrary> libraries;
    std::vector<unsigned char> code;
    unsigned int entry;
    Program():entry(0){}
};
enum Api {
    BeginExpr, ChildExpected, Literal, Variable, StringVariable, Convert,
    Stringify, Negate, RandomValue, Invoke,
    Add, Subtract, Multiply, Divide, Modulo, BitAnd, BitOr, BitXor,
    Greater, GreaterEqual, Less, LessEqual, Equal, NotEqual, And, Or,
    BeginStatement, EnterBlock, LeaveScope, DeclareVariable, AssignVariable,
    Discard, TestIf, TestElse, BeginFor, SetForField, EnterLoop,
    TestFor, AdvanceFor, EndFor, TestCondition, TestBreak, SetGap, SetBreak,
    BeginAssignment, ArgumentReady, SetLine, ApiCount
};
// Every helper catches errors: no C++ exception crosses generated stack frames.
typedef int (__cdecl *Helper)(void*,int,int);
std::vector<unsigned char> Encode(const Program& program);
Program Decode(const std::vector<unsigned char>& data);
int Execute(Program& program);
#ifndef VERYSH_RUNTIME_ONLY
Program Parse(const std::string& path,const N_Read& source);
void Generate(Program& program);
#endif
}
int CompileAndRun(const std::string& path,const N_Read& source);
#ifndef VERYSH_RUNTIME_ONLY
extern bool compile_only;
#endif
#endif
