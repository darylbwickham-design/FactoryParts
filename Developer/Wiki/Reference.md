[Home](Home) · [Public API header](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Source/FactoryParts/Public/FactoryItemLibrary.h) · [Implementation](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Source/FactoryParts/Private/FactoryItemLibrary.cpp) · [Shared contracts](Contracts)

## UFactoryItemLibrary

Use these static functions on the game thread after module loading. The library has no world context, subscription, campaign selector or global extension registration. Built-in definitions have content revision 1. Pass `{}` in C++ or leave the Blueprint Extensions pin empty for built-ins.

| Function | Inputs | Outputs and result |
|---|---|---|
| Supports | int32 Major, MinMinor, Schema | Pure bool. Accepts major 1, minimum minor 0 or 1 and schema 1. Current ApiMajor and ApiMinor are both 1. |
| FindItem | FName Id, Extensions | bool, FFactoryItemInfo Item, FString Error. Resolves a full canonical ID or listed alias. Clears Item on failure. A built-in missing its icon or mesh fails here. |
| SearchItems | FString Query, Extensions | bool, TArray of FFactoryItemInfo Items, FString Error. Case-insensitive substring over ID, alias, title, description and class path. Empty query lists all. Sorted lexically by canonical ID. Zero matches is successful. Discovery lists definitions even if local art is damaged. Use FindItem before committing. |
| ResolveAmounts | TArray of FFactoryItemQuantity Requests, Extensions | bool, TArray of FItemAmount Amounts, FString Error. Returns the entire side of a bill in request order. Empty list, missing item, nonpositive amount or repeated canonical ID fails the whole call and clears output. Aliases participate in duplicate detection. |

The C++ order for all three lookups is input, output by reference, error string by reference, `const TArray<UFactoryItemExtension*>& Extensions`. Each call validates the complete supplied extension set. A malformed unrelated extension also fails the call. Errors are human-readable diagnostics. Branch on the bool. Outputs are copies. Do not mutate CDOs.

## Types

| Type | Fields and defaults |
|---|---|
| FFactoryItemInfo | FName Id and Alias (None if absent), TSubclassOf<UFGItemDescriptor> Descriptor, FText Title and Description, EResourceForm Form (RF_INVALID when empty), int32 Revision (0 when empty). |
| FFactoryItemQuantity | FName Id, int32 Amount (1). Blueprint-editable. Uses native FItemAmount units, including the game's fluid conversion. |
| FFactoryItemEntry | FName Id and TSubclassOf<UFGItemDescriptor> Descriptor. A concrete class owned by the extension. |
| UFactoryItemExtension | UDataAsset with FName Plugin, int32 Schema, ApiMajor, MinApiMinor, ContentRevision (all default 1) and Items array of FFactoryItemEntry. [Validation](Data). |
| UFactoryItem | Abstract UFGItemDescriptor. HasPresentation() checks both icons and mesh. [Concrete public classes](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Source/FactoryParts/Public/FactoryItems.h) are final. Derive a new item from UFGItemDescriptor. |

IDs are FNames, compared case-insensitively. Use canonical spelling for persistence. Plugin version, API version, schema, content revision and the separate world-plan contract are different compatibility checks. An API call compiled against missing exports cannot run on an old binary. Pin matching revisions and verify before starting the world.

ResolveAmounts validates identity and quantity. Recipe authors still check form, integer conversion and overflow, available input and output lanes, duration, throughput, byproduct disposal, gates and availability. A solid-only Constructor cannot process a gas. No API here adds sink points or edits vanilla progression.
