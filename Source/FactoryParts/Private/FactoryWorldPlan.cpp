#include "FactoryWorldPlan.h"
#include "FactoryProfileRules.h"

#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/SecureHash.h"

namespace
{
FString Key(FName Id) { return Id.ToString().ToLower(); }

bool InNamespace(FName Id, FName Owner)
{
    return !Owner.IsNone() && Key(Id).StartsWith(Key(Owner) + TEXT("."));
}

bool Supported(const FFactoryCapabilityRequirement& Requirement, int32 Version)
{
    return Requirement.MinVersion > 0 && Requirement.MinVersion <= Version && Version <= Requirement.MaxVersion;
}

bool ValidBounds(const FBox& Bounds)
{
    if (!Bounds.IsValid || Bounds.Min.ContainsNaN() || Bounds.Max.ContainsNaN()) return false;
    const FVector Span = Bounds.GetSize();
    return Span.GetMin() > 0 && Span.GetMax() <= 100000.0;
}

FString NameList(const TArray<FName>& Names)
{
    TArray<FString> List;
    for (FName Name : Names) List.Add(Key(Name));
    List.Sort();
    FString Result;
    for (const FString& Name : List) Result.Appendf(TEXT("%d:%s"), Name.Len(), *Name);
    return Result;
}

void WriteDefinition(FString& Payload, const FFactoryDefinition& Definition)
{
    Payload.Appendf(TEXT("%s|%s|%s"), *NameList({Definition.Id}), *NameList({Definition.Handler}),
        *NameList({Definition.Layout}));
    Payload.Appendf(TEXT("|%d|%d|%d|%d|"), Definition.HandlerVersion, Definition.StructuralRevision,
        Definition.bEntry ? 1 : 0, Definition.bRequired ? 1 : 0);
    Payload.Appendf(TEXT("%s|%s|%s|%d|%d|%d|%s|%s|"), *NameList({Definition.Track}),
        *NameList(Definition.Before), *NameList(Definition.After), Definition.bEndsTrack ? 1 : 0,
        static_cast<int32>(Definition.Shipment), Definition.NativePhase,
        *NameList({Definition.Order}), *NameList({Definition.Movement}));
    Payload.Appendf(TEXT("%s|%s|"), *NameList({Definition.Target}), *NameList({Definition.Field}));
    if (!Definition.Schematic.IsNull() || !Definition.TrialPhaseClass.IsNull() || !Definition.ShipmentCost.IsEmpty())
    {
        Payload.Appendf(TEXT("gate=%s|trial=%s|anchor=%d|offset=%.9g|"), *Definition.Schematic.ToString().ToLower(),
            *Definition.TrialPhaseClass.ToString().ToLower(), Definition.TrialAfterNative, Definition.TrialPriorityOffset);
        TArray<FString> Items;
        for (const auto& Item : Definition.ShipmentCost)
            Items.Add(FString::Printf(TEXT("%s=%d"), *Item.Item.ToString().ToLower(), Item.Amount));
        Items.Sort();
        Payload += FString::Join(Items, TEXT(",")) + TEXT("|");
    }
    Payload.Appendf(TEXT("%s|%s|%s|"), *NameList(Definition.Requires), *NameList(Definition.RequiredPorts),
        *NameList(Definition.PhysicalPorts));
    if (Definition.Bounds.IsValid)
        Payload.Appendf(TEXT("%.17g,%.17g,%.17g,%.17g,%.17g,%.17g|"), Definition.Bounds.Min.X,
            Definition.Bounds.Min.Y, Definition.Bounds.Min.Z, Definition.Bounds.Max.X,
            Definition.Bounds.Max.Y, Definition.Bounds.Max.Z);
    TArray<FString> Routes;
    for (const auto& Route : Definition.Routes) Routes.Add(NameList(Route.Requires));
    Routes.Sort();
    Payload += FString::Join(Routes, TEXT("|")) + TEXT("\n");
}
}

bool FFactoryPlanStamp::Matches(const FFactoryPlanStamp& Other) const
{
    return IsBound() && Other.IsBound() && Schema == Other.Schema && Campaign == Other.Campaign &&
        Structure == Other.Structure;
}

const FFactoryDefinition* FFactoryResolvedPlan::Find(FName Id) const
{
    return Definitions.FindByPredicate([Id](const FFactoryDefinition& Definition) { return Definition.Id == Id; });
}

TArray<const FFactoryDefinition*> FFactoryResolvedPlan::Track(FName Id) const
{
    TArray<const FFactoryDefinition*> Result;
    if (Id.IsNone()) return Result;
    for (const auto& Definition : Definitions)
        if (Definition.Track == Id && Reachable.Contains(Definition.Id)) Result.Add(&Definition);
    return Result;
}

bool UFactoryWorldPlan::IsCampaignNameValid(const FString& Name)
{
    return FactoryProfileRules::FitsCampaignField(*Name, Name.Len(), MaxCampaignLength) &&
        Name == Name.TrimStartAndEnd() && !Name.Equals(TEXT("None"), ESearchCase::IgnoreCase);
}

FName UFactoryWorldPlan::StartupSelection()
{
    const TCHAR* CommandLine = FCommandLine::Get();
    if (FParse::Param(CommandLine, TEXT("FactoryOutpostVanilla"))) return NAME_None;
    FString Selection;
    if (!FParse::Value(CommandLine, TEXT("FactoryCampaign="), Selection) && GConfig)
        GConfig->GetString(TEXT("FactoryParts.Startup"), TEXT("Campaign"), Selection, GGameIni);
    Selection.TrimStartAndEndInline();
    if (Selection.IsEmpty() || Selection.Equals(TEXT("Vanilla"), ESearchCase::IgnoreCase)) return NAME_None;
    // An invalid nonempty selection must never turn into NAME_None or a truncated real ID.
    return IsCampaignNameValid(Selection) ? FName(*Selection) : FName(TEXT("|InvalidCampaign"));
}

FFactoryProvider UFactoryWorldPlan::NativeProvider(FName Plugin, FName Capability)
{
    FFactoryProvider Provider;
    Provider.Pack.Id = Plugin;
    Provider.Pack.Plugin = Plugin;
    Provider.Pack.AssetRoot = TEXT("/") + Plugin.ToString();
    Provider.Pack.Contract.Id = TEXT("FactoryParts.WorldPlan");
    Provider.Capabilities.Add(Capability, ContractVersion);
    return Provider;
}

bool UFactoryWorldPlan::RegisterProvider(const FFactoryProvider& Provider, FString& Error)
{
    const FFactoryPack& Pack = Provider.Pack;
    for (FName Id : {Provider.Campaign, Provider.ExtendsCampaign})
    {
        if (!Id.IsNone() && (Id == TEXT("Vanilla") || !IsCampaignNameValid(Id.ToString())))
        {
            Error = FString::Printf(TEXT("Provider %s has an invalid campaign ID. Use up to %d characters without | or reserved Vanilla."), *Pack.Id.ToString(), MaxCampaignLength);
            return false;
        }
    }
    if (bFrozen || Pack.Id.IsNone() || Pack.SchemaVersion != 1 || Pack.ContentRevision < 1 ||
        Pack.Plugin.IsNone() || Pack.AssetRoot != TEXT("/") + Pack.Plugin.ToString() ||
        Pack.Contract.Id != TEXT("FactoryParts.WorldPlan") || !Supported(Pack.Contract, ContractVersion) ||
        (!Provider.Campaign.IsNone() && !Provider.ExtendsCampaign.IsNone()))
    {
        Error = FString::Printf(TEXT("Provider %s has an invalid manifest or registered after freeze"), *Pack.Id.ToString());
        return false;
    }
    if (const FFactoryProvider* Existing = Providers.Find(Pack.Id))
    {
        if (FFactoryProvider::StaticStruct()->CompareScriptStruct(Existing, &Provider, 0)) return true;
        Error = FString::Printf(TEXT("Conflicting definitions for provider %s"), *Pack.Id.ToString());
        Failure = Error;
        return false;
    }
    Providers.Add(Pack.Id, Provider);
    return true;
}

bool UFactoryWorldPlan::RegisterHandler(FFactoryHandler Handler, FString& Error)
{
    if (bFrozen || !InNamespace(Handler.Id, Handler.Owner) || Handler.Version < 1 ||
        (Handler.Apply && !Handler.Undo) || Handlers.Contains(Handler.Id))
    {
        Error = FString::Printf(TEXT("Invalid, duplicate or late handler %s"), *Handler.Id.ToString());
        if (!bFrozen) Failure = Error;
        return false;
    }
    const FName Id = Handler.Id;
    Handlers.Add(Id, MoveTemp(Handler));
    return true;
}

const FFactoryResolvedPlan* UFactoryWorldPlan::Freeze(FName Campaign, FString& Error)
{
    if (bFrozen)
    {
        Error = Campaign == Plan.Stamp.Campaign ? Failure : TEXT("Startup selection changed after registration froze");
        return Error.IsEmpty() && bValid ? &Plan : nullptr;
    }
    bFrozen = true;
    Plan.Stamp.Campaign = Campaign;
    auto Reject = [&](FString Reason) -> const FFactoryResolvedPlan*
    {
        Failure = Error = MoveTemp(Reason);
        return nullptr;
    };
    if (!Failure.IsEmpty()) return Reject(Failure);
    if (!Campaign.IsNone() && (Campaign == TEXT("Vanilla") || !IsCampaignNameValid(Campaign.ToString())))
        return Reject(FString::Printf(TEXT("Invalid startup campaign. Use up to %d characters without |, or select Vanilla."), MaxCampaignLength));
    int32 CampaignProviders = 0;
    TMap<FName, int32> Versions;
    TMap<FName, FName> CapabilityOwners;
    for (const auto& [Id, Provider] : Providers)
    {
        if (!Provider.Campaign.IsNone() && Provider.Campaign != Campaign) continue;
        if (!Provider.ExtendsCampaign.IsNone() && Provider.ExtendsCampaign != Campaign) continue;
        CampaignProviders += Provider.Campaign.IsNone() ? 0 : 1;
        Plan.Providers.Add(Id);
        for (const auto& [Capability, Version] : Provider.Capabilities)
        {
            if (!InNamespace(Capability, Id) || Version < 1 || Versions.Contains(Capability))
                return Reject(FString::Printf(TEXT("Invalid or duplicate capability %s"), *Capability.ToString()));
            Versions.Add(Capability, Version);
            CapabilityOwners.Add(Capability, Id);
        }
    }
    if (!Campaign.IsNone() && CampaignProviders != 1)
        return Reject(FString::Printf(TEXT("Selection %s needs exactly one installed campaign provider"), *Campaign.ToString()));
    Plan.Providers.Sort(FNameLexicalLess());
    TArray<FName> OrderedProviders;
    TSet<FName> OrderedProviderIds;
    while (OrderedProviders.Num() < Plan.Providers.Num())
    {
        const auto* Next = Plan.Providers.FindByPredicate([&](FName Id)
        {
            return !OrderedProviderIds.Contains(Id) &&
                !Providers.FindChecked(Id).Pack.Requirements.ContainsByPredicate([&](const auto& Requirement)
                {
                    const FName* Supplier = CapabilityOwners.Find(Requirement.Id);
                    return Supplier && *Supplier != Id && !OrderedProviderIds.Contains(*Supplier);
                });
        });
        if (!Next) return Reject(TEXT("The selected packs have a cyclic capability dependency."));
        OrderedProviders.Add(*Next);
        OrderedProviderIds.Add(*Next);
    }
    Plan.Providers = MoveTemp(OrderedProviders);
    TSet<FName> DefinitionIds;
    TMap<TPair<FName, FName>, FName> Writers;
    for (FName Id : Plan.Providers)
    {
        const auto& Provider = Providers.FindChecked(Id);
        for (const auto& Requirement : Provider.Pack.Requirements)
        {
            if (!Supported(Requirement, Versions.FindRef(Requirement.Id)))
                return Reject(FString::Printf(TEXT("Provider %s requires compatible %s (%d–%d)"),
                    *Id.ToString(), *Requirement.Id.ToString(), Requirement.MinVersion, Requirement.MaxVersion));
        }
        for (const FFactoryDefinition& Definition : Provider.Definitions)
        {
            if (!InNamespace(Definition.Id, Id) || Definition.StructuralRevision < 1 || DefinitionIds.Contains(Definition.Id))
                return Reject(FString::Printf(TEXT("Invalid or duplicate definition %s"), *Definition.Id.ToString()));
            if (!Definition.Handler.IsNone())
            {
                const auto* Handler = Handlers.Find(Definition.Handler);
                if (!Handler || Handler->Version != Definition.HandlerVersion || !Plan.Providers.Contains(Handler->Owner))
                {
                    if (!Definition.bRequired) continue;
                    return Reject(FString::Printf(TEXT("Definition %s needs handler %s at version %d"),
                        *Definition.Id.ToString(), *Definition.Handler.ToString(), Definition.HandlerVersion));
                }
            }
            if (!Definition.PhysicalPorts.IsEmpty() && !ValidBounds(Definition.Bounds))
                return Reject(FString::Printf(TEXT("Invalid physical bounds on %s"), *Definition.Id.ToString()));
            TSet<FName> Ports;
            for (FName Port : Definition.PhysicalPorts)
            {
                if (Port.IsNone() || Ports.Contains(Port))
                    return Reject(FString::Printf(TEXT("Invalid or duplicate port on %s"), *Definition.Id.ToString()));
                Ports.Add(Port);
            }
            if (!Definition.Target.IsNone() || !Definition.Field.IsNone())
            {
                if (Provider.Campaign.IsNone() || Definition.Target.IsNone() || Definition.Field.IsNone() || Definition.Handler.IsNone())
                    return Reject(FString::Printf(TEXT("Unauthorized target write on %s"), *Definition.Id.ToString()));
                const TPair<FName, FName> Target(Definition.Target, Definition.Field);
                if (const FName* Existing = Writers.Find(Target))
                    return Reject(FString::Printf(TEXT("%s and %s both write %s.%s"), *Existing->ToString(),
                        *Definition.Id.ToString(), *Definition.Target.ToString(), *Definition.Field.ToString()));
                Writers.Add(Target, Definition.Id);
            }
            DefinitionIds.Add(Definition.Id);
            Plan.Definitions.Add(Definition);
        }
    }
    Plan.Definitions.Sort([](const auto& A, const auto& B) { return A.Id.LexicalLess(B.Id); });
    for (const auto& Definition : Plan.Definitions)
    {
        if (Definition.Layout.IsNone() && Definition.RequiredPorts.IsEmpty()) continue;
        const auto* Layout = Plan.Definitions.FindByPredicate([&](const auto& Candidate) { return Candidate.Id == Definition.Layout; });
        if (!Layout || Definition.RequiredPorts.ContainsByPredicate([&](FName Port) { return !Layout->PhysicalPorts.Contains(Port); }))
            return Reject(FString::Printf(TEXT("Missing physical layout or port for %s"), *Definition.Id.ToString()));
    }
    bool bAdvanced;
    do
    {
        bAdvanced = false;
        const auto Ready = [&](const TArray<FName>& Needs)
        {
            return !Needs.ContainsByPredicate([&](FName Need) { return !Plan.Reachable.Contains(Need); });
        };
        for (const auto& Definition : Plan.Definitions)
        {
            if (Plan.Reachable.Contains(Definition.Id) || !Ready(Definition.Requires) ||
                (!Definition.Layout.IsNone() && !Plan.Reachable.Contains(Definition.Layout))) continue;
            if (Definition.Routes.ContainsByPredicate([&](const auto& Route) { return Ready(Route.Requires); }) ||
                (Definition.Routes.IsEmpty() && (Definition.bEntry || !Definition.Requires.IsEmpty())))
            {
                Plan.Reachable.Add(Definition.Id);
                bAdvanced = true;
            }
        }
    } while (bAdvanced);
    FString Structural = Key(Campaign) + TEXT("\n");
    for (FName Id : Plan.Providers)
    {
        const auto& Provider = Providers.FindChecked(Id);
        Structural += NameList({Id}) + TEXT("\n");
        TArray<FName> Capabilities;
        Provider.Capabilities.GetKeys(Capabilities);
        Capabilities.Sort(FNameLexicalLess());
        for (const auto Capability : Capabilities)
            Structural.Appendf(TEXT("%s=%d\n"), *NameList({Capability}), Provider.Capabilities.FindChecked(Capability));
    }
    TMap<FName, TSet<FName>> Predecessors;
    TMap<FName, FName> Endings;
    for (const auto& Definition : Plan.Definitions)
    {
        if (Definition.bRequired && !Plan.Reachable.Contains(Definition.Id))
            return Reject(FString::Printf(TEXT("No reachable route to %s"), *Definition.Id.ToString()));
        if (!Plan.Reachable.Contains(Definition.Id)) continue;
        const bool bHasTrack = !Definition.Track.IsNone();
        const bool bIsShipment = Definition.Shipment != EFactoryShipmentAction::None;
        if ((!bHasTrack && (bIsShipment || Definition.bEndsTrack || Definition.Before.Num() || Definition.After.Num())) ||
            (bIsShipment && Definition.Movement.IsNone()) ||
            ((Definition.Shipment == EFactoryShipmentAction::NativePhase) != (Definition.NativePhase > 0)) ||
            ((Definition.Shipment == EFactoryShipmentAction::TrialPhase || Definition.Shipment == EFactoryShipmentAction::Order) != !Definition.Order.IsNone()))
            return Reject(TEXT("Invalid ordered definition ") + Definition.Id.ToString());
        if (Definition.bEndsTrack)
        {
            if (Endings.Contains(Definition.Track)) return Reject(TEXT("Multiple endings for track ") + Definition.Track.ToString());
            Endings.Add(Definition.Track, Definition.Id);
        }
        for (FName Needed : Definition.Requires) Predecessors.FindOrAdd(Definition.Id).Add(Needed);
        if (!Definition.Layout.IsNone()) Predecessors.FindOrAdd(Definition.Id).Add(Definition.Layout);
        for (FName After : Definition.After)
        {
            const auto* Anchor = Plan.Find(After);
            if (!Anchor || Anchor->Track != Definition.Track || !Plan.Reachable.Contains(After))
                return Reject(Definition.Id.ToString() + TEXT(" has an unavailable after anchor ") + After.ToString());
            Predecessors.FindOrAdd(Definition.Id).Add(After);
        }
        for (FName Before : Definition.Before)
        {
            const auto* Anchor = Plan.Find(Before);
            if (!Anchor || Anchor->Track != Definition.Track || !Plan.Reachable.Contains(Before))
                return Reject(Definition.Id.ToString() + TEXT(" has an unavailable before anchor ") + Before.ToString());
            Predecessors.FindOrAdd(Before).Add(Definition.Id);
        }
        WriteDefinition(Structural, Definition);
    }
    for (const auto& Definition : Plan.Definitions)
        if (const auto* End = Endings.Find(Definition.Track); End && *End != Definition.Id && Plan.Reachable.Contains(Definition.Id))
            Predecessors.FindOrAdd(*End).Add(Definition.Id);
    TArray<FFactoryDefinition> Ordered;
    TSet<FName> Emitted;
    while (Ordered.Num() < Plan.Reachable.Num())
    {
        const auto* Next = Plan.Definitions.FindByPredicate([&](const auto& Definition)
        {
            if (!Plan.Reachable.Contains(Definition.Id) || Emitted.Contains(Definition.Id)) return false;
            if (const auto* Earlier = Predecessors.Find(Definition.Id))
                for (FName Anchor : *Earlier) if (!Emitted.Contains(Anchor)) return false;
            return Definition.Routes.IsEmpty() || Definition.Routes.ContainsByPredicate([&](const auto& Route)
            {
                return !Route.Requires.ContainsByPredicate([&](FName Need) { return !Emitted.Contains(Need); });
            });
        });
        if (!Next) return Reject(TEXT("The selected definitions have an ordering cycle."));
        Emitted.Add(Next->Id);
        Ordered.Add(*Next);
    }
    Plan.Definitions = MoveTemp(Ordered);
    FTCHARToUTF8 Bytes(*Structural);
    FSHAHash Digest;
    FSHA1::HashBuffer(Bytes.Get(), Bytes.Length(), Digest.Hash);
    Plan.Stamp.Structure = Digest.ToString();
    bValid = true;
    Error.Reset();
    return &Plan;
}

bool UFactoryWorldPlan::Apply(const FFactoryPlanStamp* Saved, FString& Error)
{
    if (!bValid || (Saved && Saved->IsBound() && !Saved->Matches(Plan.Stamp)))
    {
        Error = bValid ? TEXT("Save requires its original world plan or an explicit migration") : Failure;
        return false;
    }
    if (GetWorld() && GetWorld()->GetNetMode() == NM_Client)
    {
        FFactoryPlanStamp Server;
        if (!ReadServerStamp(GetWorld(), Server) || !Server.Matches(Plan.Stamp))
        {
            Error = TEXT("The server's effective Factory definitions do not match this startup profile.");
            return false;
        }
    }
    if (bApplied) return true;
    for (const auto& Definition : Plan.Definitions)
    {
        const auto* Handler = Handlers.Find(Definition.Handler);
        if (Plan.Reachable.Contains(Definition.Id) && Handler && Handler->Prepare && !Handler->Prepare(Definition, Error))
        {
            bValid = false;
            Failure = Error.IsEmpty() ? TEXT("World plan preparation failed") : Error;
            return false;
        }
    }
    for (int32 Index = 0; Index < Plan.Definitions.Num(); ++Index)
    {
        const auto& Definition = Plan.Definitions[Index];
        auto* Handler = Handlers.Find(Definition.Handler);
        if (!Plan.Reachable.Contains(Definition.Id) || !Handler || !Handler->Apply) continue;
        Applied.Add(Index);
        if (Handler->Apply(Definition, Error)) continue;
        Rollback();
        bValid = false;
        Failure = Error.IsEmpty() ? TEXT("World plan activation failed") : Error;
        return false;
    }
    bApplied = true;
    return true;
}

bool UFactoryWorldPlan::KnowsCampaign(FName Id) const
{
    if (Id.IsNone()) return true;
    int32 Matches = 0;
    for (const auto& Pair : Providers) Matches += Pair.Value.Campaign == Id ? 1 : 0;
    return Matches == 1;
}

TArray<FString> UFactoryWorldPlan::CampaignOptions() const
{
    TArray<FString> Options{TEXT("Vanilla")};
    for (const auto& Pair : Providers)
        if (!Pair.Value.Campaign.IsNone() && KnowsCampaign(Pair.Value.Campaign))
            Options.AddUnique(Pair.Value.Campaign.ToString());
    Options.Sort();
    return Options;
}

bool UFactoryWorldPlan::CheckSelection(FName Campaign, FString& Error) const
{
    auto* Draft = NewObject<UFactoryWorldPlan>(GetWorld());
    Draft->Providers = Providers;
    Draft->Handlers = Handlers;
    Draft->Failure = Failure;
    return Draft->Freeze(Campaign, Error) != nullptr;
}

FString UFactoryWorldPlan::DescribeProviders() const
{
    TArray<FString> Entries;
    for (const auto Id : Plan.Providers)
    {
        const auto& Provider = Providers.FindChecked(Id);
        TArray<FString> Requirements;
        for (const auto& Requirement : Provider.Pack.Requirements)
            Requirements.Add(FString::Printf(TEXT("%s %d–%d"), *Requirement.Id.ToString(), Requirement.MinVersion, Requirement.MaxVersion));
        Requirements.Sort();
        const FString Dependencies = Requirements.IsEmpty() ? FString() : TEXT(" · requires ") + FString::Join(Requirements, TEXT(", "));
        Entries.Add(FString::Printf(TEXT("%s · schema %d · revision %d%s"), *Id.ToString(), Provider.Pack.SchemaVersion,
            Provider.Pack.ContentRevision, *Dependencies));
    }
    return FString::Join(Entries, TEXT("\n"));
}

bool UFactoryWorldPlan::PublishCommitted(const FFactoryCommittedEvent& Event)
{
    if (!IsInGameThread() || !HasApplied() || Event.Id.IsNone() || !Event.Source.IsValid() ||
        !Event.Transaction.IsValid() || Event.SchemaVersion != ContractVersion) return false;
    OnCommitted.Broadcast(Event);
    return true;
}

void UFactoryWorldPlan::Rollback()
{
    for (int32 Index = Applied.Num() - 1; Index >= 0; --Index)
    {
        const auto& Definition = Plan.Definitions[Applied[Index]];
        Handlers.FindChecked(Definition.Handler).Undo(Definition);
    }
    Applied.Reset();
    bApplied = false;
}

void UFactoryWorldPlan::RejectAppliedWorld(const FString& Reason)
{
    Rollback();
    bValid = false;
    Failure = Reason;
}

void UFactoryWorldPlan::Deinitialize()
{
    OnCommitted.Clear();
    Rollback();
    Super::Deinitialize();
}
