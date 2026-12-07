#ifndef VERYSH_H

#define VERYSH_H

// UTF-8 source and runtime text. Native targets are built separately for x86/x64.

#include "../include/plugin.h"

#include "lex.h"

#include <algorithm>

#include <cctype>

#include <cstdlib>

#include <cstdint>

#include <fstream>

#include <iostream>

#include <map>

#include <memory>

#include <sstream>

#include <stdexcept>

#include <vector>
#include <deque>



// Reconstructed type numbers and plugin ABI agree with the original binary.

enum { N_BOOL=1, N_CHAR=2, N_INT=3, N_DOUBLE=4, N_STRING=5,N_LONG=9 };

struct N_Object;

struct N_Value {

    int type;
    bool dynamic;
    bool external;

    bool b;

    signed char c;

    int i;
    long long l;

    double d;

    std::string s;

    std::shared_ptr<N_Object> object;

    explicit N_Value(int t=N_INT):type(t==127?0:t),dynamic(t==127),external(false),b(false),c(0),i(0),l(0),d(0){}

    double number() const;

    N_Value convert(int t) const;

    void* pointer();

    std::string text() const;

    static N_Value integer(int x);
    static N_Value long_integer(long long x);

    static N_Value real(double x);

    static N_Value boolean(bool x);

    static N_Value string(std::string x);

};

struct funcstru {

    Func function;

    int result_type;

    std::shared_ptr<const std::vector<int> > parameters; // Negative types denote reference parameters.

};

extern unsigned long function_generation;
extern std::map<std::string,unsigned> function_effects;
void RegisterFunctionEffects(std::string name,unsigned effects);

extern bool initial_compile_mode;

N_Value ApplyBinary(int operation,const N_Value& left,const N_Value& right);
bool IsStructValue(const N_Value& value);
// Consume an expression-owned value; borrowed structs still copy by value.
N_Value ConvertOwned(N_Value value,int type);

int SignatureType(char c);

std::string PluginPath(const std::string& name);

void CleanupPackedLibraries();

extern std::map<std::string,funcstru> functions;

extern std::map<std::string,int> keywords, operators, constants, types;

void Create_func(std::string name,std::string signature,Func function);

bool LoadDll(void* a[],void* result);

void initfunc();

void initk();

void CloseDlls();



class N_Read {

    std::vector<N_SourceLine> lines;

public:

    void CreateRead(std::istream& input);

    size_t Size() const { return lines.size(); }

    const std::string& Line(size_t p) const;

    const N_SourceLine& CachedLine(size_t p) const { return lines.at(p); }

    std::string First(size_t p) const;

    size_t StatementEnd(size_t p) const;

};

class N_Var {

public:

    struct varstru {
        N_Value* alias=nullptr;

        int type, space;

        std::vector<int> dimensions;

        std::vector<N_Value> values;

    };

private:

    std::deque<std::map<std::string,varstru> > variables;

    std::vector<int> function_floors;

    unsigned long revision=0;

    bool visible(int i) const {return i==0||function_floors.empty()||i>=function_floors.back();}

public:

    void Create_var(const std::string& name,int type,int space,const std::vector<int>& dimensions);
    void BindCaptured(const std::string& name,int space,N_Value& value){Create_var(name,value.type,space,{});variables.at(space).at(name).alias=&value;}

    N_Value& GetVar(const std::string& name,int space,const std::vector<int>& indices);
    N_Value* ResolveVar(const std::string& name,int space,const std::vector<int>& indices,bool expression_form);

    std::vector<N_Value>& LocalValues(const std::string& name,int space){return variables.at(space).at(name).values;}

    bool Is_var(const std::string& name,int space) const;
    bool OwnsValue(const std::string& name,int space,const N_Value* value)const {
        if(space<0||(size_t)space>=variables.size())return false;
        auto found=variables[space].find(name);return found!=variables[space].end()&&!found->second.alias&&found->second.values.size()==1&&&found->second.values[0]==value;
    }


    bool Is_array(const std::string& name,int space) const;

    void EraseSpace(int space);

    void EnterFunctionScope(int space){++revision;function_floors.push_back(space);}
    const std::deque<std::map<std::string,varstru>>& DebugVariables()const{return variables;}
    unsigned long Revision()const{return revision;}

    void LeaveFunctionScope(){++revision;function_floors.pop_back();}

    void Change_var(N_Value& target,N_Value value) {
        bool any=target.dynamic;
        // Equal type tags do not imply reference semantics. Keep the move path
        // for scalars and reference objects; Struct must use ObjectConvert.
        if(!any&&target.type==value.type&&(value.type<=N_STRING||value.type==N_LONG||!IsStructValue(value))){target=std::move(value);target.dynamic=false;return;}
        target=ConvertOwned(std::move(value),any?127:target.type);target.dynamic=any;
    }

};

class N_Level {

protected:

    struct levelstru {

        int type;

        size_t start;

        bool flags[3];

        levelstru(int t,size_t p):type(t),start(p){flags[0]=flags[1]=flags[2]=false;}

    };

    std::vector<levelstru> levels;

public:

    void level_create(int type,size_t position) { levels.push_back(levelstru(type,position)); }

    void level_delete() { levels.pop_back(); }

    int get_num() const { return (int)levels.size()-1; }

    bool get_f(int level,int flag) const { return levels.at(level).flags[flag]; }

    void set_f(int level,int flag,bool value) { levels.at(level).flags[flag]=value; }

};

// Runtime state combines lexical variables, scopes and source storage.

class N_Poccess:public N_Var,public N_Level,public N_Read {

public:

    N_Poccess();

};

#endif

