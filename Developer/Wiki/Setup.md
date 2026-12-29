[Home](Home) · [Recipe walkthrough](Recipes)

## Install a matching development copy

Use the 0.4.2-dev checkout and its own `Developer/PartsLab`. Older 0.4.1 builds exist both with and without native item exports. A runtime API check cannot repair a missing DLL export. Build with the same revision on the host and all clients.

Use a separate working [Satisfactory modding SDK](https://docs.ficsit.app/satisfactory-modding/latest/index.html) for game build 588266 with CSS Unreal 5.6.1 and SML 3.12.1. In PowerShell, start beside FactoryGame.uproject with unused Mods/FactoryParts and Mods/PartsLab paths.

```powershell
# Start in the SDK project directory. Use an unused sibling directory for the source.
$Parts = Join-Path (Split-Path -Parent $PWD.Path) FactoryParts-0.4.2-source
if (Test-Path -LiteralPath $Parts) { throw "Choose an unused checkout path" }
git clone --branch development-0.4.1 --single-branch https://github.com/darylbwickham-design/FactoryParts.git $Parts
if ($LASTEXITCODE) { throw "Clone failed" }
git -C $Parts switch --detach 0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41
if ($LASTEXITCODE) { throw "Checkout failed" }
if ((Get-Content "$Parts/FactoryParts.uplugin" -Raw | ConvertFrom-Json).SemVersion -ne '0.4.2') {
    throw 'Use the matching 0.4.2 checkout'
}
node "$Parts/Tools/verify.cjs"
if ($LASTEXITCODE) { throw 'Verification failed' }
New-Item -ItemType Directory -Path Mods/FactoryParts -ErrorAction Stop
Copy-Item "$Parts/Source","$Parts/Content","$Parts/FactoryParts.uplugin" Mods/FactoryParts -Recurse
```

The verification command uses Node 24. All required editable artwork is checked in. Regenerate project files and build FactoryEditor Win64 Development. Enable plugin content in the Content Browser to browse the artwork. For the classes use the descriptor class picker, the Class Viewer or [the catalogue](Catalogue). The runtime module loads at PostDefault. A native class has no individual Blueprint asset to drag from the Content Browser.

For a first test, copy Developer/PartsLab from the same checkout as Parts. The [complete example](https://github.com/darylbwickham-design/FactoryParts/tree/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/PartsLab) includes the consumer plugin, recipe classes, test fixture and JSON row. Rebuild after copying.

```powershell
if (Test-Path Mods/PartsLab) { throw "Use an unused PartsLab directory" }
Copy-Item "$Parts/Developer/PartsLab" Mods/PartsLab -Recurse
```

PartsLab owns a tier 1 milestone and two Constructor recipes. Keep it out of normal builds. The example inside Developer is source material and does not activate itself in a standard Parts installation. Follow [Testing](Verification) for the headless test and fresh-world checks.

## Declare your consumer

For the 0.4.2 candidate, merge these entries into your consumer's .uplugin Plugins array once. Keep your existing plugin settings. Use the same source and cooked builds on clients and host.

```json
[
  {"Name":"SML","Enabled":true,"SemVersion":"^3.12.1"},
  {"Name":"FactoryParts","Enabled":true,"SemVersion":"^0.4.2"}
]
```

For native code include these dependencies in your module rules. Dependencies exposed in public headers should be public dependencies.

```csharp
PrivateDependencyModuleNames.AddRange(new[] {
    "Core", "CoreUObject", "Engine", "FactoryGame", "SML", "FactoryParts"
});
```

Build Parts before compiling a consumer that uses its headers. Use the dependency declarations to order loading. A hard reference needs the installed plugin at load time. A lookup failure branch cannot rescue a missing required DLL. A modpack author can install a cooked consumer or configure a consumer which exposes settings. Copying source or JSON beside a retail executable does not register an item or recipe.

For registration, use one [SML Game World Module](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/SimpleMod/gameworldmodule.html) per consumer. Prepare conditional data at Construction, register the selected schematics at Initialization, then respect the [registry freeze](https://docs.ficsit.app/satisfactory-modding/latest/Development/ModLoader/Registry.html). The automatic Schematics list runs before the Blueprint Initialization event. Keep conditional schematics out of that list until validated. Parts itself needs no Game World Module.
