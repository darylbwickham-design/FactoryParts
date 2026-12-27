[Home](Home) · [Recipe walkthrough](Recipes)

## Install a matching development copy

Use a separate working [Satisfactory modding SDK](https://docs.ficsit.app/satisfactory-modding/latest/index.html) for game build 588266 with CSS Unreal 5.6.1 and SML 3.12.1. In PowerShell, start beside FactoryGame.uproject with unused Mods/FactoryParts and Mods/PartsLab paths.

```powershell
git clone --branch development-0.4.1 https://github.com/darylbwickham-design/FactoryParts.git Mods/FactoryParts
git -C Mods/FactoryParts switch --detach 156dea5f0d7e3e5a09602a90f57daeec53f1bca4
node Mods/FactoryParts/Tools/verify.cjs
```

The optional verification command uses Node 24. All required editable artwork is checked in. Regenerate project files and build FactoryEditor Win64 Development. Enable plugin content in the Content Browser to browse the artwork. For the classes use the descriptor class picker, the Class Viewer or [the catalogue](Catalogue). The runtime module loads at PostDefault. A native class has no individual Blueprint asset to drag from the Content Browser.

For a first test, copy the [complete example](https://github.com/darylbwickham-design/FactoryParts/tree/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Developer/PartsLab) as a sibling plugin and rebuild.

```powershell
Copy-Item Mods/FactoryParts/Developer/PartsLab Mods/PartsLab -Recurse
```

PartsLab owns a tier 1 milestone and two Constructor recipes. Keep it out of normal builds. The example inside Developer is source material and does not activate itself in a standard Parts installation. Follow [Testing](Verification) for the headless test and fresh-world checks.

## Declare your consumer

Merge these entries into your consumer's .uplugin Plugins array once. Keep your existing plugin settings. Use the same source and cooked builds on clients and host.

```json
[
  {"Name":"SML","Enabled":true,"SemVersion":"^3.12.1"},
  {"Name":"FactoryParts","Enabled":true,"SemVersion":"^0.4.1"}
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
