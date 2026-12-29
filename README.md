# Factory Parts

Factory Parts 0.4.2-dev supplies 532 native inventory descriptors, their original icons and meshes, shared fittings, finishes and integration contracts. Installing it with SML leaves vanilla recipes, machines, unlocks and menus alone. Recipe authors select classes, quantities, producers, timing and progression. No campaign or equipment plugin is required.

## Using an item

Read the [developer wiki](https://github.com/darylbwickham-design/FactoryParts/wiki) and [machine-readable catalogue](Developer/items.json). Look up `FactoryParts.Material.Gear` with `UFactoryItemLibrary::FindItem` or select `/Script/FactoryParts.FPMaterial_Gear` as the descriptor class in your FGRecipe. For native code include `FactoryItems.h` and use `UFPMaterial_Gear::StaticClass()`. These are three ways to select one item. The class defaults retain their artwork. Use the [independent PartsLab plugin](Developer/PartsLab) in a separate SDK Mods directory to try a complete recipe chain. See [verification](Developer/Verification.md). Require FactoryParts ^0.4.2 for new consumers. Earlier 0.4.1 builds exist with and without the item API. Rebuild native consumers and match versions on every peer. The catalogue, item API 1.1 and plan stamp schema 2 retain their identities.

The project owner confirms that the original Factory Parts artwork is theirs and grants permission to use it. This supersedes the earlier private-testing note on the recovered catalogue. No rights to other parties' work or game assets are granted. Stock descriptor references resolve in the game.

## Fitting and finish catalogue

Explicitly load `/FactoryParts/Catalogue.Catalogue` when needed. Pass it and any opted-in developer catalogues to `UFactoryPartCatalogue::FindPart`. Pass `standard` as the variant for the shipped fittings and finishes. Define a new catalogue with your own provider and stable namespaced IDs. An extension can supply a distinct variant for an existing ID. Duplicate ID and variant pairs from separate catalogues fail the lookup.

The result carries a soft asset reference. Request the asset through Unreal's streaming manager and keep it alive as long as your component or UI uses it. Resolve `RequiredParts` through the same catalogues. Bounds, pivots and socket transforms use local centimetres with positive X forward. The meshes keep their recovered pivots and material slots. Geometry with a different mating frame needs its own compatible definition.

The shared fittings include the belt and pipe pieces, collar and lining. The lining preserves the Void and Falloff material order. The two finishes are Bench Paint and Early Paint. The build's part sources and registry report record the stable IDs, original payload selection and authored asset dependencies.

## Contracts

- `FFactoryPack` declares a provider's plugin, asset root, schema and content revision, plus its contract and capability version ranges. A consuming coordinator owns selection and validation.
- `IFactoryMountHost` describes a site's stable ID, seat frames, fit envelopes and occupants. Querying is read-only. The host owns authority and expiry checks on holds. Commit with the actual constructed actor in the same world. Cancel a failed hold or release an occupied seat by its exact equipment actor.
- `IFactoryEventListener` receives a committed transaction. The publisher owns the source and transaction IDs and decides when success is final. Give each listener its own duplicate suppression when it persists effects or repeats delivery. A listener has no role in approving or charging for the action.

## World plan

Register a provider and its typed handlers in the SML construction phase. The first participating module to initialize freezes the selected plan after all providers have registered. Use stable namespaced IDs and explicit required definitions. Use a route list when several recipes can reach the same definition. Campaign IDs use at most 96 characters without a vertical bar. Vanilla and None are reserved. A layout lists the physical ports it can actually supply. A definition that uses the layout names its required ports.

The resolver orders packs by capability dependencies. Definitions on the same track can name existing definitions in `Before` and `After`. A track can declare one explicit ending. Shipment actions carry a native phase or a registered order ID alongside a motion ID. A new order can reuse an authored motion.

An extension pack can set `ExtendsCampaign` to contribute only when that campaign is selected. Declare the campaign capability as a prerequisite and use your own namespace for new definitions. A Highwater shipment on `Highwater.Guide` uses `Shipment=Order`, a stable order and movement ID, and a typed `ShipmentCost`. Anchor it between existing guide rows after commissioning. Its payment advances the Highwater guide and plays a Rift clip independently of Project Assembly. The original native final phase still decides the ending.

Keep preparation read-only and supply a matching undo for every handler that writes. A handler gets its typed definition and reports a specific failure. The coordinator prepares every reachable handler before applying and unwinds attempted handlers in reverse order on failure. Receipts use the selected ID and a structural fingerprint. Cosmetic titles carry no weight in the fingerprint. Advance your definition's structural revision when its data or handler meaning changes.

After an authoritative transaction succeeds, publish its stable event ID, source ID and transaction ID through `UFactoryWorldPlan::PublishCommitted`. Subscribe only for the current world. The publisher is responsible for replication and the listener owns deduplication and local feedback.

## Settings and saved references

Participating features register `FFactorySetting` values with `UFactorySettings`. Use stable field IDs, a section, label, default and scope. Supply live reads and validation, a write callback and an exact restoration callback. Use `PreviewProfile` and `ApplyProfile` from Blueprint or C++. Apply revalidates the payload and rejects a stale baseline. Local preferences are a separate profile scope from world and next-start rules. A remote world edit must come from an authorized server administrator.

Profiles use `{"version":1,"settings":[{"id":"YourPlugin.Section.Field","value":"true"}]}`. Bind choice values to registered IDs. Stage partial profiles by listing their fields and use the preview to read the effective changes. The settings editor can stage defaults for a field, section or profile. Use ExportProfilePages to export large scopes. Each page is an independently editable version 1 profile, limited to 128 entries and 24,000 encoded characters. Preview and apply each page separately. A rejected edit retains the draft and requires a fresh preview.

Use `Structured` for a bounded JSON definition. Normalize to a canonical string and run the same runtime preflight in preview and commit. `CaptureUndo` can capture the exact saved state before an edit. Publish feature notifications from `NotifyCommitted` after the profile succeeds.

`FFactoryActorBinding` pins the saved actor path and class in the current world. Its ID and paths survive serialization. Keep the binding during streaming and release a reservation when its owner explicitly dismantles or detaches the item. Resolve an unloaded binding after its actor returns.

## Steam 588266 owner check

Use a fresh save in the Factory Parts profile. Verify a normal vanilla start, the ordinary onboarding prompts and the expected build and recipe menus. Look for unexpected entries, campaign activation and Factory Parts load errors. No new player-visible content is expected. If the load fails, keep the profile log and report the build ID from its manifest.
