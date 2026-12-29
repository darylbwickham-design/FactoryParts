[Home](Home) · [Item mapping](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/items.json) · [Industry 1.1](https://github.com/darylbwickham-design/FactoryIndustry/wiki) · [Outpost 1.1](https://github.com/darylbwickham-design/FactoryOutpost/wiki)

## Use exactly the same IDs in a campaign

For the existing Gear order the campaign chooses two Iron Billets, one Gear, eight seconds, the Toolbench role and its own progression. Parts supplies only the descriptors. A separate mod may use the vanilla Constructor as [PartsLab](Recipes) does.

```cpp
// Inside a consumer's bool preparation method, before registration.
FFactoryItemQuantity Billet, Gear;
Billet.Id = TEXT("FactoryIndustry.Material.Iron"); // Existing recipe key
Billet.Amount = 2;
Gear.Id = TEXT("FactoryParts.Material.Gear");     // Canonical key
Gear.Amount = 1;
TArray<FItemAmount> Needs, Goods;
FString Error;
if (!UFactoryItemLibrary::ResolveAmounts({Billet}, Needs, Error, {}) ||
    !UFactoryItemLibrary::ResolveAmounts({Gear}, Goods, Error, {}))
{
    UE_LOG(LogTemp, Error, TEXT("Gear order unavailable: %s"), *Error);
    return false;
}
// Use Needs and Goods in the consumer's UFGRecipe definition.
```

For an Industry 1.1 profile, the consumer keeps its own cooked FGRecipe, FGSchematic and Job. Choose compatible equipment, enable its set and follow [Industry setup](https://github.com/darylbwickham-design/FactoryIndustry/wiki/Setup). For Outpost, use the returned descriptor in the order's native item field. Keep the site policy, payment, schedule and movement in that consumer. Neither plugin is a prerequisite for Parts.

## Highwater handoff

The original combined 8.7.13 snapshot used separate native inventory classes. Migrating consumers can resolve existing keys at runtime. The checklist covers both states. Update any exact 0.4.1 dependency before loading the 0.4.2 build. In the combined source checkout, run `node Tools/check-consumers.cjs` from FactoryParts to check references. The checker reads the Campaign table and, where present, the older Industry table. It does not prove runtime activation. No redirects, node swaps or recipe reassignments run in Parts.

1. At the consumer's binding preparation step replace the material/product class values from CampaignRecipeBindings.inl with FindItem using the existing full alias as key. Keep equipment, vanilla and producer lookups intact. All 438 materials and 54 bound products have exact aliases. Fail preparation with the offending ID if any required lookup fails.
2. Move the other 40 product references and the product replacement map in WorksCatalog.cpp using the canonical Product IDs and the legacy column. Update every related cost, reward, manual recipe, order, filter and inventory comparison together. Never mix one old input class with a newly resolved output class for the same stock. Remove redundant Highwater stock CDO setup only after auditing those callers. The special Outpost Kit, building descriptors and distributions stay with their owners.
3. Cassiterite and the ten seam materials are offered as inventory items. A UFGItemDescriptor cannot substitute for UFGResourceDescriptor in a native node API. Preserve the campaign's resource descriptors, scanning, geology, hazards and node hooks. Map extracted goods to the shared inventory class where the campaign can do so safely. Test node mining, collection, drill filtering and downstream use before switching those identities.
4. The alias column resolves strings, never serialized UObject paths. No automatic migration is supplied. Maintain a backup, explicitly handle the old /Script/Highwater classes in the owning plugin and verify inventory, belts, refunds, filters, research, schematics and save reload. Avoid a CoreRedirect while a source class still exists or when its required type differs. Change structural revisions where the plan changes. Verify a disposable old save and a fresh world with matching peers.
5. Original item art is independently cooked under /FactoryParts/Works. Existing Industry workpiece references may still use their own mount. Audit direct mesh consumers before deduplicating another plugin's payload. No sibling changes are included here.
