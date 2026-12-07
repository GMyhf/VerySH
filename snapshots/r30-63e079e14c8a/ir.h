#ifndef VERYSH_IR_H
#define VERYSH_IR_H
#include <vector>
namespace native {
enum class IROp { Bind,Start,End,Immediate,Jump,Equal,NotEqual,Compare,Save,Restore,Helper,Call,Decode };
struct IRInstruction {IROp op;int a,b,c;bool flag;IRInstruction(IROp o,int x=0,int y=0,int z=0,bool f=false):op(o),a(x),b(y),c(z),flag(f){}};
struct IR {std::vector<IRInstruction> instructions;int labels=0,entry=0;std::vector<int> functions;};
}
#endif
