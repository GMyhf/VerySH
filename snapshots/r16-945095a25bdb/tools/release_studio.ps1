param([string]$RustBin='D:/Code/Rust/rustup/toolchains/stable-x86_64-pc-windows-msvc/bin',[string]$Python='python',[switch]$SkipBuild,[switch]$Installer,[string]$Portable='portable')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
if($Portable -notmatch '^portable(?:-[0-9.]+)?$'){throw 'Invalid portable directory name'}
$portableDir=Join-Path $repoRoot ('dist/'+$Portable)
Push-Location $repoRoot
try {
 if(!(Test-Path dist/runtime/vwtcc.exe)){throw 'Build the runtime first with build.ps1 -NoEditor -WithPython.'}
 if(!$SkipBuild){
  npm.cmd --prefix editor run build
  if($LASTEXITCODE){throw 'Frontend build failed'}
  $env:RUSTC=Join-Path $RustBin 'rustc.exe';$env:CARGO_TARGET_DIR=Join-Path $repoRoot '.cache/studio'
  & (Join-Path $RustBin 'cargo.exe') build --release --manifest-path editor/src-tauri/Cargo.toml
  if($LASTEXITCODE){throw 'Desktop build failed'}
 }
 # Preserve prior staging directories, and copy a clean website without stale hashed assets.
 $archiveRoot=Join-Path $repoRoot ('.cache/studio-release-'+[Guid]::NewGuid().ToString('N'))
 $archiveRoot=[IO.Path]::GetFullPath($archiveRoot)
 if(!$archiveRoot.StartsWith([IO.Path]::GetFullPath((Join-Path $repoRoot '.cache'))+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid archive path'}
 New-Item -ItemType Directory -Path $archiveRoot | Out-Null
 foreach($relative in @('dist/website',('dist/'+$Portable+'/website'))){
  $source=[IO.Path]::GetFullPath((Join-Path $repoRoot $relative))
  if(!$source.StartsWith([IO.Path]::GetFullPath((Join-Path $repoRoot 'dist'))+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid website staging path'}
  if(Test-Path -LiteralPath $source){Move-Item -LiteralPath $source -Destination (Join-Path $archiveRoot ($relative.Replace('/','-')))}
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
  Copy-Item .cache/studio/release/bundle/nsis/*-setup.exe dist/installers -Force
 }
 & $Python -X utf8 tools/package_studio.py --portable $Portable
 if($LASTEXITCODE){throw 'Archive creation failed'}
} finally {Pop-Location}
