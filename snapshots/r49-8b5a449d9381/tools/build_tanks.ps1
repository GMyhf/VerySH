$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$destination=Join-Path $root '.cache/tanks-release'
New-Item -ItemType Directory -Force $destination | Out-Null
Copy-Item -Path (Join-Path $root 'samples/tanks/*.verysh') -Destination $destination -Force
$encoding=[System.Text.Encoding]::GetEncoding(936)
Push-Location $root
try {
 foreach($name in @('server','client')){
  $path=Join-Path $destination "$name.verysh"
  $text=[System.IO.File]::ReadAllText($path,$encoding)
  [System.IO.File]::WriteAllText($path,($text -replace '^(Prefix)\r?\n', ('$1' + "`nCompile True`n")),$encoding)
  & (Join-Path $root 'dist/runtime/vwtcc.exe') --compile-only $path
  if($LASTEXITCODE -ne 0){throw "Failed to compile $name"}
 }
 Write-Output "Standalone EXEs (scripts and DLLs embedded): $destination"
} finally {Pop-Location}
