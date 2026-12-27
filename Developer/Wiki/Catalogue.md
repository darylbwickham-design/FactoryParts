[Home](Home) · [Machine-readable catalogue](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Developer/items.json) · [Native declarations](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Source/FactoryParts/Public/FactoryItems.h)

## Browse 532 items

Choose by the first letter of the **stable key** after Material. or Product. Both families are usable as ingredients and outputs. Form determines whether a belt or a pipe can carry them.

* [Materials A through C](Materials-A-C)
* [Materials D, including DP](Materials-D)
* [Materials E through P](Materials-E-P)
* [Materials Q through Z](Materials-Q-Z)
* [All products](Products)

For one search across every page, open the JSON above or run the following in the plugin root. Replace gear with a name, key, old class or description. In Blueprint call Search Items with an empty query for all entries.

```powershell
$items = (Get-Content Developer/items.json -Raw | ConvertFrom-Json).items
$items | Where-Object { "$($_.id) $($_.name) $($_.description) $($_.legacy) $($_.alias)" -match 'gear' } |
    Select-Object id, name, form, stack, classPath, alias
$items | Where-Object { !$_.alias } | Select-Object id, name
```

The 438 materials and 94 products cover 454 solids, 60 liquids and 18 gases. There are 492 alias mappings and 40 products outside the original Industry bindings. Lack of a binding says nothing about use in a different campaign system. The original 892 icon names include 360 earlier variants. DrawnBars used the CuRod geometry. Treating each art revision as a new item would split existing stock.

## Read a row

For Gear, `FactoryParts.Material.Gear` is the API ID. `FactoryIndustry.Material.Gear` is its supported lookup alias. `/Script/FactoryParts.FPMaterial_Gear` is the saveable native class path. C++ uses `UFPMaterial_Gear::StaticClass()`. There is no Blueprint _C suffix on a native path.

In the JSON, legacy records the old campaign class for migration planning. peer is a stock class reference for defaults, never a replacement ingredient. art is the suffix of `/FactoryParts/Works/I_P_V3_Gear.I_P_V3_Gear` and `/FactoryParts/Works/SM_P_V3_Gear.SM_P_V3_Gear` after I_ or SM_. Optional energy and radiation fields default to zero. Stack and form use the suffixes of EStackSize and EResourceForm. Query actual stack count through UFGItemDescriptor::GetStackSize.

The project owner confirms permission to use the original Parts artwork. No game assets are redistributed. [Checksums](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Developer/item-art-sha256.json) cover all 1,072 item art packages and dependencies. Four are shared with the older fittings. Keep the catalogue, source and cook together.
