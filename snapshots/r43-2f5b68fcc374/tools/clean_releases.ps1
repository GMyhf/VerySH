[CmdletBinding(SupportsShouldProcess=$true,ConfirmImpact='Low')]
param([string]$WorkspaceRoot=(Split-Path $PSScriptRoot),[switch]$FunctionsOnly)
$ErrorActionPreference='Stop'

function Get-VeryShGeneratedPath {
 param([string]$Path,[string]$Root)
 $rootItem=Get-Item -LiteralPath $Root -Force
 if($rootItem.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Cleanup refuses a linked workspace root'}
 $rootPath=[IO.Path]::GetFullPath($rootItem.FullName).TrimEnd([char[]]'\/')
 $target=[IO.Path]::GetFullPath($Path).TrimEnd([char[]]'\/')
 $inside=$false
 foreach($folder in @('dist','.cache')){
  $prefix=(Join-Path $rootPath $folder)+[IO.Path]::DirectorySeparatorChar
  if($target.StartsWith($prefix,[StringComparison]::OrdinalIgnoreCase)){$inside=$true}
 }
 if(!$inside){throw "Cleanup target is outside the generated output directories: $target"}
 # Check ancestors before traversing. Junctions/symlinks are never cleanup roots.
 $ancestor=$target
 while($ancestor -and $ancestor -ne $rootPath){
  if(Test-Path -LiteralPath $ancestor){
   $item=Get-Item -LiteralPath $ancestor -Force
   if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Cleanup refuses a linked path: $ancestor"}
  }
  $ancestor=Split-Path -Parent $ancestor
 }
 return $target
}

function Remove-VeryShGeneratedPath {
 [CmdletBinding(SupportsShouldProcess=$true,ConfirmImpact='Low')]
 param([string]$Path,[string]$Root)
 $target=Get-VeryShGeneratedPath -Path $Path -Root $Root
 if(!(Test-Path -LiteralPath $target)){return}
 # Inspect the complete tree without following a link before recursive deletion.
 $pending=[Collections.Generic.Stack[string]]::new();$pending.Push($target);[long]$bytes=0
 while($pending.Count){
  $entry=Get-Item -LiteralPath $pending.Pop() -Force
  if($entry.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Cleanup refuses a linked entry: $($entry.FullName)"}
  if($entry.PSIsContainer){foreach($child in Get-ChildItem -LiteralPath $entry.FullName -Force){$pending.Push($child.FullName)}}else{$bytes+=$entry.Length}
 }
 if($PSCmdlet.ShouldProcess($target,'Remove obsolete generated output')){
  Remove-Item -LiteralPath $target -Recurse -Force
  [pscustomobject]@{Path=$target;Bytes=$bytes}
 }
}

function Clear-VeryShReleaseHistory {
 [CmdletBinding(SupportsShouldProcess=$true,ConfirmImpact='Low')]
 param([string]$Root)
 $rootPath=[IO.Path]::GetFullPath((Get-Item -LiteralPath $Root).FullName)
 $version=[version]((Get-Content -LiteralPath (Join-Path $rootPath 'editor/package.json') -Raw | ConvertFrom-Json).version)
 $candidates=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
 foreach($relative in @('dist/installers','.cache/studio/release/bundle/nsis')){
  $folder=Join-Path $rootPath $relative
  if(!(Test-Path -LiteralPath $folder)){continue}
  foreach($file in Get-ChildItem -LiteralPath $folder -File -Force){
   if($file.Name -match '^VerySh Studio_(\d+\.\d+\.\d+)_([^\/]+)-setup\.exe$' -and [version]$Matches[1] -lt $version){[void]$candidates.Add($file.FullName)}
  }
 }
 $cache=Join-Path $rootPath '.cache'
 if(Test-Path -LiteralPath $cache){
  foreach($entry in Get-ChildItem -LiteralPath $cache -Force){
   $historicalDirectory=$entry.PSIsContainer -and (
    $entry.Name -match '^studio-release-[0-9a-f]{32}$' -or
    $entry.Name -match '^python-preserved-[0-9a-f]{32}$' -or
    $entry.Name -match '^portable-[0-9.]+-staging$' -or
    $entry.Name -match '^previous-root-(?:[0-9-]+|final)$' -or
    $entry.Name -match '^studio-(?:0[0-9]+|ide)-check$' -or
    $entry.Name -match '^native-check-[a-z0-9_]+$' -or
    $entry.Name -match '^debug-(?:callback|calls|closure|just-dll|shared)$' -or
    $entry.Name -in @('before-io-easyx','before-next-stage','obsolete-payloads','release-old-web-assets'))
   $historicalFile=!$entry.PSIsContainer -and (
    $entry.Name -match '^(?:verysh-studio|vwtcc)-before-.*\.exe$' -or
    $entry.Name -in @('archived-staged-counters.dll','native-before-modules.cpp','prefix-before-modules.cpp','studio-main-before-ide.ts'))
   if($historicalDirectory -or $historicalFile){[void]$candidates.Add($entry.FullName)}
  }
 }
 $dist=Join-Path $rootPath 'dist'
 if(Test-Path -LiteralPath $dist){
  foreach($entry in Get-ChildItem -LiteralPath $dist -Directory -Force){
   if($entry.Name -match '^portable-(\d+\.\d+\.\d+)$' -and [version]$Matches[1] -lt $version){[void]$candidates.Add($entry.FullName)}
  }
 }
 # Tauri copies resources into its build folder. Drop obsolete hashed web
 # assets there as well, while preserving every file in the current website.
 $assets=Join-Path $rootPath 'dist/website/assets'
 $stagedAssets=Join-Path $rootPath '.cache/studio/release/website/assets'
 if((Test-Path -LiteralPath $assets) -and (Test-Path -LiteralPath $stagedAssets)){
  $names=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
  foreach($file in Get-ChildItem -LiteralPath $assets -File){[void]$names.Add($file.Name)}
  foreach($file in Get-ChildItem -LiteralPath $stagedAssets -File){
   if($file.Name -match '^(?:index|codicon)-[A-Za-z0-9_-]+\.(?:js|css|ttf)$' -and !$names.Contains($file.Name)){[void]$candidates.Add($file.FullName)}
  }
 }
 # Validate the entire candidate list before deleting its first member.
 foreach($path in $candidates){$null=Get-VeryShGeneratedPath -Path $path -Root $rootPath}
 foreach($path in ($candidates | Sort-Object)){Remove-VeryShGeneratedPath -Path $path -Root $rootPath -WhatIf:$WhatIfPreference}
}

if(!$FunctionsOnly){
 $removed=@(Clear-VeryShReleaseHistory -Root $WorkspaceRoot -WhatIf:$WhatIfPreference)
 [long]$bytes=($removed | Measure-Object -Property Bytes -Sum).Sum
 [pscustomobject]@{RemovedItems=$removed.Count;FreedBytes=$bytes;FreedMiB=[math]::Round($bytes/1MB,2)}
}
