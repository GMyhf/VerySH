#ifndef VERYSH_RUNTIME_ONLY
#define VERYSH_RUNTIME_ONLY
#endif
#define main verysh_runtime_entry
#include "../../src/main.cpp"
#undef main

int main(int argc,char** argv){
    if(argc!=2)return 9;
    try{
        initk();initfunc();native::Program p;native::PackedLibrary lib;
        lib.name="ref";lib.bytes=ReadBytes(argv[1]);p.libraries.push_back(lib);
        UsePackedLibraries(p);packed_library_request=true;
        N_Value name=N_Value::string("ref"),result(N_BOOL);void* args[]={name.pointer()};LoadDll(args,result.pointer());
        std::string path=PluginPath("ref");
        HANDLE lock=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        if(lock==INVALID_HANDLE_VALUE)return 2;
        bool failed=false;try{CloseDlls();}catch(const std::exception&){failed=true;}
        bool retained=GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES;
        CloseHandle(lock);CloseDlls();
        if(!failed||!retained||GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES)return 3;
        // A later extraction failure must not lose ownership of earlier files.
        native::Program partial;lib.name="a";partial.libraries.push_back(lib);lib.name="bad?";partial.libraries.push_back(lib);
        UsePackedLibraries(partial);failed=false;
        try{PluginPath("a");}catch(const std::exception&){failed=true;}
        CleanupPackedLibraries();if(!failed)return 4;
        std::cout<<"cleanup retry and partial extraction PASS\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
