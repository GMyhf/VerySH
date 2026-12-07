#include "native.h"
#include "package.h"
#include "docs.h"
#include <wincrypt.h>
#include <cstring>
#include <set>
#include <limits>
#include <climits>

bool packed_library_request=false;
namespace {
const char magic[]="VERYSH-X86-AOT1!";
const size_t footer_size=52;
std::map<std::string,const native::PackedLibrary*> packed;
std::string extracted_directory;
std::vector<std::string> extracted_files;

struct Handle {
    HANDLE value;
    explicit Handle(HANDLE h=INVALID_HANDLE_VALUE):value(h){}
    ~Handle(){if(value!=INVALID_HANDLE_VALUE&&value!=NULL)CloseHandle(value);}
private:Handle(const Handle&);Handle& operator=(const Handle&);
};
std::runtime_error windows_error(const std::string& action){return std::runtime_error(action+" (Windows error "+std::to_string(GetLastError())+")");}
unsigned int u32(const std::vector<unsigned char>& b,size_t p){if(p>b.size()||b.size()-p<4)throw std::runtime_error("Truncated binary");unsigned int n=0;for(int i=0;i<4;++i)n|=(unsigned int)b[p+i]<<(8*i);return n;}
unsigned int u16(const std::vector<unsigned char>& b,size_t p){if(p>b.size()||b.size()-p<2)throw std::runtime_error("Truncated binary");return b[p]|(unsigned int)b[p+1]<<8;}
std::vector<unsigned char> digest(const unsigned char* data,size_t size){
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;
    if(!CryptAcquireContextA(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))throw windows_error("Cannot acquire SHA-256 provider");
    bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=0;
    if(ok)ok=CryptHashData(hash,data,(DWORD)size,0)!=0;
    std::vector<unsigned char> result(32);DWORD count=32;
    if(ok)ok=CryptGetHashParam(hash,HP_HASHVAL,&result[0],&count,0)!=0;
    if(hash)CryptDestroyHash(hash);CryptReleaseContext(provider,0);
    if(!ok||count!=32)throw std::runtime_error("Cannot hash native payload");return result;
}
bool payload(const std::vector<unsigned char>& file,std::vector<unsigned char>& data){
    if(file.size()<footer_size)return false;size_t start=file.size()-footer_size;
    if(std::memcmp(&file[start],magic,16)!=0)return false;
    size_t size=u32(file,start+16);if(size>start)throw std::runtime_error("Invalid native payload size");
    size_t offset=start-size;std::vector<unsigned char> actual=digest(&file[offset],size);
    if(std::memcmp(&actual[0],&file[start+20],32)!=0)throw std::runtime_error("Native payload checksum mismatch");
    data.assign(file.begin()+offset,file.begin()+start);return true;
}
void write_all(const std::string& path,const std::vector<unsigned char>& data,std::vector<std::string>* owned=NULL){
    // Allocate tracking before creation. A successful handle acquisition must
    // not be followed by a potentially throwing allocation to establish ownership.
    if(owned)owned->push_back(path);
    Handle file(CreateFileA(path.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL));
    if(file.value==INVALID_HANDLE_VALUE){DWORD failure=GetLastError();if(owned)owned->pop_back();SetLastError(failure);throw windows_error("Cannot create "+path);}
    size_t position=0;
    while(position<data.size()){
        DWORD written=0;DWORD amount=(DWORD)std::min<size_t>(data.size()-position,1024*1024);
        if(!WriteFile(file.value,&data[position],amount,&written,NULL)||written!=amount)throw windows_error("Cannot write "+path);
        position+=written;
    }
    if(!FlushFileBuffers(file.value))throw windows_error("Cannot flush "+path);
}
std::string filename(const std::string& path){size_t p=path.find_last_of("/\\");return p==std::string::npos?path:path.substr(p+1);}
std::string lower(std::string s){for(char& c:s)c=(char)std::tolower((unsigned char)c);return s;}
std::string temporary_directory(){
    char buffer[MAX_PATH+1];DWORD count=GetTempPathA(MAX_PATH+1,buffer);
    if(!count||count>MAX_PATH)throw windows_error("Cannot find temporary directory");
    HCRYPTPROV provider=0;if(!CryptAcquireContextA(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))throw windows_error("Cannot acquire temporary directory identity");
    unsigned char random[16];bool ok=CryptGenRandom(provider,sizeof(random),random)!=0;CryptReleaseContext(provider,0);
    if(!ok)throw windows_error("Cannot create temporary directory identity");
    const char hex[]="0123456789abcdef";std::string path=buffer;path+="verysh-";
    for(unsigned char c:random){path+=hex[c>>4];path+=hex[c&15];}
    if(!CreateDirectoryA(path.c_str(),NULL))throw windows_error("Cannot create "+path);return path;
}
void extract(){
    if(!extracted_directory.empty())return;
    extracted_directory=temporary_directory();
    for(const auto& item:packed){
        std::string path=extracted_directory+"\\"+filename(item.second->name)+".dll";
        write_all(path,item.second->bytes,&extracted_files);
    }
}

#ifndef VERYSH_RUNTIME_ONLY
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
int run(const std::string& path){
    Handle job(CreateJobObjectA(NULL,NULL));if(!job.value)throw windows_error("Cannot create compiled-program job");
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={};limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!SetInformationJobObject(job.value,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))throw windows_error("Cannot supervise compiled program");
    // Join before creating the child: assignment after CreateProcess leaves a
    // cancellation window, even for a suspended child. The non-inheritable job
    // handle belongs to this CLI process until OS teardown, so its termination
    // closes the final handle and reclaims children from their first instant.
    if(!AssignProcessToJobObject(job.value,GetCurrentProcess()))throw windows_error("Cannot own compiler process family");
    HANDLE process_lifetime_job=job.value;job.value=NULL;
    std::string command="\""+AbsolutePath(path)+"\"";
    for(const std::string& arg:RuntimeArguments()){
        command+=" \"";size_t slashes=0;for(char c:arg){if(c=='\\'){++slashes;continue;}if(c=='\"')command.append(slashes*2+1,'\\');else command.append(slashes,'\\');slashes=0;command+=c;}command.append(slashes*2,'\\');command+='\"';
    }
    std::vector<char> buffer(command.begin(),command.end());buffer.push_back(0);
    STARTUPINFOA startup={};startup.cb=sizeof(startup);startup.dwFlags=STARTF_USESTDHANDLES;
    startup.hStdInput=GetStdHandle(STD_INPUT_HANDLE);startup.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);startup.hStdError=GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process={};
    if(!CreateProcessA(NULL,&buffer[0],NULL,NULL,TRUE,CREATE_SUSPENDED,NULL,NULL,&startup,&process))throw windows_error("Cannot start generated program");
    Handle process_handle(process.hProcess),thread_handle(process.hThread);
    (void)process_lifetime_job;
    if(ResumeThread(thread_handle.value)==(DWORD)-1)throw windows_error("Cannot resume generated program");
    if(WaitForSingleObject(process_handle.value,INFINITE)!=WAIT_OBJECT_0)throw windows_error("Cannot wait for generated program");
    DWORD result=1;if(!GetExitCodeProcess(process_handle.value,&result))throw windows_error("Cannot read generated program exit code");return (int)result;
}
#endif
}

std::string AbsolutePath(const std::string& path){
    DWORD needed=GetFullPathNameA(path.c_str(),0,NULL,NULL);if(!needed)throw windows_error("Cannot resolve "+path);
    std::vector<char> buffer(needed);DWORD count=GetFullPathNameA(path.c_str(),needed,&buffer[0],NULL);
    if(!count||count>=needed)throw windows_error("Cannot resolve "+path);return std::string(&buffer[0],count);
}
std::vector<unsigned char> ReadBytes(const std::string& path){
    Handle file(CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL));
    if(file.value==INVALID_HANDLE_VALUE)throw windows_error("Cannot read "+path);LARGE_INTEGER size;
    if(!GetFileSizeEx(file.value,&size)||size.QuadPart<0||size.QuadPart>INT_MAX)throw std::runtime_error("File exceeds 32-bit image bounds: "+path);
    std::vector<unsigned char> data((size_t)size.QuadPart);size_t position=0;
    while(position<data.size()){
        DWORD amount=(DWORD)std::min<size_t>(data.size()-position,1024*1024),read=0;
        if(!ReadFile(file.value,&data[position],amount,&read,NULL)||read!=amount)throw windows_error("Cannot read "+path);position+=read;
    }
    return data;
}
void UsePackedLibraries(const native::Program& program){
    if(!packed.empty()||!extracted_directory.empty())throw std::runtime_error("Packed library session already active");
    std::set<std::string> basenames;
    for(const auto& library:program.libraries){
        if(library.name.empty()||library.name.find('\0')!=std::string::npos||library.name.find_first_of("/\\:")!=std::string::npos||library.name=="."||library.name=="..")throw std::runtime_error("Invalid packed library name");
        if(!basenames.insert(lower(library.name)).second)throw std::runtime_error("Duplicate packed library name");
        packed[lower(library.name)]=&library;
    }
}
std::string PluginPath(const std::string& requested){
    const std::string name=CanonicalLibrary(requested);
    if(packed_library_request){auto it=packed.find(lower(name));if(it==packed.end())throw std::runtime_error("Missing packed library: "+name);extract();return extracted_directory+"\\"+it->second->name+".dll";}
    char configured[32768];DWORD n=GetEnvironmentVariableA("VERYSH_LIBRARY_DIR",configured,sizeof(configured));if(n&&n<sizeof(configured))return std::string(configured,n)+"/"+name+".dll";
    char own[32768];GetModuleFileNameA(NULL,own,sizeof(own));std::string base=own;base.resize(base.find_last_of("/\\")+1);std::string local=base+"lib/"+name+".dll";if(GetFileAttributesA(local.c_str())!=INVALID_FILE_ATTRIBUTES)return local;
    return "./lib/"+name+".dll";
}
void CleanupPackedLibraries(){
    // Never enumerate or recursively remove a temporary directory. Delete only
    // files recorded as this session's own, retaining failed cleanup for retry.
    std::vector<std::string> failed;
    for(const std::string& path:extracted_files){if(!DeleteFileA(path.c_str())&&GetLastError()!=ERROR_FILE_NOT_FOUND)failed.push_back(path);}
    extracted_files.swap(failed);
    if(!extracted_files.empty())throw std::runtime_error("Extracted DLL cleanup failed; retained at "+extracted_directory);
    if(!extracted_directory.empty()){
        if(!RemoveDirectoryA(extracted_directory.c_str()))throw windows_error("Cannot remove "+extracted_directory);extracted_directory.clear();
    }
    packed.clear();
}
std::string NativePluginPath(const std::string& name){bool old=packed_library_request;packed_library_request=packed.count(lower(name))!=0;try{auto path=PluginPath(name);packed_library_request=old;return path;}catch(...){packed_library_request=old;throw;}}
bool ReadModulePayload(HMODULE module,native::Program& program){char path[32768];DWORD n=GetModuleFileNameA(module,path,sizeof(path));if(!n||n>=sizeof(path))throw std::runtime_error("Cannot locate DLL payload");std::vector<unsigned char> bytes=ReadBytes(path),data;if(!payload(bytes,data))return false;program=native::Decode(data);return true;}
bool RunEmbedded(int& result){
    std::vector<char> name(32768);DWORD count=GetModuleFileNameA(NULL,&name[0],(DWORD)name.size());
    if(!count||count>=name.size())throw windows_error("Cannot locate running image");
    std::vector<unsigned char> file,data;
    {
        Handle handle(CreateFileA(&name[0],GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL));
        if(handle.value==INVALID_HANDLE_VALUE)throw windows_error("Cannot read running image");
        LARGE_INTEGER size;if(!GetFileSizeEx(handle.value,&size))throw windows_error("Cannot size running image");
        if(size.QuadPart<(LONGLONG)footer_size)return false;
        LARGE_INTEGER offset;offset.QuadPart=size.QuadPart-footer_size;
        unsigned char footer[footer_size];DWORD got=0;
        if(!SetFilePointerEx(handle.value,offset,NULL,FILE_BEGIN)||!ReadFile(handle.value,footer,footer_size,&got,NULL)||got!=footer_size)throw windows_error("Cannot read native footer");
        if(std::memcmp(footer,magic,16)!=0)return false;
        file.assign(footer,footer+footer_size);size_t length=u32(file,16);
        if((LONGLONG)length>size.QuadPart-footer_size||length>(size_t)INT_MAX-footer_size)throw std::runtime_error("Invalid native payload size");
        file.resize(length+footer_size);std::memcpy(&file[length],footer,footer_size);offset.QuadPart=size.QuadPart-footer_size-length;
        if(!SetFilePointerEx(handle.value,offset,NULL,FILE_BEGIN)||!ReadFile(handle.value,&file[0],(DWORD)length,&got,NULL)||got!=length)throw windows_error("Cannot read native payload");
    }
    if(!payload(file,data))throw std::runtime_error("Missing native footer");
    native::Program program=native::Decode(data);file.clear();file.shrink_to_fit();data.clear();data.shrink_to_fit();
    initial_compile_mode=true;
    try{UsePackedLibraries(program);result=native::Execute(program);}
    catch(const std::exception& e){
        std::string reason=e.what();try{CloseDlls();}catch(const std::exception& cleanup){reason+="; cleanup: ";reason+=cleanup.what();}
        throw std::runtime_error(reason);
    }
    CloseDlls();
    return true;
}
#ifndef VERYSH_RUNTIME_ONLY
void CollectLibrary(native::Program& program,const std::string& requested){
    const std::string name=CanonicalLibrary(requested);
    if(name.empty()||name.find('\0')!=std::string::npos||name.find_first_of("/\\:")!=std::string::npos||name=="."||name=="..")throw std::runtime_error("Packed Load requires a simple DLL name; use False for path-based loading");
    bool previous=packed_library_request;packed_library_request=false;std::string path;try{path=PluginPath(name);}catch(...){packed_library_request=previous;throw;}packed_library_request=previous;collect(program,name,path);
}
int PublishAndRun(const std::string& source,const native::Program& program,const unsigned char* image,size_t image_size,bool execute){
    std::string output=AbsolutePath(source);size_t dot=output.find_last_of('.'),slash=output.find_last_of("/\\");
    if(dot!=std::string::npos&&(slash==std::string::npos||dot>slash))output.resize(dot);output+=program.module_name.empty()?".exe":".dll";
    if(lower(output)==lower(AbsolutePath(source)))throw std::runtime_error("Output would overwrite source file");
    if(GetFileAttributesA(output.c_str())!=INVALID_FILE_ATTRIBUTES){
        std::vector<unsigned char> existing=ReadBytes(output),old;
        if(!payload(existing,old)||lower(native::Decode(old).origin)!=lower(program.origin))throw std::runtime_error("Refusing to overwrite unrelated output: "+output);
    }
    std::vector<unsigned char> data=native::Encode(program);
    if(image_size>(size_t)INT_MAX||data.size()>(size_t)INT_MAX-image_size-footer_size)throw std::runtime_error("Generated EXE exceeds 32-bit image bounds");
    std::vector<unsigned char> hash=digest(data.empty()?NULL:&data[0],data.size());
    std::vector<unsigned char> file;file.reserve(image_size+data.size()+footer_size);file.insert(file.end(),image,image+image_size);file.insert(file.end(),data.begin(),data.end());
    file.insert(file.end(),magic,magic+16);unsigned int size=(unsigned int)data.size();for(int i=0;i<4;++i)file.push_back((unsigned char)(size>>(8*i)));file.insert(file.end(),hash.begin(),hash.end());
    std::string staging=output+"."+std::to_string(GetCurrentProcessId())+".tmp";
    // CREATE_NEW prevents taking ownership of somebody else's existing staging file.
    if(GetFileAttributesA(staging.c_str())!=INVALID_FILE_ATTRIBUTES)throw std::runtime_error("Output staging file already exists: "+staging);
    std::vector<std::string> owned;
    try{
        write_all(staging,file,&owned);
        if(!MoveFileExA(staging.c_str(),output.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw windows_error("Cannot publish "+output);
    }catch(const std::exception& e){if(!owned.empty()&&!DeleteFileA(staging.c_str()))throw std::runtime_error(std::string(e.what())+"; staging file retained at "+staging);throw;}
    return execute&&program.module_name.empty()?run(output):0;
}
#endif
