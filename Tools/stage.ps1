param([string]$Sdk, [switch]$Prepare, [switch]$Consumer, [switch]$Build, [switch]$PlanOnly, [string]$Engine='D:/UECSS87/Engine')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
$stage="$root/.qa/Q"
function Copy-PartsInputs($from,$to) {
    & robocopy $from $to /E /XJ /R:0 /W:0 /NP /NFL /NDL /NJH /NJS /XD Intermediate Saved .git /XF *.pdb
    if ($LASTEXITCODE -ge 8) { throw "Failed copying $from" }
}
if ($Prepare) {
    if (Test-Path "$stage/FactoryGame.uproject") { throw 'Use a fresh stage' }
    $project=Get-Content "$Sdk/FactoryGame.uproject" -Raw | ConvertFrom-Json
    foreach ($dir in @('Source','Config','Build','Plugins','Binaries','Mods/SML','Content')) {
        Copy-PartsInputs "$Sdk/$dir" "$stage/$dir"
    }
    $project.Plugins=@($project.Plugins | Where-Object { $_.Name -notin @('FactoryIndustry','FactoryOutpost','FactoryAnomalies','FactorySounds','Highwater','OutpostExample','FactoryParts') })
    $project.Plugins+=@{Name='FactoryParts';Enabled=$true}
    $project | ConvertTo-Json -Depth 32 | Set-Content "$stage/FactoryGame.uproject" -Encoding utf8NoBOM
}
if (!(Test-Path "$stage/FactoryGame.uproject")) { throw 'Run with -Prepare -Sdk first' }
foreach ($dir in @('Source','Content')) {
    Copy-PartsInputs "$root/$dir" "$stage/Mods/FactoryParts/$dir"
}
Copy-Item "$root/FactoryParts.uplugin" "$stage/Mods/FactoryParts/"
if ($Consumer) {
    Copy-PartsInputs "$root/Developer/PartsLab" "$stage/Mods/PartsLab"
}
if ($Build -or $PlanOnly) {
    $targets = @('-Module=FactoryParts')
    if ($PlanOnly) { $targets += '-SkipBuild' }
    if ($Consumer) { $targets += '-Module=PartsLab' }
    & "$Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.exe" FactoryEditor Win64 Development "-Project=$stage/FactoryGame.uproject" @targets -NoHotReload -NoEngineChanges -NoUBA -MaxParallelActions=3 "-Log=$stage/check.log"
    if ($LASTEXITCODE) { throw 'Editor build failed' }
}
