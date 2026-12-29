# Factory Parts 0.4.2-dev · item API 1.1

## Current source checks

The 0.4.2 candidate retains API 1.1. Do not reuse 0.4.1 binaries or commandlet results for acceptance. Run `node Tools/verify.cjs` from the module. In a Visual Studio developer shell run `cl /nologo /std:c++20 /W4 /WX /Zs Tools/profile-rules.test.cpp` for compile-time checks of the same paging, reply and network field rules used at runtime. These checks need no game. They do not compile the Unreal modules.

For a combined installation, the Campaign owner must update any exact 0.4.1 dependency before using 0.4.2. Keep the game and SML compatibility targets unchanged. Match host and client plugin builds because the settings RPC response now carries explicit success and page continuation flags.

## Historical build evidence for 0.4.1-dev at 156dea5

The isolated project used CSS UE 5.6.1, SML 3.12.1, the Steam 588266 content reference and MSVC 14.44. UnrealBuildTool and UnrealHeaderTool generated the editor and Steam Shipping actions. A full dependency rebuild was stopped. The Parts and PartsLab translation units were compiled and linked with the generated response files and matching SDK import libraries. This was a targeted build. No original SDK, installation, sibling module or save was updated.

* The editor standalone commandlet mounted only FactoryParts and SML as mods and opened the fitting catalogue. No campaign was selected. The editor reported zero errors and 17 warnings including SDK short type names. Static checks find no SML world root or schematic/recipe registration in Parts.
* PartsLab was compiled as a separate plugin. Its commandlet checked all 532 class defaults for nonabstract distinct identity, names, form, positive stack size, local icons and meshes. It tested 492 aliases, case-insensitive search, unknown IDs, duplicate alias quantities, nonpositive quantities, incompatible versions and a null extension. It imported Formula.json as an Unreal DataTable and compared both sides and the duration to the native gear recipe.
* A transient commandlet world manually initialized SML's real UModContentRegistry. Starting empty, registering the lab root's one schematic discovered two recipes and three item classes. This exercises registry callbacks. Normal game-world root discovery, milestone purchase and actual production still need a playtest.
* The isolated Windows and WindowsServer DLC cook reported 1,090 packages complete, zero errors and one warning for disabled Steam. Each target contained 1,087 matching .uasset and .uexp pairs. The re-based modular packager checked four shader formats (DX and Vulkan SM5/6), UnrealPak read back the Windows IoStore export list, and all six Steam ZIP entries passed CRC and SHA-256 checks. Private verification archive size 99,026,579 bytes, SHA-256 `2ee4f241286f35f72563b8114ae588d57af614c5d57ef3a3b10fa6285e7c9a58`. No binary release. A WindowsServer asset cook does not test server code.
* Existing public headers, the fitting catalogue, settings, bindings and plan implementation are unchanged. The combined import matched all 492 material/product bindings and Industry recipe keys. Sibling modules were reviewed at source level only.

## Reproduce

The portable source of truth is Developer/items.json. Run `node Tools/generate.cjs --write` and `node Tools/catalogue.cjs --write` only after reviewing intentional catalogue changes. Run `node Tools/verify.cjs` with Node 24 to compare generated sources, wiki tables, artwork and dependency versions.

In the combined checkout run `node Tools/import-items.cjs` to validate active recipe keys, explicit bindings, static class references and stock redirects. The check reads the Campaign table and the legacy Industry table when present. At least one table is required. This supports explicit bindings and runtime lookup. Runtime assignment and save migration need separate testing.

Supplying the CL 588266 `CommunityResources/Docs/en-US.json` path also reconstructs the original import from combined Git revision `0a52f99755444eb1296ec5fe7f32d719cb702a0b` and Sol-Handoff/item-art.csv. Historical recovery requires that commit locally. With that path, `--write` writes a comparison copy only to `.qa/recovered-items.json`. It cannot overwrite the maintained manifest.

The optional restore-items.ps1 tool needs the verified Ready archive, verifies dependencies and refuses mismatched files. The checked-in plugin already has the artwork.

For a standard build use the matching SDK and toolchain, with its FactoryGame.uproject and SML. Run these commands in the Parts checkout with PowerShell 7, passing a matching SDK path and the engine's Engine directory. The stage script copies only into .qa/Q. Use a fresh stage and avoid nesting a stage inside the source SDK. An ordinary UBT build may rebuild SDK dependencies. -PlanOnly requests reflection and build planning only.

```powershell
./Tools/stage.ps1 -Sdk $Sdk -Prepare -Build -Engine $Engine
./Tools/probe.ps1 -Mode Standalone -Engine $Engine
./Tools/stage.ps1 -Build -Consumer -Engine $Engine
./Tools/probe.ps1 -Mode PartsLab -Engine $Engine
./Tools/probe.ps1 -Mode Cook -Engine $Engine
node Tools/verify.cjs --stage
```

The standalone commandlet uses the temporary stage's copy of Catalogue. Run stage.ps1 again before cooking if the commandlet resaved it. For release engineering use the matching SML packaging toolchain and include the full Parts Content directory. A native descriptor is exported by the DLL. Its art must still be cooked. Verify the .utoc, .ucas, companion .pak, .modules manifest, plugin descriptor and DLL. Keep PartsLab separate.

The updated PartsLab probe must report its extension, settings page and campaign ID checks in addition to the existing item and registry count. Stage verification compares source, descriptor, consumer and content against the working copy. Use a fresh stage for new evidence.

## Live acceptance still required

1. In a new disposable Steam CL 588266 profile install SML and Parts only. Confirm stock onboarding, milestones, Constructor recipes and build menu against a vanilla control. No Parts Lab, campaign, automatic item grants or custom machine should appear. Check logs for missing packages and class errors.
2. In another fresh profile enable the separate PartsLab build. Buy Parts Lab in tier 1 for one Iron Rod. Run two four-second cycles on a stock Constructor with six rods. Transfer the two Iron Billets by belt to a second Constructor. Verify one Gear in eight seconds at 100%, inventory name, icon and belt mesh.
3. Save with billets and gears in storage. Reload with identical modules and verify stack identity and the purchased schematic. Check a client joining the same host. Test pipe types separately using a consumer's suitable fluid producer. Check startup cost and texture residency on the target machine. Never remove the library from a production save as a test.

4. Exercise two settings with identical section and label, 129 small fields and two 12,000-character fields. Verify page copies round-trip separately. Preview as a remote administrator, change the same field on the host, then apply remotely. The draft must survive rejection and require fresh preview. Check rollback, reconnect and a 96-character campaign name. Names over 96 or containing a vertical bar must be rejected before activation.
5. Compare cold SML startup with and without Parts. Check the FactoryParts_InitializeItem and FactoryParts_LoadPresentation CPU trace scopes and resident memory. Class defaults retain the native artwork for direct class consumers. The stock peer cache holds weak references only.

Game execution, multiplayer, Epic, Vulkan rendering, migration of old saves and combined campaign gameplay remain unverified.
