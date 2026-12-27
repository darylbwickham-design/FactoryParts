#include "FactoryItem.h"
#include "FactoryItemDefinition.h"
#include "FactoryItems.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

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
        if (!FPackageName::DoesPackageExist(Package)) return nullptr;
        return LoadObject<T>(nullptr, *(Package + TEXT(".") + Asset));
    }
}

TConstArrayView<FFactoryItemDefinition> FactoryItemDefinitions()
{
    return MakeArrayView(Definitions);
}

void UFactoryItem::InitializeItem(const FFactoryItemDefinition& D)
{
    mUseDisplayNameAndDescription = true;
    mDisplayName = FText::FromString(D.Title);
    mDescription = FText::FromString(D.Details);
    mForm = D.Form;
    mStackSize = D.Stack;
    mEnergyValue = D.Energy;
    mRadioactiveDecay = D.Radiation;
    mCanBeDiscarded = true;
    UpdateCachedStackSize();

    // Stock references remain in the game. An authorized private cook can
    // include the recovered pair under this plugin's own mount.
    UClass* Peer = LoadClass<UFGItemDescriptor>(nullptr, D.Peer);
    if (Peer)
    {
        mCategory = GetCategory(Peer);
        mSmallIcon = GetSmallIcon(Peer);
        mPersistentBigIcon = mSmallIcon;
        mConveyorMesh = GetItemMesh(Peer);
    }
    if (auto* Icon = LoadLocalArt<UTexture2D>(TEXT("I_"), D.Art))
    {
        mSmallIcon = mPersistentBigIcon = Icon;
    }
    if (auto* Mesh = LoadLocalArt<UStaticMesh>(TEXT("SM_"), D.Art))
    {
        mConveyorMesh = Mesh;
    }
    if (D.Form != EResourceForm::RF_SOLID)
    {
        mFluidColor = mGasColor = D.Form == EResourceForm::RF_GAS
            ? FColor(198,177,141) : FColor(218,175,65);
    }
}

bool UFactoryItem::HasPresentation() const
{
    return mSmallIcon && mPersistentBigIcon && (mForm != EResourceForm::RF_SOLID || mConveyorMesh);
}

#include "ItemConstructors.inl"
