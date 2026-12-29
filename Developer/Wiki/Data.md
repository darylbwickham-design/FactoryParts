[API](Reference) · [Formula.json](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/PartsLab/Formula.json) · [Consumer code](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/PartsLab/Source/PartsLab/Private/PartsLab.cpp)

## A DataTable example

PartsLab defines FPartsLabFormula, a consumer-owned FTableRowBase with Ingredients and Products arrays of FFactoryItemQuantity plus Seconds. Its editor commandlet imports this complete JSON row and checks both sides against its compiled recipe.

```json
[
  {
    "Name": "Gear",
    "Ingredients": [{"Id":"FactoryParts.Material.Iron","Amount":2}],
    "Products": [{"Id":"FactoryParts.Material.Gear","Amount":1}],
    "Seconds": 8
  }
]
```

With PartsLab built, import the JSON as a Data Table using Parts Lab Formula as row type in a content-enabled consumer. Get Data Table Row for Gear, break the row, and run Resolve Amounts on each array. Branch on both results and validate Seconds before using the data. A consumer can also expose the same arrays on a Blueprint Data Asset. Retain and cook the asset in the consumer.

```cpp
// Formula is a const FPartsLabFormula& from the consumer's table.
TArray<FItemAmount> Inputs, Outputs;
FString Error;
if (!UFactoryItemLibrary::ResolveAmounts(Formula.Ingredients, Inputs, Error, {}) ||
    !UFactoryItemLibrary::ResolveAmounts(Formula.Products, Outputs, Error, {}) ||
    !FMath::IsFinite(Formula.Seconds) || Formula.Seconds <= 0.f)
{
    return false;
}
// The consumer can now validate its producer and prepare its own recipe.
```

The lab's retail recipe is native. Its JSON is a checked authoring example. Parts does not watch loose files, register JSON recipes or apply settings to other mods. A modpack needs a consumer that imports its chosen format and supplies its own recipes. Avoid sending author data to an untrusted runtime loader.

## Add a private namespace

1. In a content plugin named FoundryLab, create a concrete FGItemDescriptor child named Desc_Pin. Supply name, description, valid form, stack size, icon and mesh. Follow the [SML item guide](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/SimpleMod/item.html).
2. Create a Data Asset of type FactoryItemExtension under /FoundryLab/. Set Plugin to FoundryLab. Leave Schema, ApiMajor, MinApiMinor and ContentRevision at 1. Add an Items row with Id `FoundryLab.Material.Pin` and the generated class Desc_Pin_C.
3. Hold the asset through a cooked reference and pass it in the Extensions array to Find Item, Search Items or Resolve Amounts on each call. Without that explicit input the new ID is unknown. You still own the class and every recipe. No provider profile is required.
4. Verify the asset and class are included on all peers. Advance the positive content revision on structural changes. Do not reassign an existing ID to another item.

The plugin must be one valid segment. IDs begin with the plugin followed by a dot, contain 1–128 ASCII letters, digits, underscores, hyphens or dots, and have no empty segments. FactoryParts, FactoryIndustry and Game are reserved. The asset and its classes must belong to that content mount or matching native script package. Repeating the identical asset pointer is harmless. A null or empty manifest, incompatible version, duplicate ID, duplicate class, foreign owner, missing, abstract, deprecated or superseded class, empty item name, nonpositive stack size or unsupported form rejects collection. The API does not audit third-party art. A provider cannot override a built-in, shadow its alias or use this route to rename another plugin's item.
