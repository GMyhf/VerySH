param([string]$RustBin='D:/Code/Rust/rustup/toolchains/stable-x86_64-pc-windows-msvc/bin',[string]$Python='python',[switch]$SkipBuild,[switch]$Installer)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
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
 foreach($relative in @('dist/website','dist/portable/website')){
  $source=[IO.Path]::GetFullPath((Join-Path $repoRoot $relative))
  if(!$source.StartsWith([IO.Path]::GetFullPath((Join-Path $repoRoot 'dist'))+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid website staging path'}
  if(Test-Path -LiteralPath $source){Move-Item -LiteralPath $source -Destination (Join-Path $archiveRoot ($relative.Replace('/','-')))}
 }
 New-Item -ItemType Directory -Force dist/website,dist/portable | Out-Null
 Copy-Item editor/dist/* dist/website -Recurse -Force
 Copy-Item .cache/studio/release/verysh-studio.exe dist/portable -Force
 Copy-Item dist/website dist/portable -Recurse -Force
 Copy-Item dist/runtime dist/portable -Recurse -Force
 Copy-Item docs/RELEASE.md dist/portable/README.md -Force
 Copy-Item docs/STUDIO.md dist/portable/STUDIO.md -Force
 if($Installer){
  $env:CARGO_TARGET_DIR=Join-Path $repoRoot '.cache/studio';$env:PATH="$RustBin;$env:PATH"
  Push-Location editor
  try{npm.cmd run tauri -- bundle --bundles nsis;if($LASTEXITCODE){throw 'Installer packaging failed'}}finally{Pop-Location}
  New-Item -ItemType Directory -Force dist/installers | Out-Null
  Copy-Item .cache/studio/release/bundle/nsis/*-setup.exe dist/installers -Force
 }
 & $Python -X utf8 tools/package_studio.py
 if($LASTEXITCODE){throw 'Archive creation failed'}
} finally {Pop-Location}
