#ifndef VERYSH_H
#define VERYSH_H
// 源码统一保存为 GBK；主程序与 DLL 必须使用兼容的 32 位 MinGW 编译器。
#include "plugin.h"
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

// Reconstructed type numbers and plugin ABI agree with the original binary.
enum { N_BOOL=1, N_CHAR=2, N_INT=3, N_DOUBLE=4, N_STRING=5 };
struct N_Object;
struct N_Value {
    int type;
    bool b;
    signed char c;
    int i;
    double d;
    std::string s;
    std::shared_ptr<N_Object> object;
    explicit N_Value(int t=N_INT):type(t),b(false),c(0),i(0),d(0){}
    double number() const;
    N_Value convert(int t) const;
    void* pointer();
    std::string text() const;
    static N_Value integer(int x);
    static N_Value real(double x);
    static N_Value boolean(bool x);
    static N_Value string(const std::string& x);
};
struct funcstru {
    Func function;
    int result_type;
    std::shared_ptr<const std::vector<int> > parameters; // Negative types denote reference parameters.
};
extern unsigned long function_generation;
extern bool initial_compile_mode;
N_Value ApplyBinary(int operation,const N_Value& left,const N_Value& right);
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
    mutable std::vector<size_t> statement_ends;
    size_t position;
public:
    N_Read():position(0){}
    void CreateRead(std::ifstream& input);
    size_t GetPos() const { return position; }
    void SetPos(size_t p) { position=p; }
    size_t Size() const { return lines.size(); }
    const std::string& Line(size_t p) const;
    const N_SourceLine& CachedLine(size_t p) const { return lines.at(p); }
    std::string First(size_t p) const;
    size_t StatementEnd(size_t p) const;
    size_t NextStatement(size_t p) const;
};
class N_Var {
public:
    struct varstru {
        int type, space;
        std::vector<int> dimensions;
        std::vector<N_Value> values;
    };
private:
    std::vector<std::map<std::string,varstru> > variables;
    std::vector<int> function_floors;
    bool visible(int i) const {return i==0||function_floors.empty()||i>=function_floors.back();}
public:
    void Create_var(const std::string& name,int type,int space,const std::vector<int>& dimensions);
    N_Value& GetVar(const std::string& name,int space,const std::vector<int>& indices);
    std::vector<N_Value>& LocalValues(const std::string& name,int space){return variables.at(space).at(name).values;}
    bool Is_var(const std::string& name,int space) const;
    bool Is_array(const std::string& name,int space) const;
    void EraseSpace(int space);
    void EnterFunctionScope(int space){function_floors.push_back(space);}
    void LeaveFunctionScope(){function_floors.pop_back();}
    void Change_var(N_Value& target,const N_Value& value) { target=value.convert(target.type); }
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
// Original object organization and spelling are retained; field layout is rebuilt.
class N_Poccess:public N_Var,public N_Level,public N_Read {
protected:
    enum Flow { NORMAL, EXIT };
private:
    N_Value Call(const std::string& name,N_Cursor& input);
    N_Value& Reference(N_Cursor& input,const std::string& name=std::string());
    void Leave();
protected:
    size_t compile_header;
public:
    bool CompileRequested() const { return initial_compile_mode; }
public:
    N_Poccess();
    bool GetString(std::string& token,N_Cursor& input);
    N_Value GetValue(N_Cursor& input);
    std::string GetStringValue(N_Cursor& input);
    N_Value GetFormatValue(int type,N_Cursor& input);
    std::vector<int> GetXyz(N_Cursor& input);
    int pocess_(bool skip=false);
};
class N_EXE:public N_Poccess {
    std::string filename;
public:
    void Start(const std::string& path);
    int Exe();
};
#endif
