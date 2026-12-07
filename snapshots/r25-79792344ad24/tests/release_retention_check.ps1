$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot
. (Join-Path $repoRoot 'tools/clean_releases.ps1') -FunctionsOnly
$fixture=Join-Path $repoRoot ('.cache/retention-check-'+[guid]::NewGuid().ToString('N'))
$outside=Join-Path $repoRoot ('.cache/retention-outside-'+[guid]::NewGuid().ToString('N'))
try {
 $files=@{
  'editor/package.json'='{"version":"0.7.0"}'
  'dist/installers/VerySh Studio_0.6.0_x64-setup.exe'='old'
  'dist/installers/VerySh Studio_0.7.0_x64-setup.exe'='current'
  '.cache/studio/release/bundle/nsis/VerySh Studio_0.6.0_x64-setup.exe'='old'
  '.cache/studio/release/bundle/nsis/VerySh Studio_0.7.0_x64-setup.exe'='current'
  '.cache/studio-release-aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/old.js'='old'
  '.cache/cmake-x64/reusable.obj'='cache'
  'dist/portable/verysh-studio.exe'='current'
  'dist/website/assets/index-current.js'='current'
  '.cache/studio/release/website/assets/index-current.js'='current'
  '.cache/studio/release/website/assets/index-obsolete.js'='old'
 }
 foreach($name in $files.Keys){$path=Join-Path $fixture $name;New-Item -ItemType Directory -Path (Split-Path $path) -Force | Out-Null;[IO.File]::WriteAllText($path,$files[$name])}
 $null=Clear-VeryShReleaseHistory -Root $fixture -WhatIf
 if(!(Test-Path -LiteralPath (Join-Path $fixture 'dist/installers/VerySh Studio_0.6.0_x64-setup.exe'))){throw 'WhatIf removed a file'}
 $removed=@(Clear-VeryShReleaseHistory -Root $fixture)
 if($removed.Count -ne 4){throw "Expected four obsolete items, got $($removed.Count)"}
 foreach($name in @('dist/portable/verysh-studio.exe','dist/installers/VerySh Studio_0.7.0_x64-setup.exe','.cache/cmake-x64/reusable.obj','.cache/studio/release/website/assets/index-current.js')){
  if(!(Test-Path -LiteralPath (Join-Path $fixture $name))){throw "Removed current output or reusable cache: $name"}
 }
 New-Item -ItemType Directory -Path $outside | Out-Null
 [IO.File]::WriteAllText((Join-Path $outside 'keep.txt'),'keep')
 $rejected=$false;try{$null=Remove-VeryShGeneratedPath -Path $outside -Root $fixture}catch{$rejected=$true}
 if(!$rejected){throw 'Accepted an out-of-workspace cleanup target'}
 $link=Join-Path $fixture '.cache/studio-release-bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb'
 New-Item -ItemType Junction -Path $link -Target $outside | Out-Null
 $rejected=$false;try{$null=Clear-VeryShReleaseHistory -Root $fixture}catch{$rejected=$true}
 if(!$rejected -or !(Test-Path -LiteralPath (Join-Path $outside 'keep.txt'))){throw 'Did not protect a junction target'}
 Remove-Item -LiteralPath $link -Force
 Write-Output 'Release retention passed: WhatIf, old-only pruning, current executable/installer/cache preservation, stale web assets and path/junction boundaries.'
} finally {
 if($link -and (Test-Path -LiteralPath $link)){Remove-Item -LiteralPath $link -Force}
 $null=Remove-VeryShGeneratedPath -Path $fixture -Root $repoRoot
 $null=Remove-VeryShGeneratedPath -Path $outside -Root $repoRoot
}
