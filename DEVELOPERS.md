# Factory Parts integration

## Runtime dependencies

SML `^3.12.1`. See [the dependency manifest](dependencies.json). Engine plugins in the descriptor are supplied by the game environment.

Start with [FactoryPartCatalogue.h](Public/FactoryPartCatalogue.h). Create a catalogue with a stable Provider, SchemaVersion and ContentRevision. Load your catalogues before calling `UFactoryPartCatalogue::FindPart(Catalogues, Id, Variant, Part, Failure)`. It searches only the supplied array. Check the return value before using Part and display Failure if the variant is missing.

For a custom campaign, obtain `UFactoryWorldPlan` from the world. Register your uniquely named provider and handlers before the plan freezes. Let the world owner coordinate Freeze and Apply. Compare saved plan stamps before changing an existing world. For example, keep the same ID when replacing a mesh and change the content revision. Give a genuinely different part a new ID. See [world plan](Public/FactoryWorldPlan.h) and [capabilities](Public/FactoryCapabilities.h).

[Browse the public C++ reference headers](Public). These are interface snapshots. The Steam ZIP is a runtime build. For native compilation use matching editor modules and generated headers in your Satisfactory development project. Do not put the reference headers into the game Mods folder.

## Consumer plugin

Add this entry to your .uplugin Plugins array. For C++ add `FactoryParts` to PrivateDependencyModuleNames in Build.cs, or use PublicDependencyModuleNames when exposing its types from your public headers. Declare FactoryParts directly too if you call its API.

```json
{
  "Name": "FactoryParts",
  "Enabled": true,
  "SemVersion": "^0.4.1"
}
```
