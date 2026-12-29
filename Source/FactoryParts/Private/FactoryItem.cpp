#include "FactoryItem.h"
#include "FactoryItemDefinition.h"
#include "FactoryItems.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace
{
    const FFactoryItemDefinition Definitions[] = {
#include "ItemDefinitions.inl"
    };

    template<typename T>
    T* LoadLocalArt(const TCHAR* Prefix, const TCHAR* Key)
    {
        const FString Asset = FString(Prefix) + Key;
        const FString Package = TEXT("/FactoryParts/Works/") + Asset;
        return LoadObject<T>(nullptr, *(Package + TEXT(".") + Asset));
    }

    UClass* StockPeer(const TCHAR* Path)
    {
        // Many defaults share a peer. Cache only successful, live class lookups.
        // Never retain stock packages or world state on behalf of this cache.
        if (!IsInGameThread()) return LoadClass<UFGItemDescriptor>(nullptr, Path);
        static TMap<FString, TWeakObjectPtr<UClass>> Peers;
        const FString Key(Path);
        if (const auto* Entry = Peers.Find(Key))
            if (UClass* Cached = Entry->Get(); Cached && !Cached->HasAnyClassFlags(CLASS_NewerVersionExists))
                return Cached;
        UClass* Loaded = LoadClass<UFGItemDescriptor>(nullptr, Path);
        if (Loaded) Peers.Add(Key, TWeakObjectPtr<UClass>(Loaded));
        return Loaded;
    }

    FColor ProcessColor(const FString& Key, EResourceForm Form)
    {
        if (Key.Contains(TEXT("SmelterGas"))) return FColor(192,199,78);
        if (Key.Contains(TEXT("Coolant"))) return FColor(38,215,184);
        if (Key.Contains(TEXT("iron"))) return FColor(246,80,15);
        if (Key.StartsWith(TEXT("P_V3_DP")))
        {
            if (Key.Contains(TEXT("Water")))
            {
                if (Key.Contains(TEXT("Waste"))) return FColor(106,126,92);
                if (Key.Contains(TEXT("Warm"))) return FColor(83,186,179);
                return FColor(60,145,220);
            }
            if (Key.Contains(TEXT("Sludge")) || Key.Contains(TEXT("BlackLiquor"))) return FColor(84,66,54);
            if (Key.Contains(TEXT("Glass"))) return FColor(255,121,34);
            if (Key.Contains(TEXT("Oil"))) return Key.Contains(TEXT("Vegetable")) ? FColor(222,198,61) : FColor(111,77,41);
            if (Key.Contains(TEXT("Brine"))) return FColor(80,169,161);
            if (Key.Contains(TEXT("Oxygen"))) return FColor(96,173,235);
            if (Key.Contains(TEXT("Nitrogen"))) return FColor(139,115,199);
            if (Key.Contains(TEXT("Chlorine"))) return FColor(181,210,52);
            if (Key.Contains(TEXT("Steam")) || Key.Contains(TEXT("Air"))) return FColor(202,218,233);
        }
        return Form == EResourceForm::RF_GAS ? FColor(198,177,141) : FColor(218,175,65);
    }
}

TConstArrayView<FFactoryItemDefinition> FactoryItemDefinitions()
{
    return MakeArrayView(Definitions);
}

void UFactoryItem::InitializeItem(const FFactoryItemDefinition& D)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(FactoryParts_InitializeItem);
    mUseDisplayNameAndDescription = true;
    mDisplayName = FText::FromString(D.Title);
    mDescription = FText::FromString(D.Details);
    mForm = D.Form;
    mStackSize = D.Stack;
    mEnergyValue = D.Energy;
    mRadioactiveDecay = D.Radiation;
    mCanBeDiscarded = true;
    UpdateCachedStackSize();

    // Share the stock category and product fluid properties only. Distinct
    // inventory identities must keep their own icons and conveyor meshes.
    UClass* Peer = StockPeer(D.Peer);
    if (Peer)
    {
        mCategory = GetCategory(Peer);
        if (D.Form != EResourceForm::RF_SOLID)
        {
            const auto* Stock = Peer->GetDefaultObject<UFGItemDescriptor>();
            if (FString(D.Art).StartsWith(TEXT("P_V3_OT_")))
            {
                mFluidColor = Stock->FluidColor();
                mGasColor = Stock->GasColor();
                mGasType = Stock->GasType();
            }
            else mFluidColor = mGasColor = ProcessColor(D.Art, D.Form);
        }
    }
    // Native static getters can read these fields directly before a library lookup.
    // Defer neither field past construction for direct-class recipe consumers.
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(FactoryParts_LoadPresentation);
        mSmallIcon = mPersistentBigIcon = LoadLocalArt<UTexture2D>(TEXT("I_"), D.Art);
        mConveyorMesh = LoadLocalArt<UStaticMesh>(TEXT("SM_"), D.Art);
    }
}

bool UFactoryItem::HasPresentation() const
{
    return mSmallIcon && mPersistentBigIcon && mConveyorMesh;
}

#include "ItemConstructors.inl"
