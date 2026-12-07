param([ValidateSet('Local','Host','Join')][string]$Mode='Local', [string]$Server='127.0.0.1', [int]$Port=19876)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$hostExe=Join-Path $root 'dist/runtime/vwtcc.exe'
if(!(Test-Path -LiteralPath $hostExe)){& (Join-Path $root 'build.ps1')}
if($Mode -eq 'Host'){
 Push-Location $root
 try { & $hostExe (Join-Path $PSScriptRoot 'server.verysh') $Port } finally {Pop-Location}
 exit $LASTEXITCODE
}
if($Mode -eq 'Join'){
 Push-Location $root
 try { & $hostExe (Join-Path $PSScriptRoot 'client.verysh') "ws://${Server}:${Port}/tanks" } finally {Pop-Location}
 exit $LASTEXITCODE
}
$serverProcess=Start-Process -FilePath $hostExe -ArgumentList @('samples/tanks/server.verysh',"$Port") -WorkingDirectory $root -WindowStyle Hidden -PassThru
$players=@()
try {
 Start-Sleep -Milliseconds 500
 if($serverProcess.HasExited){throw 'Tank server exited; check that the port is available.'}
 1..2 | ForEach-Object {
  $players+=Start-Process -FilePath $hostExe -ArgumentList @('samples/tanks/client.verysh',"ws://127.0.0.1:${Port}/tanks") -WorkingDirectory $root -WindowStyle Hidden -PassThru
 }
 $players | ForEach-Object { $_.WaitForExit() }
 if(!$serverProcess.WaitForExit(5000)){ $serverProcess.Kill(); $serverProcess.WaitForExit() }
} finally {
 foreach($process in $players+@($serverProcess)){if(!$process.HasExited){$process.Kill();$process.WaitForExit()};$process.Dispose()}
}
