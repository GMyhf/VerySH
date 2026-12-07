param([string]$Compiler='D:\Code\Dev-Cpp\MinGW64\bin\g++.exe')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 New-Item -ItemType Directory -Force .cache | Out-Null
 $common=@('-m32','-std=c++11','-O2','-ffunction-sections','-fdata-sections','-finput-charset=GBK','-fexec-charset=GBK','-static-libgcc','-static-libstdc++','-s','-Wl,--gc-sections')
 $system=@('-luser32','-lgdi32','-lshell32','-ladvapi32')
 & $Compiler @common -DVERYSH_RUNTIME_ONLY main.cpp native.cpp package.cpp -o .cache/runtime.exe @system
 if($LASTEXITCODE -ne 0){throw 'Native runtime compilation failed.'}
 $windres=Join-Path (Split-Path -Parent $Compiler) 'windres.exe'
 & $windres --target=pe-i386 runtime.rc -O coff -o .cache/runtime_resource.o
 if($LASTEXITCODE -ne 0){throw 'Native runtime resource compilation failed.'}
 & $Compiler @common main.cpp native.cpp package.cpp compiler.cpp .cache/runtime_resource.o -o vwtcc.exe @system
 if($LASTEXITCODE -ne 0){throw 'Interpreter compilation failed.'}
 foreach($module in @('math','output','dailysystem','teasyx','null')){
  & $Compiler @common -shared -DBUILDING_DLL=1 ("lib/"+$module+"/main.cpp") -o ("lib/"+$module+".dll") -luser32 -lgdi32 -lshell32
  if($LASTEXITCODE -ne 0){throw "DLL compilation failed: $module"}
 }
 Write-Output 'Built vwtcc.exe with native compiler, built-in runtime, and all five 32-bit DLLs.'
}finally{Pop-Location}
