#ifndef VERYSH_PACKAGE_H
#define VERYSH_PACKAGE_H
#include "../include/platform.h"
#include <string>
#include <vector>

namespace native { struct Program; }
extern bool packed_library_request;
std::string AbsolutePath(const std::string& path);
std::vector<unsigned char> ReadBytes(const std::string& path);
bool RunEmbedded(int& result);
bool ReadModulePayload(const std::string& path,native::Program& program);
std::vector<unsigned char> RuntimeTemplate(bool library);
std::string PluginPath(const std::string& name);
std::string NativePluginPath(const std::string& name);
void CleanupPackedLibraries();
void UsePackedLibraries(const native::Program& program);
#ifndef VERYSH_RUNTIME_ONLY
void CollectLibrary(native::Program& program,const std::string& name);
int PublishAndRun(const std::string& source,const native::Program& program,
                  const unsigned char* image,size_t image_size,bool execute=true,const std::string& output_path="");
#endif
#endif
