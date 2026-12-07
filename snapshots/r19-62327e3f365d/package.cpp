// Shared packaging for PE, ELF and Mach-O. Only image inspection, crypto and
// process launching are platform services; the payload and runtime are identical.
#include "native.h"
#include "package.h"
#include "docs.h"
#include <cstring>
#include <set>
#include <climits>
#include <random>
#ifdef _WIN32
#include <wincrypt.h>
#else
#include <openssl/sha.h>
#include <sys/stat.h>
#endif
bool packed_library_request=false;
namespace {
const char magic[]="VERYSH-X86-AOT1!";
constexpr size_t footer_size=52;
std::map<std::string,const native::PackedLibrary*> packed;
std::string extracted_directory;
std::vector<std::string> extracted_files;
std::runtime_error windows_error(const std::string& action){return std::runtime_error(action+": "+vsh::library_error());}
unsigned u32(const std::vector<unsigned char>& b,size_t p){if(p>b.size()||b.size()-p<4)throw std::runtime_error("Truncated binary");unsigned n=0;for(int i=0;i<4;++i)n|=(unsigned)b[p+i]<<(8*i);return n;}
unsigned u16(const std::vector<unsigned char>& b,size_t p){if(p>b.size()||b.size()-p<2)throw std::runtime_error("Truncated binary");return b[p]|(unsigned)b[p+1]<<8;}
std::string filename(const std::string& path){return std::filesystem::u8path(path).filename().u8string();}
std::string lower(std::string s){for(char& c:s)c=(char)std::tolower((unsigned char)c);return s;}
std::string identity(const std::string& s){
#ifdef _WIN32
 return lower(s);
#else
 return s;
#endif
}
std::vector<unsigned char> digest(const unsigned char* data,size_t size){std::vector<unsigned char> result(32);
#ifdef _WIN32
 HCRYPTPROV provider=0;HCRYPTHASH hash=0;if(!CryptAcquireContextA(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))throw windows_error("Cannot acquire SHA-256 provider");bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=0;if(ok)ok=CryptHashData(hash,data,(DWORD)size,0)!=0;DWORD count=32;if(ok)ok=CryptGetHashParam(hash,HP_HASHVAL,result.data(),&count,0)!=0;if(hash)CryptDestroyHash(hash);CryptReleaseContext(provider,0);if(!ok||count!=32)throw std::runtime_error("Cannot hash payload");
#else
 if(!SHA256(data,size,result.data()))throw std::runtime_error("Cannot hash payload");
#endif
 return result;
}
bool payload(const std::vector<unsigned char>& file,std::vector<unsigned char>& data){if(file.size()<footer_size)return false;size_t start=file.size()-footer_size;if(std::memcmp(file.data()+start,magic,16))return false;size_t length=u32(file,start+16);if(length>start)throw std::runtime_error("Invalid payload size");size_t offset=start-length;auto hash=digest(file.data()+offset,length);if(std::memcmp(hash.data(),file.data()+start+20,32))throw std::runtime_error("Native payload checksum mismatch");data.assign(file.begin()+offset,file.begin()+start);return true;}
void write_all(const std::string& path,const std::vector<unsigned char>& data,std::vector<std::string>& owned){
 owned.push_back(path);
#ifdef _WIN32
 HANDLE file=CreateFileW(vsh::wide(path).c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);if(file==INVALID_HANDLE_VALUE){owned.pop_back();throw std::runtime_error("Cannot create "+path);}struct Close{HANDLE h;~Close(){CloseHandle(h);}}close{file};for(size_t p=0;p<data.size();){DWORD n=0,amount=(DWORD)std::min<size_t>(1048576,data.size()-p);if(!WriteFile(file,data.data()+p,amount,&n,nullptr)||n!=amount)throw std::runtime_error("Cannot write "+path);p+=n;}if(!FlushFileBuffers(file))throw std::runtime_error("Cannot flush "+path);
#else
 int file=open(path.c_str(),O_CREAT|O_EXCL|O_WRONLY|O_CLOEXEC,0700);if(file<0){owned.pop_back();throw std::runtime_error("Cannot create "+path);}struct Close{int fd;~Close(){::close(fd);}}close{file};for(size_t p=0;p<data.size();){ssize_t n=write(file,data.data()+p,data.size()-p);if(n<0&&errno==EINTR)continue;if(n<=0)throw std::runtime_error("Cannot write "+path);p+=n;}if(fsync(file))throw std::runtime_error("Cannot flush "+path);
#endif
}
std::string temporary_directory(){std::random_device random;for(int i=0;i<16;++i){auto dir=std::filesystem::temp_directory_path()/("verysh-"+std::to_string(vsh::process_id())+"-"+std::to_string(random()));if(std::filesystem::create_directory(dir)){std::filesystem::permissions(dir,std::filesystem::perms::owner_all,std::filesystem::perm_options::replace);return dir.u8string();}}throw std::runtime_error("Cannot create temporary directory");}
void extract(){if(!extracted_directory.empty())return;extracted_directory=temporary_directory();for(const auto& item:packed)write_all((std::filesystem::u8path(extracted_directory)/(item.second->name+vsh::library_suffix())).u8string(),item.second->bytes,extracted_files);}

#ifndef VERYSH_RUNTIME_ONLY
#ifdef _WIN32
class PeImage {
    const std::vector<unsigned char>& bytes;
    size_t optional,sections,directory;unsigned int section_count,optional_size;
    size_t offset(unsigned int rva,size_t need)const{
        unsigned int headers=u32(bytes,optional+60);
        if(rva<headers&&rva<=bytes.size()&&need<=bytes.size()-rva)return rva;
        for(unsigned int i=0;i<section_count;++i){size_t section=sections+i*40;
            unsigned int address=u32(bytes,section+12),size=u32(bytes,section+16),raw=u32(bytes,section+20);
            if(rva>=address&&(size_t)(rva-address)<=size&&need<=size-(rva-address)){
                size_t p=(size_t)raw+(rva-address);if(p<=bytes.size()&&need<=bytes.size()-p)return p;
            }
        }
        throw std::runtime_error("DLL import RVA is not backed by file data");
    }
    std::string name(unsigned int rva)const{
        std::string s;for(;;){size_t p=offset(rva++,1);char c=(char)bytes[p];if(!c)return s;s+=c;}
    }
public:
    explicit PeImage(const std::vector<unsigned char>& b):bytes(b){
        if(u16(bytes,0)!=0x5a4d)throw std::runtime_error("Library is not a PE image");size_t pe=u32(bytes,60);
        if(pe>bytes.size()||bytes.size()-pe<24||u32(bytes,pe)!=0x4550||u16(bytes,pe+4)!=(sizeof(void*)==8?IMAGE_FILE_MACHINE_AMD64:IMAGE_FILE_MACHINE_I386))
            throw std::runtime_error("Packed library must match the runtime architecture");
        section_count=u16(bytes,pe+6);optional_size=u16(bytes,pe+20);optional=pe+24;
        if(optional_size<(sizeof(void*)==8?240:224)||optional>bytes.size()||optional_size>bytes.size()-optional||u16(bytes,optional)!=(sizeof(void*)==8?0x20b:0x10b))
            throw std::runtime_error("Invalid PE32 optional header");
        directory=optional+(sizeof(void*)==8?112:96);sections=optional+optional_size;if(section_count>(bytes.size()-sections)/40)throw std::runtime_error("Truncated PE section table");
        if(!(u16(bytes,pe+22)&IMAGE_FILE_DLL))throw std::runtime_error("Packed image is not a DLL");
        if(u32(bytes,directory+104)||u32(bytes,directory+108))throw std::runtime_error("Delay-import DLL packaging is not supported; use an external DLL");
    }
    std::vector<std::string> imports()const{
        std::vector<std::string> result;unsigned int rva=u32(bytes,directory+8),size=u32(bytes,directory+12);
        if(!rva&&!size)return result;
        for(size_t n=0;n+20<=size;n+=20){size_t p=offset(rva+(unsigned int)n,20);bool zero=true;for(int i=0;i<20;++i)zero=zero&&bytes[p+i]==0;
            if(zero)return result;result.push_back(name(u32(bytes,p+12)));}
        throw std::runtime_error("Unterminated DLL import table");
    }
};
void collect(native::Program& program,const std::string& logical_name,const std::string& path){
    std::string basename=lower(filename(logical_name));
    std::vector<unsigned char> bytes=ReadBytes(path);PeImage image(bytes);
    for(const auto& library:program.libraries){
        if(lower(filename(library.name))==basename){if(library.bytes!=bytes)throw std::runtime_error("Packed DLL basename conflict: "+basename);return;}
    }
    native::PackedLibrary library;library.name=logical_name;library.bytes.swap(bytes);program.libraries.push_back(std::move(library));
    // Recreate the reader after moving its backing storage.
    std::vector<std::string> dependencies=PeImage(program.libraries.back().bytes).imports();
    char system[MAX_PATH+1];UINT count=GetSystemDirectoryA(system,MAX_PATH+1);if(!count||count>MAX_PATH)throw windows_error("Cannot locate system DLLs");
    std::string absolute=AbsolutePath(path);std::string sibling=absolute.substr(0,absolute.find_last_of("/\\")+1);
    for(const std::string& dependency:dependencies){
        if(dependency!=filename(dependency))throw std::runtime_error("Invalid DLL import name");
        std::string name=lower(dependency);
        // API-set contracts are resolved by Windows, not extracted as files.
        if(name.compare(0,11,"api-ms-win-")==0||name.compare(0,11,"ext-ms-win-")==0)continue;
        std::string system_path=std::string(system)+"/"+dependency;
        if(GetFileAttributesA(system_path.c_str())!=INVALID_FILE_ATTRIBUTES)continue;
        std::string candidate=sibling+dependency;
        if(GetFileAttributesA(candidate.c_str())==INVALID_FILE_ATTRIBUTES)candidate="./lib/"+dependency;
        if(GetFileAttributesA(candidate.c_str())==INVALID_FILE_ATTRIBUTES)throw std::runtime_error("Missing non-system DLL dependency: "+dependency);
        if(name.size()<5||name.substr(name.size()-4)!=".dll")throw std::runtime_error("Unsupported non-DLL dependency: "+dependency);
        collect(program,dependency.substr(0,dependency.size()-4),candidate);
    }
}
#else
void collect(native::Program& program,const std::string& name,const std::string& path){
 auto bytes=ReadBytes(path);
 // Verify pointer width before packing. The OS loader validates CPU/format.
 if(bytes.size()<16)throw std::runtime_error("Invalid shared library");
#ifdef __APPLE__
 if(u32(bytes,0)!=0xfeedfacf&&u32(bytes,0)!=0xcafebabe&&u32(bytes,0)!=0xbebafeca)throw std::runtime_error("Expected a compatible Mach-O library");
#else
 if(bytes[0]!=0x7f||bytes[1]!='E'||bytes[2]!='L'||bytes[3]!='F'||bytes[4]!=(sizeof(void*)==8?2:1))throw std::runtime_error("Expected a compatible ELF library");
#endif
 for(const auto& library:program.libraries)if(library.name==name){if(library.bytes!=bytes)throw std::runtime_error("Packed library conflict: "+name);return;}
 program.libraries.push_back({name,std::move(bytes)});
}
#endif
#endif
}
std::string AbsolutePath(const std::string& path){return std::filesystem::absolute(std::filesystem::u8path(path)).lexically_normal().u8string();}
std::vector<unsigned char> ReadBytes(const std::string& path){std::ifstream file(std::filesystem::u8path(path),std::ios::binary|std::ios::ate);if(!file)throw std::runtime_error("Cannot read "+path);auto n=file.tellg();if(n<0||n>INT_MAX)throw std::runtime_error("File exceeds image bounds");std::vector<unsigned char> bytes((size_t)n);file.seekg(0);if(n&&!file.read((char*)bytes.data(),n))throw std::runtime_error("Cannot read "+path);return bytes;}
void UsePackedLibraries(const native::Program& program){if(!packed.empty()||!extracted_directory.empty())throw std::runtime_error("Packed library session already active");for(const auto& library:program.libraries){if(library.name.empty()||library.name.find('\0')!=std::string::npos||library.name.find_first_of("/\\:")!=std::string::npos||library.name=="."||library.name=="..")throw std::runtime_error("Invalid packed library name");if(!packed.emplace(identity(library.name),&library).second)throw std::runtime_error("Duplicate packed library");}}
std::string PluginPath(const std::string& requested){const std::string name=CanonicalLibrary(requested);if(packed_library_request){auto item=packed.find(identity(name));if(item==packed.end())throw std::runtime_error("Missing packed library: "+name);extract();return (std::filesystem::u8path(extracted_directory)/(item->second->name+vsh::library_suffix())).u8string();}auto configured=vsh::environment("VERYSH_LIBRARY_DIR");if(!configured.empty())return (std::filesystem::u8path(configured)/(name+vsh::library_suffix())).u8string();auto local=std::filesystem::u8path(vsh::executable()).parent_path()/"lib"/(name+vsh::library_suffix());return std::filesystem::exists(local)?local.u8string():"./lib/"+name+vsh::library_suffix();}
std::string NativePluginPath(const std::string& name){bool old=packed_library_request;packed_library_request=packed.count(identity(name))!=0;try{auto path=PluginPath(name);packed_library_request=old;return path;}catch(...){packed_library_request=old;throw;}}
void CleanupPackedLibraries(){std::vector<std::string> failed;for(const auto& path:extracted_files){std::error_code error;std::filesystem::remove(std::filesystem::u8path(path),error);if(error)failed.push_back(path);}extracted_files.swap(failed);if(!extracted_files.empty())throw std::runtime_error("Extracted library cleanup failed: "+extracted_directory);if(!extracted_directory.empty()){std::filesystem::remove(std::filesystem::u8path(extracted_directory));extracted_directory.clear();}packed.clear();}
bool ReadModulePayload(const std::string& path,native::Program& program){std::vector<unsigned char> data;if(!payload(ReadBytes(path),data))return false;program=native::Decode(data);return true;}
bool RunEmbedded(int& result){native::Program program;if(!ReadModulePayload(vsh::executable(),program))return false;initial_compile_mode=true;try{UsePackedLibraries(program);result=native::Execute(program);}catch(...){CloseDlls();throw;}CloseDlls();return true;}
std::vector<unsigned char> RuntimeTemplate(bool library){
#ifdef _WIN32
 HMODULE module=GetModuleHandleW(nullptr);HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(library?102:101),MAKEINTRESOURCEW(10));if(!resource)throw std::runtime_error("Missing built-in runtime template");auto image=static_cast<const unsigned char*>(LockResource(LoadResource(module,resource)));DWORD size=SizeofResource(module,resource);return {image,image+size};
#else
 auto path=std::filesystem::u8path(vsh::executable()).parent_path()/(library?std::string("vsh_module")+vsh::library_suffix():"vsh_runtime");return ReadBytes(path.u8string());
#endif
}
#ifndef VERYSH_RUNTIME_ONLY
void CollectLibrary(native::Program& program,const std::string& requested){auto name=CanonicalLibrary(requested);if(name.empty()||name.find('\0')!=std::string::npos||name.find_first_of("/\\:")!=std::string::npos||name=="."||name=="..")throw std::runtime_error("Packed Load requires a simple library name");bool old=packed_library_request;packed_library_request=false;std::string path;try{path=PluginPath(name);}catch(...){packed_library_request=old;throw;}packed_library_request=old;collect(program,name,path);}
int PublishAndRun(const std::string& source,const native::Program& program,const unsigned char* image,size_t image_size,bool execute,const std::string& output_path){
 std::string output=AbsolutePath(source);size_t dot=output.find_last_of('.'),slash=output.find_last_of("/\\");if(dot!=std::string::npos&&(slash==std::string::npos||dot>slash))output.resize(dot);
 // EXE / DLL are language artifact kinds on every platform; Output controls the
 // filename. An ELF shared object may intentionally retain a .dll filename.
 output+=program.module_name.empty()?".exe":".dll";if(!output_path.empty())output=AbsolutePath(output_path);
 if(identity(output)==identity(AbsolutePath(source)))throw std::runtime_error("Output would overwrite source file");
 if(std::filesystem::exists(std::filesystem::u8path(output))){std::vector<unsigned char> old;if(!payload(ReadBytes(output),old)||identity(native::Decode(old).origin)!=identity(program.origin))throw std::runtime_error("Refusing to overwrite unrelated output: "+output);}
 auto data=native::Encode(program);if(image_size>INT_MAX||data.size()>(size_t)INT_MAX-image_size-footer_size)throw std::runtime_error("Generated image exceeds bounds");auto hash=digest(data.data(),data.size());std::vector<unsigned char> bytes(image,image+image_size);bytes.insert(bytes.end(),data.begin(),data.end());bytes.insert(bytes.end(),magic,magic+16);unsigned size=(unsigned)data.size();for(int i=0;i<4;++i)bytes.push_back((unsigned char)(size>>(i*8)));bytes.insert(bytes.end(),hash.begin(),hash.end());
 auto staging=output+"."+std::to_string(vsh::process_id())+".tmp";std::vector<std::string> owned;
 try{write_all(staging,bytes,owned);
#ifdef _WIN32
 if(!MoveFileExW(vsh::wide(staging).c_str(),vsh::wide(output).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Cannot publish "+output);
#else
 std::filesystem::rename(staging,output);
#endif
 }catch(...){if(!owned.empty()){std::error_code error;std::filesystem::remove(staging,error);}throw;}
 if(execute&&program.module_name.empty()){std::vector<std::string> args{output};args.insert(args.end(),RuntimeArguments().begin(),RuntimeArguments().end());return vsh::run_process(args);}return 0;
}
#endif
