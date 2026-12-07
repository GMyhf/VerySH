#include "verysh.h"
#include "docs.h"
#include <iostream>
#include "language_docs.h"

std::string registering_library;
namespace {
struct Document {std::string owner,text;};
std::map<std::string,Document> documents;
std::map<std::string,std::string> function_owners;
std::map<std::string,std::string> constant_owners;
std::map<std::string,std::string> script_signatures;
const char* type_name(int t){switch(t){case N_BOOL:return "Bool";case N_CHAR:return "Char";case N_INT:return "Int";case N_DOUBLE:return "Double";case N_STRING:return "String";case N_LONG:return "Long";case 127:return "Any";}return "Unknown";}
std::string signature(const std::string& name,const funcstru& f){
    std::string result="Call "+name+" ( ";
    for(size_t i=0;i<f.parameters->size();++i){int t=f.parameters->at(i);if(i)result+=" ";result+=type_name(std::abs(t));if(t<0)result+="&";}
    return result+" ) -> "+type_name(f.result_type);
}
bool __cdecl help(void* a[],void* result){std::cout<<FormatHelp(*static_cast<std::string*>(a[0]));*static_cast<bool*>(result)=false;return false;}
bool __cdecl get_doc(void* a[],void* result){*static_cast<std::string*>(result)=FormatHelp(*static_cast<std::string*>(a[0]));return false;}
bool __cdecl register_doc(void* a[],void* result){
    RegisterDocument(*static_cast<std::string*>(a[0]),*static_cast<std::string*>(a[1]));*static_cast<bool*>(result)=false;return false;
}
}
std::string CanonicalLibrary(const std::string& name){
    std::string alias=name;for(char& c:alias)c=(char)std::tolower((unsigned char)c);
    return alias=="io"||alias=="console"||alias=="output"?"io":name;
}
void ForgetFunctionDocument(const std::string& name,const std::string& owner){documents.erase(name);function_owners[name]=owner;}
std::string FunctionOwner(const std::string& name){auto it=function_owners.find(name);return it==function_owners.end()?std::string():it->second;}
void RegisterScriptSignature(const std::string& name,const std::string& signature){script_signatures[name]=signature;}
void RegisterDocument(std::string name,std::string documentation){
    if(name.empty())throw std::runtime_error("Documentation name cannot be empty");
    Document entry={registering_library,documentation};documents[name]=std::move(entry);
}
void RegisterLibraryConstant(std::string name,int value){if(name.empty())throw std::runtime_error("Constant name cannot be empty");constants[name]=value;constant_owners[name]=registering_library;}
std::string FormatHelp(const std::string& name){
    auto function=functions.find(name);auto doc=documents.find(name);
    if(function!=functions.end()){
        std::string result=signature(name,function->second)+"\n";
        result+=doc==documents.end()?"No extended documentation registered.\n":doc->second.text+"\n";
        return result;
    }
    auto script=script_signatures.find(name);if(script!=script_signatures.end())return script->second+"\n"+(doc==documents.end()?std::string():doc->second.text+"\n");
    auto constant=constants.find(name);
    if(constant!=constants.end())return doc!=documents.end()?name+"\n"+doc->second.text+"\n":name+" = "+std::to_string(constant->second)+"\n";
    std::string module=CanonicalLibrary(name),result=doc==documents.end()?std::string():name+"\n"+doc->second.text+"\n";
    for(const auto& f:functions){
        auto owner=function_owners.find(f.first);
        if(name.empty()||(owner!=function_owners.end()&&owner->second==module))result+=signature(f.first,f.second)+"\n";
    }
    for(const auto& c:constant_owners)if(name.empty()||c.second==module)result+=c.first+" = "+std::to_string(constants.at(c.first))+"\n";
    if(!result.empty())return result;
    throw std::runtime_error("No registered help topic or library: "+name);
}
void RegisterHelpFunctions(){
    RegisterDocument("syntax",LanguageSyntaxDocumentation);RegisterDocument("language",LanguageSyntaxDocumentation);RegisterDocument("core",LanguageSyntaxDocumentation);
    RegisterDocument("Import","Import ModuleName & \"path\": isolated file/package namespace. Packages use module.verysh or index.verysh; .verysh is optional. Export may publish imported submodules. Same file initializes once.");
    RegisterDocument("From","From ModuleName Value; Call From ModuleName Function ( args ); New From ModuleName Type ( args ). Nested selectors: Call From From Py Json Loads ( args ); Call From From From Py Text Regex Search ( args ). No dot access or As alias syntax.");
    RegisterDocument("Export","Export ( names ): publish module functions, globals, types or imported submodules. A Library DLL exports primitive-ABI global functions only.");
    RegisterDocument("Try","Try ( statements ) Catch Error E ( handler ). Unwinds failed calls and loops, preserves completed side effects. Error fields: Message, File, Line, Trace.");
    RegisterDocument("Throw","Throw StringExpression or Throw ErrorValue. Error StringExpression constructs an Error; rethrow preserves its recorded origin.");
    RegisterDocument("List","List ( values ): mutable reference container. ListGet L I; ListSet L I V; ListPush L V; ListPop L; ListSize L. Indices are zero-based.");
    RegisterDocument("Map","Map ( Pair StringKey Value ... ): insertion-ordered mutable reference container. MapGet M K; MapSet M K V; MapHas M K; MapRemove M K; MapSize M. Missing MapGet keys throw Error.");
    RegisterDocument("ForEach","ForEach ( Item ) ListValue ( body ); ForEach ( Index Item ) ListValue ( body ); ForEach ( Key Value ) MapValue ( body ). One Map binding receives its key. Iteration snapshots values; supports Break, Gap and Return.");
    const char* operations[][2]={{"ListGet","ListGet ListValue Index -> value"},{"ListSet","ListSet ListValue Index Value -> Bool"},{"ListPush","ListPush ListValue Value -> new Int length"},{"ListPop","ListPop ListValue -> removed last value"},{"ListSize","ListSize ListValue -> Int"},{"MapGet","MapGet MapValue StringKey -> value; throws if missing"},{"MapSet","MapSet MapValue StringKey Value -> Bool"},{"MapHas","MapHas MapValue StringKey -> Bool"},{"MapRemove","MapRemove MapValue StringKey -> Bool"},{"MapSize","MapSize MapValue -> Int"},{"Error","Error StringMessage -> Error with Message, File, Line, Trace fields"},{"Function","Function Name or Function From ModuleName Name -> script function name for ThreadStart"}};
    for(const auto& entry:operations)RegisterDocument(entry[0],std::string(entry[1])+". Fixed-arity prefix operation; do not add Call or argument parentheses.");
    Create_func("Help","bs",help);Create_func("Doc","ss",get_doc);Create_func("RegisterDoc","bss",register_doc);
    RegisterDocument("Help","Call Help ( & \"function-or-library\" ) prints registered help. Use an empty string to list loaded functions.");
    RegisterDocument("Doc","Call Doc ( & \"topic\" ) returns the formatted documentation as a String.");
    RegisterDocument("RegisterDoc","Call RegisterDoc ( & \"topic\" & \"description, parameters, and example\" ) registers or replaces a session help topic. Prefer Document declarations in library source.");
    RegisterDocument("Load","Call Load ( & \"library\" ) or Call Load ( & \"library\" False ) loads a DLL; packing defaults to the initial Compile setting. io, console and output refer to the same combined I/O module.");
}
void ClearDocuments(){for(const auto& c:constant_owners)constants.erase(c.first);documents.clear();script_signatures.clear();function_owners.clear();constant_owners.clear();registering_library.clear();}
