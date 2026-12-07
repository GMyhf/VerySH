param([string]$RustBin='D:/Code/Rust/rustup/toolchains/stable-x86_64-pc-windows-msvc/bin',[string]$Python='python',[switch]$SkipBuild,[switch]$Installer,[string]$Portable='portable')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
if($Portable -ne 'portable'){throw 'Use the current portable directory; versioned portable copies are no longer retained.'}
$portableDir=Join-Path $repoRoot ('dist/'+$Portable)
. (Join-Path $PSScriptRoot 'clean_releases.ps1') -FunctionsOnly
Push-Location $repoRoot
try {
 if(!(Test-Path dist/runtime/vwtcc.exe)){throw 'Build the runtime first with build.ps1 -NoEditor -WithPython.'}
 & $Python tools/export_docs.py
 if($LASTEXITCODE){throw 'Reference documentation export failed'}
 & $Python tools/stage_autopku.py dist/runtime
 if($LASTEXITCODE){throw 'Managed AutoPKU staging failed'}
 foreach($folder in @('docs','modules','samples','generated')){
  $destination=Join-Path 'dist/runtime' $folder
  New-Item -ItemType Directory -Force $destination | Out-Null
  Copy-Item (Join-Path $folder '*') $destination -Recurse -Force
 }
 if(!$SkipBuild){
  npm.cmd --prefix editor run build
  if($LASTEXITCODE){throw 'Frontend build failed'}
  $env:RUSTC=Join-Path $RustBin 'rustc.exe';$env:CARGO_TARGET_DIR=Join-Path $repoRoot '.cache/studio'
  & (Join-Path $RustBin 'cargo.exe') build --release --manifest-path editor/src-tauri/Cargo.toml
  if($LASTEXITCODE){throw 'Desktop build failed'}
 }
 # Replace generated website staging in place; keep no historical copy.
 if(!(Test-Path -LiteralPath 'editor/dist/index.html')){throw 'Build the frontend before publishing.'}
 foreach($relative in @('dist/website',('dist/'+$Portable+'/website'))){
  $null=Remove-VeryShGeneratedPath -Path (Join-Path $repoRoot $relative) -Root $repoRoot
 }
 New-Item -ItemType Directory -Force dist/website,$portableDir | Out-Null
 Copy-Item editor/dist/* dist/website -Recurse -Force
 Copy-Item .cache/studio/release/verysh-studio.exe $portableDir -Force
 Copy-Item dist/website $portableDir -Recurse -Force
 Copy-Item dist/runtime $portableDir -Recurse -Force
 Copy-Item docs/RELEASE.md (Join-Path $portableDir 'README.md') -Force
 Copy-Item docs/STUDIO.md (Join-Path $portableDir 'STUDIO.md') -Force
 if($Installer){
  $env:CARGO_TARGET_DIR=Join-Path $repoRoot '.cache/studio';$env:PATH="$RustBin;$env:PATH"
  Push-Location editor
  try{npm.cmd run tauri -- bundle --bundles nsis;if($LASTEXITCODE){throw 'Installer packaging failed'}}finally{Pop-Location}
  New-Item -ItemType Directory -Force dist/installers | Out-Null
  $version=(Get-Content editor/package.json -Raw | ConvertFrom-Json).version
  $current=@(Get-ChildItem -LiteralPath '.cache/studio/release/bundle/nsis' -Filter "*_${version}_*-setup.exe" -File)
  if(!$current.Count){throw 'Current-version installer was not produced.'}
  foreach($file in $current){Copy-Item -LiteralPath $file.FullName -Destination dist/installers -Force}
 }
 & $Python -X utf8 tools/package_studio.py --portable $Portable
 if($LASTEXITCODE){throw 'Archive creation failed'}
 $removed=@(Clear-VeryShReleaseHistory -Root $repoRoot)
 Write-Output ("Removed {0} obsolete generated items ({1:N1} MiB)." -f $removed.Count,(($removed | Measure-Object Bytes -Sum).Sum/1MB))
} finally {Pop-Location}
