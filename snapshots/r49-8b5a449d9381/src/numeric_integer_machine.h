#pragma once
// Leaf x64 kernel: only volatile GPR/XMM registers, no stack or C++ calls.
class NumericIntegerMachine {
    NumericLoopPlan& p;std::vector<unsigned char> bytes;std::map<int,size_t> labels;struct Fix{size_t at;int label;};std::vector<Fix> fixes;std::map<int,int> hot;int active=-1;static constexpr int Fail=-1,Done=-2,Yield=-3;
    void b(unsigned char n){bytes.push_back(n);}void d(unsigned n){for(int i=0;i<4;i++)b((unsigned char)(n>>(i*8)));}void rel(int label){fixes.push_back({bytes.size(),label});d(0);}void branch(unsigned char cc,int label){b(0x0f);b(cc);rel(label);}void jump(int label){b(0xe9);rel(label);}void label(int id){labels[id]=bytes.size();active=-1;}
    void load(int slot,int dest=0){if(!dest&&slot==active)return;auto found=hot.find(slot);if(found==hot.end()){b(0x8b);b((unsigned char)(0x81+dest*8));d(slot*4);}else if(found->second==11){b(0x44);b(0x89);b((unsigned char)(0xd8+dest));}else{b(0x66);b(0x0f);b(0x7e);b((unsigned char)(0xc0+found->second*8+dest));}if(!dest)active=slot;}
    void save(int slot){auto found=hot.find(slot);if(found==hot.end()){b(0x89);b(0x81);d(slot*4);}else if(found->second==11){b(0x41);b(0x89);b(0xc3);}else{b(0x66);b(0x0f);b(0x6e);b((unsigned char)(0xc0+found->second*8));}active=slot;}
    void flush(){for(const auto& pair:hot)if(pair.second==11){b(0x44);b(0x89);b(0x99);d(pair.first*4);}else{b(0x66);b(0x0f);b(0x7e);b((unsigned char)(0x81+pair.second*8));d(pair.first*4);}}
    void boolean(){b(0x85);b(0xc0);b(0x0f);b(0x95);b(0xc0);b(0x0f);b(0xb6);b(0xc0);active=-1;}
    void remainder(int divisor,int instruction,bool nonnegative){
        if(!nonnegative){b(0x41);b(0x89);b(0xc0);b(0x41);b(0xc1);b(0xf8);b(31);b(0x44);b(0x31);b(0xc0);b(0x44);b(0x29);b(0xc0);}
        if((divisor&(divisor-1))==0){b(0x25);d((unsigned)divisor-1);}
        else{int shift=0;while((1u<<(shift+1))<=(unsigned)divisor)++shift;unsigned magic=(unsigned)(((1ull<<(32+shift))+(unsigned)divisor-1)/(unsigned)divisor);b(0x41);b(0x89);b(0xc1);b(0xba);d(magic);b(0xf7);b(0xe2);b(0xc1);b(0xea);b((unsigned char)shift);b(0x69);b(0xd2);d(divisor);b(0x44);b(0x89);b(0xc8);b(0x29);b(0xd0);int corrected=10000+instruction;b(0x85);b(0xc0);branch(0x89,corrected);b(0x05);d(divisor);label(corrected);}
        if(!nonnegative){b(0x44);b(0x31);b(0xc0);b(0x44);b(0x29);b(0xc0);}
    }
public:
    NumericIntegerMachine(NumericLoopPlan& plan):p(plan){}
    bool build(){if(!p.usable||!p.maps.empty())return false;for(const auto& r:p.registers)if(r.type!=N_INT&&r.type!=N_BOOL)return false;for(const auto& op:p.instructions)if(op.op==NumericLoopPlan::Div)return false;
        std::vector<std::pair<int,int>> candidates;for(const auto& binding:p.bindings){int count=0;for(const auto& op:p.instructions){if(op.op<=NumericLoopPlan::Or)count+=(op.a==binding.reg)+(op.b==binding.reg);if(op.op==NumericLoopPlan::Store||op.op==NumericLoopPlan::Move)count+=(op.a==binding.reg)+(op.out==binding.reg);if(op.op==NumericLoopPlan::JumpFalse)count+=op.a==binding.reg;}candidates.push_back({count,binding.reg});}std::sort(candidates.rbegin(),candidates.rend());for(size_t i=0;i<std::min(size_t(3),candidates.size());i++)hot[candidates[i].second]=i==0?11:2+(int)i;
        for(const auto& pair:hot)if(pair.second==11){b(0x44);b(0x8b);b(0x99);d(pair.first*4);}else{b(0x66);b(0x0f);b(0x6e);b((unsigned char)(0x81+pair.second*8));d(pair.first*4);}b(0x41);b(0xba);d(4096);
        std::set<int> targets{p.loop_label};std::vector<int> reads(p.registers.size());for(const auto& op:p.instructions){if(op.op==NumericLoopPlan::Jump||op.op==NumericLoopPlan::JumpFalse)targets.insert(op.out);if(op.op<=NumericLoopPlan::Or){reads[op.a]++;reads[op.b]++;}else if(op.op==NumericLoopPlan::Store||op.op==NumericLoopPlan::Move||op.op==NumericLoopPlan::JumpFalse)reads[op.a]++;}
        for(size_t i=0;i<p.instructions.size();++i){if(targets.count((int)i))label((int)i);else labels[(int)i]=bytes.size();const auto& op=p.instructions[i];
            if(op.op==NumericLoopPlan::Mark)continue;
            if(op.op==NumericLoopPlan::Jump){if(op.out==p.loop_label){b(0x41);b(0xff);b(0xca);branch(0x84,Yield);}jump(op.out);continue;}
            if(op.op==NumericLoopPlan::JumpFalse){load(op.a);b(0x85);b(0xc0);branch(0x84,op.out);continue;}
            if(op.op==NumericLoopPlan::Store||op.op==NumericLoopPlan::Move){load(op.a);if(op.op==NumericLoopPlan::Store){auto from=p.registers[op.a],to=p.registers[op.out];if((from.type==N_BOOL||to.type==N_BOOL)&&(from.min<0||from.max>1))boolean();}save(op.out);continue;}
            if(op.op>NumericLoopPlan::Or)return false;
            auto right=p.registers[op.b];bool immediate=right.constant;
            bool swapped=active==op.b&&(op.op==NumericLoopPlan::Add||op.op==NumericLoopPlan::Mul||op.op==NumericLoopPlan::BitAnd||op.op==NumericLoopPlan::BitOr||op.op==NumericLoopPlan::BitXor);
            if(swapped){load(op.a,2);immediate=false;}else{load(op.a);if(!immediate)load(op.b,2);}
            if(op.op>=NumericLoopPlan::Greater&&op.op<=NumericLoopPlan::NotEqual){if(immediate){b(0x3d);d((unsigned)(int)right.initial);}else{b(0x39);b(0xd0);}static const unsigned char conditions[]={0x9f,0x9d,0x9c,0x9e,0x94,0x95},inverse[]={0x8e,0x8c,0x8d,0x8f,0x85,0x84};
                if(i+1<p.instructions.size()&&p.instructions[i+1].op==NumericLoopPlan::JumpFalse&&p.instructions[i+1].a==op.out&&!targets.count((int)i+1)&&reads[op.out]==1){labels[(int)i+1]=bytes.size();branch(inverse[op.op-NumericLoopPlan::Greater],p.instructions[i+1].out);++i;continue;}
                b(0x0f);b(conditions[op.op-NumericLoopPlan::Greater]);b(0xc0);b(0x0f);b(0xb6);b(0xc0);save(op.out);continue;
            }
            if(op.op==NumericLoopPlan::Mod){if(immediate&&right.initial>=1){remainder((int)right.initial,(int)i,p.registers[op.a].min>=0);}else{if(immediate){b(0xba);d((unsigned)(int)right.initial);}b(0x41);b(0x89);b(0xd0);b(0x45);b(0x85);b(0xc0);branch(0x84,Fail);b(0x3d);d(0x80000000u);int safe=20000+(int)i;branch(0x85,safe);b(0x41);b(0x83);b(0xf8);b(0xff);branch(0x84,Fail);label(safe);b(0x99);b(0x41);b(0xf7);b(0xf8);b(0x89);b(0xd0);}save(op.out);continue;}
            if(op.op==NumericLoopPlan::And||op.op==NumericLoopPlan::Or){if(immediate){b(0xba);d((unsigned)(int)right.initial);}boolean();b(0x85);b(0xd2);b(0x0f);b(0x95);b(0xc2);b(0x0f);b(0xb6);b(0xd2);b(op.op==NumericLoopPlan::And?0x21:0x09);b(0xd0);save(op.out);continue;}
            if(immediate){if(op.op==NumericLoopPlan::Mul){b(0x69);b(0xc0);d((unsigned)(int)right.initial);}else{b(op.op==NumericLoopPlan::Add?0x05:op.op==NumericLoopPlan::Sub?0x2d:op.op==NumericLoopPlan::BitAnd?0x25:op.op==NumericLoopPlan::BitOr?0x0d:0x35);d((unsigned)(int)right.initial);}}
            else if(op.op==NumericLoopPlan::Mul){b(0x0f);b(0xaf);b(0xc2);}else{b(op.op==NumericLoopPlan::Add?0x01:op.op==NumericLoopPlan::Sub?0x29:op.op==NumericLoopPlan::BitAnd?0x21:op.op==NumericLoopPlan::BitOr?0x09:0x31);b(0xd0);}
            if(op.op<=NumericLoopPlan::Mul){const auto& range=p.registers[op.out];if(range.min<INT_MIN||range.max>INT_MAX)branch(0x80,Fail);}save(op.out);
        }
        label((int)p.instructions.size());label(Done);flush();b(0xb8);d(1);b(0xc3);label(Yield);flush();b(0xb8);d(2);b(0xc3);label(Fail);b(0x31);b(0xc0);b(0xc3);
        if(bytes.size()>65536)return false;for(const auto& fix:fixes){auto target=labels.find(fix.label);if(target==labels.end())return false;unsigned relative=(unsigned)(target->second-fix.at-4);for(int j=0;j<4;j++)bytes[fix.at+j]=(unsigned char)(relative>>(8*j));}
        void* code=VirtualAlloc(nullptr,bytes.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!code)return false;std::memcpy(code,bytes.data(),bytes.size());DWORD previous;if(!VirtualProtect(code,bytes.size(),PAGE_EXECUTE_READ,&previous)||!FlushInstructionCache(GetCurrentProcess(),code,bytes.size())){VirtualFree(code,0,MEM_RELEASE);return false;}p.code=code;p.code_size=bytes.size();p.integer_code=true;return true;
    }
};
