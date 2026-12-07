#ifndef VERYSH_DOCUMENTS_H
#define VERYSH_DOCUMENTS_H
#include <string>
extern std::string registering_library;
std::string CanonicalLibrary(const std::string& name);
void ForgetFunctionDocument(const std::string& name,const std::string& owner);
void RegisterDocument(std::string name,std::string documentation);
void RegisterLibraryConstant(std::string name,int value);
std::string FormatHelp(const std::string& name);
bool HasCoreHelpTopic(const std::string& name);
void RegisterHelpFunctions();
void ClearDocuments();
std::string FunctionOwner(const std::string& name);
void RegisterScriptSignature(const std::string& name,const std::string& signature);
#endif
