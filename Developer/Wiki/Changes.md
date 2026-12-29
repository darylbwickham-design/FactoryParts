[Home](Home) · [Setup](Setup) · [Source at 0b0ab08](https://github.com/darylbwickham-design/FactoryParts/tree/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41) · [Testing](Verification)

## Upgrading to 0.4.2-dev

Set the FactoryParts requirement to `^0.4.2` for new consumers. Update exact version pins and rebuild native consumers against the same headers and binaries on every peer. The plugin version distinguishes the item-capable build from earlier 0.4.1 checkouts. No public binary release accompanies this source update.

| Contract | Compatibility |
| --- | --- |
| Item API | 1.1, manifest schema 1, content revision 1 |
| Inventory | 532 native classes and 492 aliases retain their identities |
| Shared plans | Contract 1 and saved stamp schema 2 remain unchanged |
| Settings | JSON version 1 remains supported. The remote reply format changed, so match builds across peers. |

## Settings

For large scopes use `ExportProfilePages`. A page contains at most 128 settings and 24,000 encoded characters. A single value can contain up to 16,384 characters. Both the ID and value must be JSON strings. The editor labels each field with its stable ID to distinguish repeated labels. **Copy profile page** cycles through the pages. Paste each one before copying the next.

```cpp
// Inside a bool consumer function with UFactorySettings* Settings and APlayerController* Player.
TArray<FString> Pages;
FString Error;
if (!Settings || !Settings->ExportProfilePages(Player, false, Pages, Error))
{
    return false;
}
// Each entry is an independent JSON profile. Retain the entire array.
```

Use `true` for local preferences. The example requests world and next-start settings, which require the host or an authorized server administrator. Preview each edited page separately, then apply its canonical text with its own baseline. Applying a page commits that page only. If the baseline changes, the editor keeps the draft and asks for a fresh preview. The single-profile export returns an empty string when paging is required.

## Integration checks

* Use campaign IDs of at most 96 characters without a vertical bar. Reserve `None` and `Vanilla`. Registration, startup and network validation use the same length bound.
* Extension items need a positive stack size. See [data and extensions](Data) for ownership and validation rules.
* Stock descriptor lookups share a weak cache. Native class defaults still load icons and meshes so recipes that refer directly to the classes have their artwork. Startup and memory measurements remain pending.
* Outpost integration is optional for Parts. The [adapter handoff](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/Outpost-optional-bridge.md) describes consumer responsibilities and acceptance tests. Installing Parts alone does not install a bridge or activate a campaign.
* The [source verifier](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Tools/verify.cjs) checks generated classes, artwork and catalogue pages. The combined checkout has a separate [consumer check](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Tools/check-consumers.cjs). Historical import uses pinned inputs and writes recovery data separately from the maintained catalogue.
