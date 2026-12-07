param(
 [ValidateSet('x64','x86','all')][string]$Arch='all',
 [switch]$NoEditor,[switch]$WithPython,[switch]$Release,[switch]$Check,
 [string]$Libraries='all',[string]$CMake='',[string]$RustBin='',[string]$Python='python'
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'tools/clean_releases.ps1') -FunctionsOnly
Push-Location $PSScriptRoot
try {
 if($Libraries -ne 'all' -and $Check){throw '-Check requires -Libraries all; selected builds are compile-only.'}
 if(!$CMake){$found=Get-Command cmake -ErrorAction SilentlyContinue;if($found){$CMake=$found.Source}elseif(Test-Path 'D:/Code/Android/Sdk/cmake/3.22.1/bin/cmake.exe'){$CMake='D:/Code/Android/Sdk/cmake/3.22.1/bin/cmake.exe'}else{throw 'Install CMake 3.22+ or pass -CMake.'}}
 if(!$RustBin){
  $rustCandidates=@();if($env:RUSTC -and (Test-Path -LiteralPath $env:RUSTC)){$rustCandidates+=Split-Path $env:RUSTC}
  $rustup=Get-Command rustup -ErrorAction SilentlyContinue;if($rustup){$rustCandidates+=Split-Path (& $rustup.Source which rustc)}
  $rustCandidates+='D:/Code/Rust/rustup/toolchains/stable-x86_64-pc-windows-msvc/bin'
  $requiredRust=@('x86_64-pc-windows-msvc');if($Arch -ne 'x64'){$requiredRust+='i686-pc-windows-msvc'};if(!$NoEditor -and $Libraries -eq 'all'){$requiredRust+='wasm32-unknown-unknown'}
  foreach($candidate in $rustCandidates){if(!(Test-Path -LiteralPath (Join-Path $candidate 'rustc.exe'))){continue};$rustToolchain=Split-Path $candidate;$hasTargets=$true;foreach($triple in $requiredRust){if(!(Test-Path -LiteralPath (Join-Path $rustToolchain "lib/rustlib/$triple/lib"))){$hasTargets=$false}};if($hasTargets){$RustBin=$candidate;break}}
  if(!$RustBin){throw 'Install the required Rust x64/x86/WASM standard libraries or pass -RustBin to a complete toolchain.'}
 }
 $env:RUSTC=Join-Path $RustBin 'rustc.exe';$env:CARGO_TARGET_DIR=Join-Path $PSScriptRoot '.cache/rust'
 & $Python tools/library_docs.py;if($LASTEXITCODE){throw 'Library documentation generation failed.'}
 if($Libraries -eq 'all'){& $Python tools/export_docs.py;if($LASTEXITCODE){throw 'Reference documentation export failed.'}}
 if($Libraries -eq 'all' -or @($Libraries -split ';') -contains 'teasyx'){& $Python tools/fetch_easyx.py;if($LASTEXITCODE){throw 'EasyX verification failed.'}}
 if($Libraries -eq 'all' -or @($Libraries -split ';') -contains 'graphics'){
  $pin='566cd459201ae29003ef5686c06506d8646e55c6'
  if(!(Test-Path third_party/freeglut/CMakeLists.txt)){git clone --depth 1 --branch v3.6.0 https://github.com/freeglut/freeglut.git third_party/freeglut;if($LASTEXITCODE){throw 'freeglut download failed.'}}
  if((& git -C third_party/freeglut rev-parse HEAD).Trim() -ne $pin){throw 'freeglut must match third_party/freeglut.lock.json.'}
 }
 $targets=if($Arch -eq 'all'){@('x64','x86')}else{@($Arch)}
 foreach($target in $targets){$platform=if($target -eq 'x64'){'x64'}else{'Win32'};$triple=if($target -eq 'x64'){'x86_64-pc-windows-msvc'}else{'i686-pc-windows-msvc'}
  & $CMake -S . -B ".cache/cmake-$target" -G 'Visual Studio 17 2022' -A $platform "-DVSH_RUST=$RustBin" "-DVSH_LIBRARIES=$Libraries"
  if($LASTEXITCODE){throw "Configure failed: $target"}
  & $CMake --build ".cache/cmake-$target" --config Release -j 6
  if($LASTEXITCODE){throw "Build failed: $target. Install rustup target add $triple if needed."}
 }
 if($Libraries -ne 'all'){Write-Output "Built selected VerySh libraries: $Libraries";return}
 New-Item -ItemType Directory -Force dist/runtime | Out-Null
 # Reuse an installed worker; -WithPython refreshes it. Light ZIPs omit it
 # during packaging, so another preserved SDK copy is unnecessary.

 if(Test-Path .cache/cmake-x64/bin/vwtcc.exe){Copy-Item .cache/cmake-x64/bin/* dist/runtime -Recurse -Force}
 if(Test-Path .cache/cmake-x86/bin/vwtcc.exe){New-Item -ItemType Directory -Force dist/runtime/x86 | Out-Null;Copy-Item .cache/cmake-x86/bin/* dist/runtime/x86 -Recurse -Force}
 foreach($folder in @('modules','interop','samples','generated','docs')){$target=Join-Path 'dist/runtime' $folder;if(Test-Path -LiteralPath $target){Remove-Item -LiteralPath $target -Recurse -Force}}
 foreach($file in @('abi.h','lib/cabi_support.h','third_party/json.hpp')){$target=Join-Path 'dist/runtime' $file;if(Test-Path -LiteralPath $target){Remove-Item -LiteralPath $target -Force}}
 foreach($folder in @('modules','interop','docs')){Copy-Item $folder dist/runtime -Recurse -Force -Exclude __pycache__,*.pyc,*.exe,*.dll}
 Copy-Item samples dist/runtime -Recurse -Force -Exclude *.exe,*.dll,*.bindings.json,*.h,*.hpp
 New-Item -ItemType Directory -Force dist/runtime/generated/sample_cpp | Out-Null
 Copy-Item generated/sample_cpp/module.verysh dist/runtime/generated/sample_cpp -Force
 Copy-Item generated/python_math.verysh dist/runtime/generated -Force
 & $Python tools/fetch_pku3b.py --platform windows-x64 --output dist/runtime/interop/autopku/bin
 if($LASTEXITCODE){throw 'pku3b package failed.'}
 Copy-Item editor/public/verysh_syntax.wasm dist/runtime -Force
 Copy-Item README.md,THIRD_PARTY.md dist/runtime -Force
 New-Item -ItemType Directory -Force dist/runtime/include,dist/runtime/tools | Out-Null
 Copy-Item include/native_kernel_abi.h,include/native_kernel_runtime.h,include/gc_trace.h dist/runtime/include -Force
 Copy-Item tools/native_codegen.py dist/runtime/tools -Force
 New-Item -ItemType Directory -Force dist/runtime/licenses | Out-Null;Copy-Item third_party/freeglut/COPYING dist/runtime/licenses/freeglut-COPYING.txt -Force
 Copy-Item docs/licenses/PCRE2-10.49.md dist/runtime/licenses -Force
 if($WithPython){& $Python tools/package_python.py;if($LASTEXITCODE){throw 'Python distribution failed.'}}
 if(!$NoEditor){
  & (Join-Path $RustBin 'cargo.exe') build --release --manifest-path syntax/Cargo.toml --target wasm32-unknown-unknown
  if($LASTEXITCODE){throw 'WASM build failed. Install rustup target add wasm32-unknown-unknown.'}
  Copy-Item .cache/rust/wasm32-unknown-unknown/release/verysh_syntax.wasm editor/public/verysh_syntax.wasm -Force
  Push-Location editor
  try {npm.cmd ci --no-audit --no-fund;if($LASTEXITCODE){throw 'npm dependency install failed.'};npm.cmd run build;if($LASTEXITCODE){throw 'Editor frontend build failed.'}
   $webStage=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot 'dist/website'));if(!$webStage.StartsWith([IO.Path]::GetFullPath((Join-Path $PSScriptRoot 'dist')),[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid website staging path'};if(Test-Path -LiteralPath $webStage){Remove-Item -LiteralPath $webStage -Recurse -Force};New-Item -ItemType Directory -Path $webStage | Out-Null;Copy-Item dist/* $webStage -Recurse -Force
   $env:CARGO_TARGET_DIR=Join-Path $PSScriptRoot '.cache/studio'
   if($Release){$env:PATH="$RustBin;$env:PATH";npm.cmd run tauri -- build --bundles nsis}else{& (Join-Path $RustBin 'cargo.exe') build --release --manifest-path src-tauri/Cargo.toml}
   if($LASTEXITCODE){throw 'Tauri build failed.'}
  }finally{Pop-Location}
  New-Item -ItemType Directory -Force dist/portable,dist/website | Out-Null
  Copy-Item editor/dist/* dist/website -Recurse -Force
  Copy-Item .cache/studio/release/verysh-studio.exe dist/portable -Force
  Copy-Item docs/RELEASE.md dist/portable/README.md -Force
  Copy-Item dist/runtime dist/portable -Recurse -Force
  Copy-Item dist/website dist/portable -Recurse -Force
  if($Release){
   New-Item -ItemType Directory -Force dist/installers | Out-Null
   $version=(Get-Content editor/package.json -Raw | ConvertFrom-Json).version
   $current=@(Get-ChildItem -LiteralPath '.cache/studio/release/bundle/nsis' -Filter "*_${version}_*-setup.exe" -File)
   if(!$current.Count){throw 'Current-version installer was not produced.'}
   foreach($file in $current){Copy-Item -LiteralPath $file.FullName -Destination dist/installers -Force}
   Compress-Archive -Path dist/portable/* -DestinationPath dist/VerySh-Studio-portable.zip -Force
   $null=Clear-VeryShReleaseHistory -Root $PSScriptRoot
  }
 }
 if($Check){$testPython=if(Test-Path 'dist/runtime/python/python.exe'){(Resolve-Path 'dist/runtime/python/python.exe').Path}else{$Python};$env:VERYSH_PYTHON=(Get-Command $testPython).Source;& $Python tests/next_stage_check.py;if($LASTEXITCODE){throw 'Native checks failed.'};& $Python tests/dynamic_objects_check.py;if($LASTEXITCODE){throw 'Dynamic object checks failed.'};& $testPython tests/python_bridge_check.py;if($LASTEXITCODE){throw 'Python/AI mock checks failed.'};if(!$NoEditor){node --experimental-strip-types tests/editor_check.ts;if($LASTEXITCODE){throw 'Editor model checks failed.'}}}
 Write-Output 'Built modern VerySh. Runtime: dist/runtime; editor: dist/portable; static site: dist/website.'
}finally{Pop-Location}
