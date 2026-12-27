param([string]$Engine='D:/UECSS87/Engine', [ValidateSet('Standalone','PartsLab','Cook')][string]$Mode='Standalone')
$ErrorActionPreference='Stop'
$q=(Resolve-Path "$PSScriptRoot/../.qa/Q").Path
$options=@(
    ('"{0}/FactoryGame.uproject"' -f $q), ('-AbsLog="{0}/{1}.log"' -f $q,$Mode),
    '-Unattended','-NullRHI','-NoSound','-NoAudio','-NoSplash','-NoCrashDialog','-NoLiveCoding',
    '-NoAnalytics','-NoP4','-NoZenAutoLaunch','-ddc=InstalledNoZenLocalFallback','-NoAssetRegistryCache',
    '-NoWriteLocalCache','-NoSaveConfig','-NoLoadingScreen','-stdout','-FullStdOutLogOutput'
)
if ($Mode -eq 'Cook') {
    $options+=@('-run=Cook','-TargetPlatform=Windows+WindowsServer',('-CookDir="{0}/Mods/FactoryParts/Content"' -f $q),
        '-DLCName=FactoryParts','-BasedOnReleaseVersion=SMLNonExistentBasedOnReleaseVersion',
        '-AllowUncookedAssetReferences','-errorOnEngineContentUse','-corelimit=3','-NoDistributedShaderCompiler',
        '-NoXGE','-DisablePlugins=PartsLab','-NoSteam','-NoEOS','-NoMessageBox','-NoLogWindow')
} elseif ($Mode -eq 'Standalone') {
    $options+=@('-run=ResavePackages','-Package=/FactoryParts/Catalogue','-Verify','-NoShaderCompile','-DisablePlugins=PartsLab')
} else {
    $options+=@('-run=PartsLab','-NoShaderCompile','-EnablePlugins=PartsLab')
}
$started = Get-Date
$process=Start-Process "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -WindowStyle Hidden -ArgumentList $options -WorkingDirectory $q -Wait -PassThru -RedirectStandardOutput "$q/$Mode.stdout" -RedirectStandardError "$q/$Mode.stderr"
Get-Content "$q/$Mode.log" -Tail 12
if ($process.ExitCode) { throw "Commandlet exit $($process.ExitCode)" }
if ($Mode -eq 'PartsLab') {
    $report=Get-Item "$q/Saved/PartsLab.txt"
    if ($report.LastWriteTime -lt $started) { throw 'Stale PartsLab report' }
    Get-Content $report.FullName
}
