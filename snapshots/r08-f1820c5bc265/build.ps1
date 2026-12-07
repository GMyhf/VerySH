param([string]$Compiler='D:\Code\Dev-Cpp\MinGW64\bin\g++.exe')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 python tools/library_docs.py
 if($LASTEXITCODE -ne 0){throw 'Library documentation generation failed.'}
 python tools/fetch_easyx.py
 if($LASTEXITCODE -ne 0){throw 'Official EasyX SDK fetch/verification failed.'}
 New-Item -ItemType Directory -Force .cache | Out-Null
 $common=@('-m32','-std=c++11','-O2','-ffunction-sections','-fdata-sections','-finput-charset=GBK','-fexec-charset=GBK','-static-libgcc','-static-libstdc++','-s','-Wl,--gc-sections')
 $system=@('-luser32','-lgdi32','-lshell32','-ladvapi32')
 & $Compiler @common -DVERYSH_RUNTIME_ONLY main.cpp native.cpp package.cpp docs.cpp objects.cpp -o .cache/runtime.exe @system
 if($LASTEXITCODE -ne 0){throw 'Native runtime compilation failed.'}
 & $Compiler @common -shared -DVERYSH_RUNTIME_ONLY main.cpp native.cpp package.cpp docs.cpp objects.cpp module.cpp -o .cache/module.dll @system
 if($LASTEXITCODE -ne 0){throw 'Native DLL runtime compilation failed.'}
 $windres=Join-Path (Split-Path -Parent $Compiler) 'windres.exe'
 & $windres --target=pe-i386 runtime.rc -O coff -o .cache/runtime_resource.o
 if($LASTEXITCODE -ne 0){throw 'Native runtime resource compilation failed.'}
 & $Compiler @common main.cpp native.cpp package.cpp docs.cpp objects.cpp compiler.cpp prefix.cpp repl.cpp .cache/runtime_resource.o -o vwtcc.exe @system
 if($LASTEXITCODE -ne 0){throw 'Interpreter compilation failed.'}
 foreach($module in @('math','io','dailysystem','teasyx','null','websocket2','threads','opengl3d')){
  if($module -eq 'teasyx'){
   & $Compiler @common -shared -DBUILDING_DLL=1 -Ithird_party/easyx/include lib/teasyx/main.cpp third_party/easyx/lib_mingw_492/x86/libeasyx.a -o lib/teasyx.dll -lgdi32 -lmsimg32 -lole32 -loleaut32 -luuid -lcomdlg32 -lwinmm -luser32 -lshell32
  } elseif($module -eq 'websocket2'){
   & $Compiler @common -shared lib/websocket2/main.cpp -o lib/websocket2.dll -lws2_32 -ladvapi32
  } elseif($module -eq 'opengl3d'){
   & $Compiler @common -shared lib/opengl3d/main.cpp -o lib/opengl3d.dll -lopengl32 -lglu32 -lgdi32 -luser32
  } else {
   & $Compiler @common -shared -DBUILDING_DLL=1 ("lib/"+$module+"/main.cpp") -o ("lib/"+$module+".dll") -luser32 -lgdi32 -lshell32
  }
  if($LASTEXITCODE -ne 0){throw "DLL compilation failed: $module"}
 }
 Write-Output 'Built vwtcc.exe with native compiler, built-in runtime, and all eight 32-bit DLLs.'
}finally{Pop-Location}
