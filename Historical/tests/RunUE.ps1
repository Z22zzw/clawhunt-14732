param([Parameter(Mandatory=$true)][string]$EngineRoot,[switch]$Package)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$project="$root\LumingCampFighter\LumingCampFighter.uproject"
$starter="$root\starter\LumingCampStarter\LumingCampStarter.uproject"
$bin="$EngineRoot\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$batch="$EngineRoot\Engine\Build\BatchFiles"
foreach($file in $project,$starter,$bin,"$batch\Build.bat","$batch\RunUAT.bat"){
 if(!(Test-Path -LiteralPath $file)){throw "Missing $file"}
}
$out="$PSScriptRoot\UE-"+(Get-Date -Format 'yyyyMMdd-HHmmss')
New-Item -ItemType Directory -Path $out|Out-Null
foreach($proj in $starter,$project){
 $target=([IO.Path]::GetFileNameWithoutExtension($proj))+'Editor'
 & "$batch\Build.bat" $target Win64 Development "-Project=$proj" -WaitMutex -NoHotReloadFromIDE | Tee-Object "$out\$target.log"
 if($LASTEXITCODE){throw "Build failed $target"}
}
$proc=Start-Process -FilePath $bin -ArgumentList "`"$project`" -NullRHI -Unattended -NoSound -NoSplash -NoP4 -ExecCmds=`"Automation RunTests Luming.`" -TestExit=`"Automation Test Queue Empty`" -ReportExportPath=`"$out\Report`" -AbsLog=`"$out\Engine.log`"" -PassThru -Wait -WindowStyle Hidden
if($proc.ExitCode){throw "Automation process exit $($proc.ExitCode)"}
$report=Get-Content -Raw "$out\Report\index.json"|ConvertFrom-Json
if($report.succeeded -lt 2 -or $report.failed -gt 0){throw 'Automation tests failed or not discovered'}
if($Package){
 & "$batch\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=$out\Build" -unattended |Tee-Object "$out\Packaging.log"
 if($LASTEXITCODE -or !(Get-ChildItem "$out\Build" -Recurse -Filter LumingCampFighter.exe)){throw 'Package failed or Windows launcher missing'}
}
Write-Output "Report in $out. Keyboard, HUD, map and packaged play still need a real session."