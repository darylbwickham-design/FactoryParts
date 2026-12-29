# Outpost standalone and optional integration

Engineering handoff for the combined development checkout. Factory Parts 0.4.1-dev, item API 1.1, world-plan contract 1, stamp schema 2. The adapter below is a consumer implementation target. This review covers source only.

## Where the dependency came from

The earliest retained combined snapshot, `0a52f99` (26 December 2026), already requires Parts in `FactoryOutpost.uplugin` and the public dependencies in `FactoryOutpost.Build.cs`. Its `Private/OutpostGameWorldModule.cpp` guards both construction and initialization on `UFactoryWorldPlan`. It registers the site capability and Rift layout there. The corresponding initial module exports are `ba6ba99` and `a2f6b48`. History does not identify an earlier introducing commit or developer.

The original design in `Sol-Handoff/Contract.md` sections 1–2 required Parts for each feature. It placed neutral contracts in the existing asset plugin to avoid a seventh dependency and coordinated validation, ownership, ordering and reversible activation across features. The dependency predates the item catalogue. The current requirement supersedes that deployment choice for Outpost.

**Decision** — keep Parts passive. Its descriptor requires SML alone. Its existing [plan](../Source/FactoryParts/Public/FactoryWorldPlan.h), [settings](../Source/FactoryParts/Public/FactorySettings.h), [mount and event](../Source/FactoryParts/Public/FactoryCapabilities.h) and [actor binding](../Source/FactoryParts/Public/FactoryActorBinding.h) contracts suffice. Retain the legacy `-FactoryOutpostVanilla` alias. No sibling lookup, adapter registration, campaign selection, recipe registration or additional network startup belongs in Parts.

## Outpost owner

* Run the local Outpost plan, settings, authority and site implementation with the game, SML and required engine plugins. Keep reflected fields, public signatures, base classes, private code and cooked references independent of Parts. Marking a plugin optional cannot remove UHT imports or DLL symbols. In local mode use `[FactoryOutpost.Startup]`. Check a restart with conflicting settings in the two INI sections, with and without a bridge.
* Keep one optional `IOutpostPlanBridge` registration before game-instance construction. The consumer owns the adapter until all worlds have torn down. Reject competing or late installation. Keep the adapter stateless across worlds. Never switch coordinators mid-world or silently resolve locally after a shared failure.
* Preserve the public profile entry points. The change from `FFactoryDefinition` and `FFactoryCapabilityRequirement` to Outpost types affects typed callers, Blueprint pins and data assets. Supply conversion examples, recompile dependent modules and test asset upgrades. Matching field names do not establish binary or serialization compatibility.
* The shared build owner must change `Sol-Handoff/dependencies.json` to `"FactoryOutpost": []`, retaining the separate Industry and Highwater requirements. Update stage 2 of `Sol-Handoff/stages.json` to exercise only Outpost. Keep a separate mixed install test. `Modules/Tools/steam_build.py` uses this graph both to disable unrelated plugins for cooking and to reject mismatched descriptors during packaging. `verify_steam_set.py` also reads it. A cook with Parts still enabled cannot prove independence. Check the other stage entries before treating the historical six-stage check as current.

## Adapter owner — Campaign or an explicitly installed interoperability plugin

Compile the adapter where both APIs are required. Highwater can own it privately for Campaign. To support shared mounts or old shared worlds without Campaign, provide the same adapter independently and ensure a single installer. Simply installing Parts beside standalone Outpost must leave both usable. It does not supply a bridge. A world or consumer requiring shared capabilities must have the adapter available before startup.

Use `UOutpostPlan::Install` at consumer module startup and `Remove` at shutdown. Map the in-progress `FactoryOutpost/Public/OutpostPlan.h` contract as follows. For every world call use that world's subsystem. Treat a missing subsystem as unavailable.

| Bridge operation | Existing Parts implementation and obligations |
| --- | --- |
| `Selection`, `Knows` | `UFactoryWorldPlan::StartupSelection()` and `KnowsCampaign(Id)`. Keep the vanilla override, then `-FactoryCampaign=`, then `[FactoryParts.Startup] Campaign` in Game.ini. Blank or Vanilla selects none. Reject unresolved selections at freeze. |
| `Offer` | Validate `FactoryOutpost.Plan` and its range against v1. Convert `FOutpostPlanOffer` to `FFactoryProvider`, changing only the contract ID to `FactoryParts.WorldPlan`. Preserve owner, pack ID, asset root, schema, revision, requirements, capabilities, campaign scope and definitions. Call `RegisterProvider` during construction. Propagate failures. Identical repeats are permitted. |
| `Handler` | Convert to `FFactoryHandler` with the same ID, owner and version. Wrap the owned callbacks and convert each incoming definition back to Outpost. Register once via `RegisterHandler`. Preserve absent callbacks and read-only preparation. Any applying handler needs undo. |
| `Finish` | During initialization call `Freeze(StartupSelection(), Error)` then `Apply(nullptr, Error)` on success. Let any participating root finish first. All offers and handlers must already be collected. Keep the actual save check when the world state binds. |
| `Read`, `Applied` | Return false without a valid `GetPlan()`. If requested, copy stamp, ordered providers, ordered definitions and reachable IDs to the first snapshot. Support a null destination as a validity query. **Read must work during Prepare**, before `HasApplied()` is true. Use `HasApplied()` for Applied. Recheck validity after rejection. |
| `Reject`, `Committed` | `RejectAppliedWorld(Reason)` invalidates the plan and reverses attempted effects. Keep undo idempotent. Forward an authoritative success once on the game thread via `PublishCommitted` with original ID, source GUID, transaction GUID and schema. Check its result. The broadcast itself does no deduplication. Never pay again from a listener. |
| `Settings`, `Transport`, `Open` | Register `AddStartupSelection()` once per world and use `UFactorySettings::Add` for each world field. Map Number and Structured **by name** because enum ordinals differ. Preserve bounds, text, read, normalize, validate, write, capture-undo and notification. Check rejected fields. Use `RegisterTransport(GameInstance)` during game-instance construction and `Open(Player)` for the UI. Transport installs the Parts network preflight. |
| `MountClass` | Return a concrete consumer UCLASS deriving from `UOutpostMountHost` and implementing `IFactoryMountHost`. Forward site ID, query, try-hold, commit, cancel and release to the corresponding Outpost methods. Translate seats and requests field by field. `AttachToSite` creates the one transient component. No second seat store. |

Convert nested routes, shipment actions, order item classes and amounts explicitly. Preserve soft paths, bounds, port lists, structural versions, target/field, ordering, trial gates, track endings and presentation text. Avoid casts between unrelated structs. Handle unknown versions and enum values as errors.

## Shared identity and Campaign

1. Forward the original `FactoryOutpost` provider with `FactoryOutpost.Sites` v1. Its entry `FactoryOutpost.Layout.Rift` uses bounds (-4000,-4000,-500) to (4000,4000,20000) and port IDs from `GetConveyorAnchors(100.f)`. The structural stamp includes those bounds and ports. Keep pose-dependent clearance separate. Adding an adapter pack would change the stamp.
2. Forward `FactoryOutpost.Profiles` only when requested. Preserve `FactoryOutpost.Profiles.Resolve` with handler `FactoryOutpost.Resolve` owned by `FactoryOutpost`, the Rift layout, and each profile's `<ProfileId>.OutpostBinding` requiring that resolver. Keep existing inactive selection offers and legacy binding IDs. Avoid reconstructing any of these in Campaign.
3. In `HighwaterWorldModule.cpp` retain `Highwater.Campaign`, requiring `FactoryOutpost.Sites` and `FactoryIndustry.Production`. With Highwater selected, register `Highwater.Outpost` / `Highwater.Hardware.821` via `RegisterProfile`, combined site, provider controls, hardware revision and `Highwater.Guide`. Preserve dependencies on `FactoryIndustry.Resolve` and `Highwater.Hardware.821.OutpostBinding`. The reachable `Highwater.Campaign.Rules` row must remain the exclusive writer of `FactoryOutpost.Sites` / `CampaignRecipeProvider`. Keep claim/release ownership checks. Campaign owns recipes, progression, payment and unlocks. With Campaign off, menu availability must not activate those effects.
4. Check `FieldStand.cpp` at placement and teardown. It finds a concrete Outpost component before calling Parts interface functions. Guard interface support before executing, including on old or missing hosts. The subclass also supports Industry's interface discovery. Retain authority, requester, equipment identity, clearance, token expiry and cleanup on failure or dismantle.

## Save and network boundaries

Preserve Outpost save schema 1, provider state and fingerprint independently of plan schema 2. A matching shared stamp requires bound structure, campaign and schema. Test the mismatched-tag readers for legacy `FactoryPlanStamp` and `FactoryActorBinding` with original serialized data. Preserve GUID, exact path and class in the same world for Hub, Rift, foundation, storage and each occupied socket. Streaming must neither load a cell forcibly nor reassign by location. Do not redirect Parts types globally.

Require a matching saved identity or an explicit tested migration. Never reinterpret an unreadable binding as a new world or adopt an unmarked loaded save into an explicit profile. On mismatch stop before advancing, charging or writing, undo staged changes and report the original profile needed. Clients must wait for replicated binding and provider fingerprint. In shared mode retain the SML `FactoryParts` messages 1 and 2 for startup choice and connection-specific server stamp. Standalone Outpost must validate its own peers without that transport.

## Acceptance after play ends

Use isolated builds, disposable profiles and save copies. Record plugin manifests, import lists, logs, stamps, fingerprints and before/after ledgers. Run shared tests with both registration orders and with Industry initializing first.

**First stamp comparison** — use campaign None, only the native FactoryOutpost pack, Sites v1 and the single entry Rift layout with six ports `factoryoutpost.input.01` through `.06` and all other fields at defaults. A lightweight model using the format strings in Parts `WriteDefinition` and Outpost `AppendRow` produced identical 337-byte UTF-8 inputs and SHA-1 `A95374991A5E831B4691E17886A5124B9CC6C608` (lowercase names, LF endings, no trailing NUL). Compare both actual UE implementations and the original saved stamp. This is a predicted fixture, never a fallback value. Additional packs or reachable rows require separate fixtures.

| Configuration or fault | Required observation |
| --- | --- |
| SML + Parts only | Catalogue resolves. No Outpost import, active campaign, gameplay edits or automatic shared handshake. Recheck PartsLab separately for opt-in item input and output. |
| SML + Outpost only, Parts absent from build and runtime | Compile, cook, inspect DLL imports and asset registry for Parts references, package, load, build and use Hub/Rift, configure, save, reload, stream and reconnect. No missing script package or Parts handshake. |
| Both, no adapter | Fresh local Outpost and passive Parts coexist. No campaign or false claim of integrated mounts. Verify local save identity across Parts installation/removal. |
| Shared adapter with and without Industry | Compare old and new stamps for identical participating packs. Test unchanged vanilla and explicit profiles, ordered guide data, committed events, simultaneous seat claims, cancellation, timeout, dismantle and reload. Exactly one authority wins. |
| Highwater installed off, then selected in a separate profile | Off leaves vanilla rules intact. Selected resolves the actual sites, Industry and profile marker before activation. Build and dismantle a FieldStand. Complete one shipment and reconnect. One payment, movement and grant. |
| Missing adapter/capability, late offer, conflicting writer, failed handler or different peer selection/stamp/fingerprint | Reject the affected integration. Verify no partial gameplay effects, reverse undo including the failing apply, clean disconnect and no state leakage into a second world. |
| Legacy saves and malformed identities | Test matching and changed profiles, unknown tags, partial orders, unloaded actors, wrong classes and occupied sockets. Compare IDs, queued movements and ledger after round trip. Refuse incompatible copies without overwriting them. |

Source check at handoff time compared 67 normalized reflected field declarations and defaults across 11 Outpost/Parts struct pairs, including all 28 definition fields. It also checked the 13 bridge methods, the Parts source tree against the local public branch tracking ref, the SML-only plugin list and the 532-row API 1.1 catalogue. These checks establish a mapping target only. Compilation, cook, archive imports, save conversion, live activation and network behavior remain acceptance work.
