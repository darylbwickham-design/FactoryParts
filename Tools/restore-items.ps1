# Optional recovery for maintainers. The public checkout already contains the item art.
param([Parameter(Mandatory)][string]$Ready,[switch]$Restore)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
$art=(Get-Content "$root/Developer/items.json" -Raw | ConvertFrom-Json).items.art
$rows=@{}
foreach ($row in (Import-Csv "$Ready/catalogue.csv")) {
    if ($rows.ContainsKey($row.name)) { throw "Duplicate $($row.name)" }
    $rows[$row.name]=$row
}
$pending=[Collections.Generic.Queue[string]]::new()
foreach ($key in $art) { $pending.Enqueue("I_$key"); $pending.Enqueue("SM_$key") }
$verified=[ordered]@{}
while ($pending.Count) {
    $key=$pending.Dequeue()
    if ($verified.Contains($key)) { continue }
    $entry=$rows[$key]
    if ($key -cnotmatch '^[A-Za-z0-9_]+$' -or $entry.container -notin @('HighwaterProfiles','HighwaterWorkshop') -or
        $entry.target_object -cne "/FactoryParts/Works/$key.$key") { throw "Unexpected record $key" }
    $source="$Ready/Mods/FactoryParts/Content/Works/$key.uasset"
    $dest="$root/Content/Works/$key.uasset"
    if ((Get-FileHash -LiteralPath $source).Hash -ne $entry.sha256) { throw "Bad source $key" }
    if (Test-Path -LiteralPath $dest) {
        if ((Get-FileHash -LiteralPath $dest).Hash -ne $entry.sha256) { throw "Local modifications to $key" }
    }
    $verified[$key]=$entry.sha256
    foreach ($dep in ($entry.dependencies -split ' \| ')) {
        if (!$dep) { continue }
        if ($dep -cnotmatch '^/FactoryParts/Works/(\w+)$') { throw "Unexpected import $dep" }
        $pending.Enqueue($Matches[1])
    }
}
Write-Output "Verified $($verified.Count) packages including dependencies"
if ($Restore) {
    foreach ($key in $verified.Keys) {
        $dest="$root/Content/Works/$key.uasset"
        if (!(Test-Path -LiteralPath $dest)) {
            [IO.File]::Copy((Resolve-Path "$Ready/Mods/FactoryParts/Content/Works/$key.uasset").Path,$dest,$false)
        }
    }
    [IO.File]::WriteAllText("$root/Developer/item-art-sha256.json", ($verified | ConvertTo-Json).Replace("`r","") + "`n")
}
