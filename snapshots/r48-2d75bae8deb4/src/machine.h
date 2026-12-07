#ifndef VERYSH_MACHINE_H
#define VERYSH_MACHINE_H
#include "ir.h"
namespace native {
class Machine {
    Program& p;bool x64;std::vector<unsigned char> code;std::vector<size_t> labels;
    struct Fix {size_t at;int target;};std::vector<Fix> fixes;int error=0,ret=0;
    void b(unsigned char x){code.push_back(x);}void d(unsigned int x){for(int i=0;i<4;++i)b((unsigned char)(x>>(i*8)));}
    void rel(int target){fixes.push_back({code.size(),target});d(0);}
    void jump(int target){b(0xe9);rel(target);}void eq(int target){b(0x0f);b(0x84);rel(target);}
    void fail(){b(0x85);b(0xc0);eq(error);}
    void context(){if(x64){b(0x48);b(0x89);b(0xd9);}else{b(0x89);b(0x1c);b(0x24);}}
    void immSlot(int offset,int value){b(0xc7);b(0x44);b(0x24);b((unsigned char)offset);d(value);}
    void save(){b(0x89);b(0x44);b(0x24);b(x64?32:12);}void restore(){b(0x8b);b(0x44);b(0x24);b(x64?32:12);}
public:
    Machine(Program& program,bool wide):p(program),x64(wide){}
    void emit(const IR& ir){p.unwind.clear();labels.assign(ir.labels,(size_t)-1);
        for(const auto& i:ir.instructions)switch(i.op){
        case IROp::Bind:labels.at(i.a)=code.size();break;
        case IROp::Start:
            labels.at(i.a)=code.size();error=i.b;ret=i.c;b(0x55);
            if(x64){p.unwind.push_back({(unsigned)code.size()-1,0,0});b(0x53);b(0x48);b(0x83);b(0xec);b(56);b(0x48);b(0x8d);b(0x6c);b(0x24);b(64);b(0x48);b(0x89);b(0xcb);b(0x89);b(0x54);b(0x24);b(40);}
            else{b(0x89);b(0xe5);b(0x53);b(0x83);b(0xe4);b(0xf0);b(0x83);b(0xec);b(16);b(0x8b);b(0x5d);b(8);}break;
        case IROp::End:
            b(0xb8);d(1);jump(ret);labels.at(error)=code.size();b(0x31);b(0xc0);labels.at(ret)=code.size();
            if(x64){b(0x48);b(0x8d);b(0x65);b(0xf8);}else{b(0x8d);b(0x65);b(0xfc);}b(0x5b);b(0x5d);b(0xc3);if(x64)p.unwind.back().end=(unsigned)code.size();break;
        case IROp::Immediate:b(0xb8);d(i.a);break;
        case IROp::Jump:jump(i.a);break;
        case IROp::Equal:eq(i.a);break;
        case IROp::NotEqual:b(0x0f);b(0x85);rel(i.a);break;
        case IROp::Compare:b(0x83);b(0xf8);b((unsigned char)i.a);break;
        case IROp::Save:save();break;case IROp::Restore:restore();break;
        case IROp::Decode:b(0x2d);d(128);break;
        case IROp::Helper:
            context();if(x64){b(0xba);d(i.b);if(i.flag){b(0x44);b(0x8b);b(0x44);b(0x24);b(40);}else{b(0x41);b(0xb8);d(i.c);}b(0x48);b(0x8b);b(3);}
            else{immSlot(4,i.b);if(i.flag){b(0x8b);b(0x45);b(12);b(0x89);b(0x44);b(0x24);b(8);}else immSlot(8,i.c);b(0x8b);b(3);}
            b(0xff);b(0x90);d(i.a*(x64?8:4));fail();break;
        case IROp::Call:
            context();if(x64){if(i.flag){b(0x89);b(0xc2);}else{b(0xba);d(i.b);}}
            else if(i.flag){b(0x89);b(0x44);b(0x24);b(4);}else immSlot(4,i.b);
            b(0xe8);rel(i.a);if(i.c)fail();break;
        }
        if(code.size()>INT_MAX)throw std::runtime_error("Native image exceeds relative addressing");
        for(const auto& f:fixes){if(labels.at(f.target)==(size_t)-1)throw std::runtime_error("Unbound IR label");unsigned int value=(unsigned int)(labels[f.target]-f.at-4);for(int j=0;j<4;++j)code[f.at+j]=(unsigned char)(value>>(8*j));}
        if(x64){while(code.size()%4)b(0);unsigned info=(unsigned)code.size();for(unsigned char value:{1,11,4,0x45,11,3,6,0x62,2,0x30,1,0x50})b(value);for(auto& entry:p.unwind)entry.info=info;}
        p.entry=(unsigned int)labels.at(ir.entry);for(size_t i=0;i<p.user_functions.size();++i)p.user_functions[i].entry=(unsigned int)labels.at(ir.functions.at(i));p.code.swap(code);
    }
};
}
#endif
