[Setup](Setup) · [Full example source](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/PartsLab/Source/PartsLab/Private/PartsLab.cpp) · [Class declarations](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/PartsLab/Source/PartsLab/Private/PartsLab.h)

## Make a Gear from two Iron Billets

Use either the native PartsLab plugin or your own Blueprint version for this exercise. Running both creates two sets of unlocks. The item library contributes no recipes of its own.

| Consumer recipe | Ingredient | Product | Duration | Producer |
|---|---|---|---|---|
| Billet | 3 vanilla Iron Rods | 1 FactoryParts.Material.Iron | 4 s | stock Constructor |
| Gear | 2 FactoryParts.Material.Iron | 1 FactoryParts.Material.Gear | 8 s | stock Constructor |

At 100% clock, one Constructor can supply 15 billets per minute, enough for one other Constructor to make 7.5 gears per minute. Budget 45 rods per minute. Include the billet recipe or another reachable source for the input.

## Blueprint

1. In your content mod create two Blueprint classes derived from FGRecipe. Name them Recipe_Billet and Recipe_Gear. Use the Ingredients and Product arrays in Class Defaults. Each entry has an Item Class and integer Amount.
2. For Recipe_Billet choose the vanilla `Desc_IronRod_C` class with amount 3. Choose `FPMaterial_Iron` as the product class with amount 1. This is Iron Billet. For Recipe_Gear choose that same billet class with amount 2, then `FPMaterial_Gear` with amount 1 as product. Use the [class paths](Catalogue) to disambiguate names.
3. Set Manufacturing Duration to 4 and 8 seconds respectively. For Produced In use the buildable class `/Game/FactoryGame/Buildable/Factory/ConstructorMk1/Build_ConstructorMk1.Build_ConstructorMk1_C` on both. Avoid the building descriptor or its construction recipe. Compile and save.
4. Create an FGSchematic Blueprint named Schematic_PartsLab. Choose Milestone, tier 1, name Parts Lab, cost one vanilla Iron Rod. Add a recipe unlock (the concrete Unlock Recipe entry derived from FGUnlockRecipe) to Unlocks. Put the two recipes in its recipe list. Save.
5. Create or reuse one root GameWorldModule Blueprint. Enable Root Module and add Schematic_PartsLab once to Schematics. Cook the consumer and install it alongside matching SML and Parts. Follow the [acceptance steps](Verification).

The SDK's native UFGUnlockRecipe base is abstract. If your editor lacks a concrete entry, create a Blueprint child of FGUnlockRecipe first or use the compiled UPartsLabUnlock example. For background see SML's [recipe guide](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/SimpleMod/recipe.html) and [item guide](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/SimpleMod/item.html).

## C++

These are the key lines from the compiled UFGRecipe subclass. The consumer owns each field. See the complete source above for the input recipe, unlock, milestone and root.

```cpp
#include "FactoryItems.h"

UPartsLabGear::UPartsLabGear()
{
    mIngredients.Emplace(UFPMaterial_Iron::StaticClass(), 2);
    mProduct.Emplace(UFPMaterial_Gear::StaticClass(), 1);
    mManufactoringDuration = 8.f;
    mProducedIn.Emplace(FSoftObjectPath(TEXT(
        "/Game/FactoryGame/Buildable/Factory/ConstructorMk1/Build_ConstructorMk1.Build_ConstructorMk1_C")));
}
```

`mManufactoringDuration` is the SDK spelling. FItemAmount holds a descriptor subclass and count. SML walks the registered schematic's recipe unlocks, then the products and ingredients of each recipe. It registers the referenced items implicitly. A standalone search result does not make an item obtainable. Avoid registering the same schematic twice.

## Blueprint lookup

Call Supports with 1, 1, 1. Use Find Item with Id `FactoryParts.Material.Gear` and leave Extensions empty. Branch on Return Value. On failure print Error and skip the dependent definition. On success break Factory Item Info and pass Descriptor into an Item Class pin, such as Make Item Amount. Search Items returns an array for a browser or picker. These nodes do not rewrite FGRecipe class defaults. For authoring static recipes, use the class picker above.
