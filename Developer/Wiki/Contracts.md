[Home](Home) · [Public header directory](https://github.com/darylbwickham-design/FactoryParts/tree/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Source/FactoryParts/Public)

These pre-existing contracts remain available separately from item API 1.1. A recipe using the item classes needs none of the optional provider setup below.

## Fittings and finishes

Load `/FactoryParts/Catalogue.Catalogue` explicitly. Pass the loaded asset and any selected extension catalogues to [UFactoryPartCatalogue::FindPart](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Source/FactoryParts/Public/FactoryPartCatalogue.h) with Id, Variant, Part and Failure. Use `standard` for installed variants. Schema must be 1. Missing assets, invalid catalogues and duplicate ID/variant pairs fail. A new variant can reuse the ID. The returned FFactoryPart contains a soft Asset, LocalBounds, Pivot, Sockets, MaterialSlots, Swatches, LodCount, CollisionProfile, RequiredParts, SourceSHA256 and Redistribution. Stream assets and retain references while in use. Resolve dependencies with the same catalogues. Frames are local centimetres, positive X forward. Keep the lining's Void then Falloff material slots.

| ID | Object name under /FactoryParts/Works |
|---|---|
| FactoryParts.Port.BeltIn | SM_Port5BeltIn |
| FactoryParts.Port.BeltOut | SM_Port5BeltOut |
| FactoryParts.Port.PipeIn | SM_Port5PipeIn |
| FactoryParts.Port.PipeOut | SM_Port5PipeOut |
| FactoryParts.Port.Collar | SM_Port5Collar |
| FactoryParts.Port.Lining | SM_Port5Lining |
| FactoryParts.Finish.BenchPaint | M_BenchPaint |
| FactoryParts.Finish.EarlyPaint | MI_EarlyPaint |

These are geometry and material references. They cannot be used as FItemAmount classes. The archived asset's private-testing notice predates the owner's permission to use their artwork.

## Packs, mounts and events

[FactoryCapabilities.h](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Source/FactoryParts/Public/FactoryCapabilities.h) defines FFactoryPack (Id, Plugin, AssetRoot, SchemaVersion, ContentRevision, Contract, Requirements). FFactoryCapabilityRequirement uses Id and inclusive MinVersion/MaxVersion, both default 1. IFactoryMountHost exposes GetFactorySiteId and QueryFactorySeats for a read-only view. FFactorySeat includes Id, WorldFrame, LocalClearance, AcceptedTags, Occupant and bReserved. Supply Seat, EquipmentClass, RequiredClearance, Tags and Requester in FFactoryMountRequest. The authoritative host checks generation, fit and expiry. TryHoldFactorySeat returns a hold GUID or failure. CommitFactorySeat needs the constructed actor in the same world. CancelFactoryHold on failure and ReleaseFactorySeat with the exact seat and actor on removal.

FFactoryCommittedEvent carries Id, Source, Transaction and SchemaVersion (1). PublishCommitted after authoritative success. Use OnCommitted for a world-scoped subscription or implement IFactoryEventListener::OnFactoryEventCommitted. The listener owns deduplication. It cannot veto or charge again.

## World plans

[FactoryWorldPlan.h](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Source/FactoryParts/Public/FactoryWorldPlan.h) defines contract 1 and save stamp schema 2. StartupSelection reads FactoryOutpostVanilla first, then FactoryCampaign=, then Campaign in [FactoryParts.Startup] in Game.ini. Empty or Vanilla selects no campaign. A library lookup never selects a campaign.

RegisterProvider and RegisterHandler during SML Construction. A provider declares Pack, Campaign or ExtendsCampaign, Capabilities and Definitions. Use Requires or alternative Routes, real PhysicalPorts for layout checks, Before and After for track order, and stable revisioned handler IDs. Freeze after collection. Check GetPlan, HasApplied, CheckSelection, CampaignOptions and DescribeProviders. Apply validates the saved or replicated stamp, prepares reachable handlers read-only and unwinds attempted writes via Undo on failure. FFactoryResolvedPlan provides Find and Track. Publish committed actions only after the transaction succeeds. Preserve the original plan for an existing save unless explicitly migrating it.

## Settings and saved actor paths

[FactorySettings.h](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Source/FactoryParts/Public/FactorySettings.h) exposes UFactorySettings::Add, Fields, Open, CanManageWorld, ExportProfile, PreviewProfile and ApplyProfile. Register a stable FFactorySetting with its scope (Local, World or NextStart), type (Toggle, Number, Choice or Structured), defaults, live reads, normalization, validation, write and restore callbacks. CaptureUndo can retain exact state. NotifyCommitted runs after success. Keep local and authorized world edits separate. Preview first and pass its baseline to ApplyProfile. Stale baselines fail. Max profile length is 24,000 and max value length is 16,384 characters. [Settings schema](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Developer/settings-profile.schema.json).

```json
{"version":1,"settings":[{"id":"YourPlugin.Section.Field","value":"true"}]}
```

The example requires a registered field. It cannot add recipes. [FFactoryActorBinding](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Source/FactoryParts/Public/FactoryActorBinding.h) saves Id, ActorPath and ActorClass. Bind records a valid same-world actor once. IsBound checks the GUID. Matches validates class, path and world. Resolve returns a matching loaded actor or null without forcing a cell load. Keep the binding during streaming.
