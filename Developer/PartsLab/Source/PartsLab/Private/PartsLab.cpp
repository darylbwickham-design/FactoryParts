#include "PartsLab.h"
#include "FactoryItems.h"
#include "FactoryItemLibrary.h"
#include "FactorySettings.h"
#include "FactoryWorldPlan.h"
#include "Modules/ModuleManager.h"
#include "Registry/ModContentRegistry.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Subsystems/SubsystemCollection.h"
#include "Misc/FileHelper.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, PartsLab)

UPartsLabTestPin::UPartsLabTestPin()
{
    mUseDisplayNameAndDescription = true;
    mDisplayName = INVTEXT("Lab Pin");
    mDescription = INVTEXT("Consumer extension test fixture.");
    mStackSize = EStackSize::SS_BIG;
    mForm = EResourceForm::RF_SOLID;
    UpdateCachedStackSize();
    mSmallIcon = mPersistentBigIcon = UFGItemDescriptor::GetSmallIcon(UFPMaterial_Iron::StaticClass());
    mConveyorMesh = UFGItemDescriptor::GetItemMesh(UFPMaterial_Iron::StaticClass());
}

namespace
{
    const TCHAR* RodPath = TEXT("/Game/FactoryGame/Resource/Parts/IronRod/Desc_IronRod.Desc_IronRod_C");
    const TCHAR* ConstructorPath = TEXT("/Game/FactoryGame/Buildable/Factory/ConstructorMk1/Build_ConstructorMk1.Build_ConstructorMk1_C");

    bool CheckExtension()
    {
        using Api = UFactoryItemLibrary;
        auto* Pin = UPartsLabTestPin::StaticClass();
        auto* Extension = NewObject<UFactoryItemExtension>(Pin, NAME_None, RF_Transient);
        Extension->Plugin = TEXT("PartsLab");
        Extension->ContentRevision = 2;
        FFactoryItemEntry Entry;
        Entry.Id = TEXT("PartsLab.Material.Pin");
        Entry.Descriptor = Pin;
        Extension->Items.Add(Entry);
        FFactoryItemInfo Found;
        FString Error;
        if (!Api::FindItem(Entry.Id, Found, Error, {Extension, Extension}) ||
            Found.Descriptor != Pin || Found.Revision != 2 ||
            Api::FindItem(Entry.Id, Found, Error, {}) || Found.Descriptor) return false;
        FFactoryItemQuantity Quantity;
        Quantity.Id = Entry.Id;
        Quantity.Amount = 3;
        TArray<FItemAmount> Bill;
        if (!Api::ResolveAmounts({Quantity}, Bill, Error, {Extension}) || Bill.Num() != 1 ||
            Bill[0].Amount != 3 || Bill[0].ItemClass != Pin) return false;
        const auto Rejected = [&]()
        {
            return !Api::ResolveAmounts({Quantity}, Bill, Error, {Extension}) && Bill.IsEmpty() && !Error.IsEmpty();
        };
        Extension->Items.Add(Entry);
        if (!Rejected()) return false;
        Extension->Items.Last().Id = TEXT("PartsLab.Material.SecondPin");
        if (!Rejected()) return false;
        Extension->Items.Pop();
        Extension->Items[0].Descriptor = UFPMaterial_Gear::StaticClass();
        if (!Rejected()) return false;
        Extension->Items[0] = Entry;
        Extension->Plugin = TEXT("AnotherPlugin");
        if (!Rejected()) return false;
        Extension->Plugin = TEXT("PartsLab");
        Extension->Schema = 2;
        return Rejected();
    }

    bool CheckProfiles()
    {
        TArray<FString> Pages;
        TMap<FString, FString> Input, Decoded;
        FString Error;
        const auto RoundTrip = [&](int32 Count)
        {
            if (!UFactorySettings::EncodePages(Input, Pages, Error) || Pages.Num() != Count) return false;
            TMap<FString, FString> Merged;
            for (const auto& Page : Pages)
            {
                if (!UFactorySettings::Decode(Page, Decoded, Error)) return false;
                for (const auto& Pair : Decoded)
                {
                    if (Merged.Contains(Pair.Key)) return false;
                    Merged.Add(Pair.Key, Pair.Value);
                }
            }
            return Merged.OrderIndependentCompareEqual(Input);
        };
        if (!RoundTrip(1)) return false;
        for (int32 I = 0; I < 128; ++I) Input.Add(FString::FromInt(I), TEXT("ok"));
        if (!RoundTrip(1)) return false;
        Input.Add(TEXT("Extra"), TEXT("ok"));
        if (!RoundTrip(2)) return false;
        Input.Reset();
        Input.Add(TEXT("A"), FString::ChrN(12000, 'a'));
        Input.Add(TEXT("B"), FString::ChrN(12000, 'b'));
        if (!RoundTrip(2)) return false;
        Input.Add(TEXT("C"), FString::ChrN(16000, '"'));
        if (UFactorySettings::EncodePages(Input, Pages, Error) || !Pages.IsEmpty() || Error.IsEmpty()) return false;
        return !UFactorySettings::Decode(TEXT("{\"version\":1,\"settings\":[{\"id\":\"A\",\"value\":true}]}"), Decoded, Error)
            && !UFactorySettings::Decode(TEXT("{\"version\":1,\"settings\":[{\"id\":2,\"value\":\"A\"}]}"), Decoded, Error);
    }

    bool CheckSelectionNames(UWorld* World)
    {
        const FString Longest = FString::ChrN(96, 'a');
        UFactoryWorldPlan* Plan = NewObject<UFactoryWorldPlan>(World);
        auto Offer = UFactoryWorldPlan::NativeProvider(TEXT("PartsLab"), TEXT("PartsLab.Test"));
        FString Error;
        for (const FString& Name : {Longest + TEXT("a"), FString::ChrN(128, 'a'), FString::ChrN(129, 'a'), FString(TEXT("Bad|Id"))})
        {
            Offer.Campaign = FName(*Name);
            if (UFactoryWorldPlan::IsCampaignNameValid(Name) || Plan->RegisterProvider(Offer, Error)) return false;
        }
        Offer.Campaign = FName(*Longest);
        return UFactoryWorldPlan::IsCampaignNameValid(Longest) && Plan->RegisterProvider(Offer, Error) &&
            Plan->Freeze(Offer.Campaign, Error) != nullptr;
    }
}

UPartsLabBillet::UPartsLabBillet()
{
    mIngredients.Emplace(LoadClass<UFGItemDescriptor>(nullptr, RodPath), 3);
    mProduct.Emplace(UFPMaterial_Iron::StaticClass(), 1);
    mManufactoringDuration = 4.f;
    mProducedIn.Emplace(FSoftObjectPath(ConstructorPath));
}

UPartsLabGear::UPartsLabGear()
{
    mIngredients.Emplace(UFPMaterial_Iron::StaticClass(), 2);
    mProduct.Emplace(UFPMaterial_Gear::StaticClass(), 1);
    mManufactoringDuration = 8.f;
    mProducedIn.Emplace(FSoftObjectPath(ConstructorPath));
}

UPartsLabUnlock::UPartsLabUnlock()
{
    mRecipes.Add(UPartsLabBillet::StaticClass());
    mRecipes.Add(UPartsLabGear::StaticClass());
}

UPartsLabMilestone::UPartsLabMilestone()
{
    mType = ESchematicType::EST_Milestone;
    mTechTier = 1;
    mDisplayName = INVTEXT("Parts Lab");
    mCost.Emplace(LoadClass<UFGItemDescriptor>(nullptr, RodPath), 1);
    mUnlocks.Add(CreateDefaultSubobject<UPartsLabUnlock>(TEXT("LabRecipes")));
}

UPartsLabWorld::UPartsLabWorld()
{
    bRootModule = true;
    if (GetDefault<UPartsLabBillet>()->GetIngredients()[0].ItemClass &&
        UFactoryItemLibrary::Supports(1, 1, 1))
    {
        mSchematics.Add(UPartsLabMilestone::StaticClass());
    }
}

int32 UPartsLabCommandlet::Main(const FString& Params)
{
    using Api = UFactoryItemLibrary;
    FString Error;
    TArray<FFactoryItemInfo> Items;
    if (!Api::SearchItems(TEXT(""), Items, Error, {}) || Items.Num() != 532) return 1;
    TSet<UClass*> Classes;
    int32 Aliases = 0, MissingArt = 0;
    for (const auto& Row : Items)
    {
        UClass* Class = Row.Descriptor.Get();
        FFactoryItemInfo Found;
        if (!Class || Classes.Contains(Class) || Class->HasAnyClassFlags(CLASS_Abstract) ||
            !Class->IsChildOf(UFactoryItem::StaticClass()) ||
            UFGItemDescriptor::GetForm(Class) != Row.Form ||
            !UFGItemDescriptor::GetItemName(Class).EqualTo(Row.Title) ||
            !Api::FindItem(Row.Id, Found, Error, {}) || Found.Descriptor != Class) return 2;
        Classes.Add(Class);
        if (UFGItemDescriptor::GetStackSize(Class) <= 0) return 17;
        auto* Icon = UFGItemDescriptor::GetSmallIcon(Class);
        auto* Mesh = UFGItemDescriptor::GetItemMesh(Class);
        if (!Class->GetDefaultObject<UFactoryItem>()->HasPresentation() ||
            !Icon || !Mesh || !Icon->GetPathName().StartsWith(TEXT("/FactoryParts/Works/I_P_V3_")) ||
            !Mesh->GetPathName().StartsWith(TEXT("/FactoryParts/Works/SM_P_V3_")))
        {
            ++MissingArt;
            UE_LOG(LogTemp, Warning, TEXT("Missing presentation %s"), *Row.Id.ToString());
        }
        if (Row.Alias.IsNone()) continue;
        ++Aliases;
        if (!Api::FindItem(Row.Alias, Found, Error, {}) || Found.Descriptor != Class) return 3;
    }
    if (Aliases != 492 || MissingArt) return 4;
    const auto* Root = GetDefault<UPartsLabWorld>();
    if (!Root->bRootModule || Root->mSchematics.Num()!=1 || !LoadClass<UObject>(nullptr, ConstructorPath)) return 5;
    const auto Unlocks = UFGSchematic::GetUnlocks(Root->mSchematics[0]);
    if (Unlocks.Num()!=1 || !Cast<UPartsLabUnlock>(Unlocks[0])) return 6;
    const auto Recipes = CastChecked<UPartsLabUnlock>(Unlocks[0])->GetRecipesToUnlock();
    if (Recipes.Num()!=2 || Recipes[1]!=UPartsLabGear::StaticClass()) return 7;
    auto CheckSide = [&](FName Id, int32 Count, const TArray<FItemAmount>& Native)
    {
        FFactoryItemQuantity Q;
        Q.Id = Id;
        Q.Amount = Count;
        TArray<FItemAmount> Result;
        return Api::ResolveAmounts({Q}, Result, Error, {}) && Result.Num()==1 && Native.Num()==1 &&
            Result[0].ItemClass == Native[0].ItemClass && Native[0].Amount == Count && Result[0].Amount == Count;
    };
    if (!CheckSide(TEXT("FactoryParts.Material.Iron"), 2, UFGRecipe::GetIngredients(this, Recipes[1])) ||
        !CheckSide(TEXT("FactoryParts.Material.Gear"), 1, UFGRecipe::GetProducts(Recipes[1])) ||
        !CheckSide(TEXT("FactoryParts.Material.Iron"), 1, UFGRecipe::GetProducts(Recipes[0]))) return 8;
    FFactoryItemQuantity A, B;
    A.Id = TEXT("FactoryParts.Material.Iron");
    B.Id = TEXT("FactoryIndustry.Material.Iron");
    TArray<FItemAmount> Out;
    if (Api::ResolveAmounts({A,B}, Out, Error, {}) || Out.Num() || Error.IsEmpty()) return 9;
    B.Id = TEXT("Unknown.Item");
    if (Api::ResolveAmounts({A,B}, Out, Error, {}) || Out.Num() || Error.IsEmpty()) return 10;
    A.Amount = 0;
    if (Api::ResolveAmounts({A}, Out, Error, {}) || Api::Supports(1,2,1) || Api::Supports(2,1,1)) return 11;
    if (!Api::SearchItems(TEXT("iron billet"), Items, Error, {}) || !Items.Num()) return 12;
    if (Api::SearchItems(TEXT(""), Items, Error, {nullptr}) || Items.Num()) return 13;
    const auto Producers = UFGRecipe::GetProducedIn(Recipes[1]);
    if (Producers.Num()!=1 || Producers[0]->GetPathName()!=ConstructorPath ||
        UFGRecipe::GetManufacturingDuration(Recipes[1]) != 8.f) return 14;
    // Commandlet worlds skip SML discovery. Exercise its actual registration
    // callbacks on an isolated registry without starting a game or unlocking anything.
    UWorld* World = NewObject<UWorld>(GetTransientPackage());
    if (!CheckExtension()) return 21;
    if (!CheckProfiles()) return 22;
    if (!CheckSelectionNames(World)) return 23;
    UE_LOG(LogTemp, Display, TEXT("PartsLab extension, settings pages and campaign ID checks passed"));
    FSubsystemCollection<UWorldSubsystem> Collection;
    auto* Registry = NewObject<UModContentRegistry>(World);
    Registry->Initialize(Collection);
    if (Registry->GetRegisteredRecipes().Num() || Registry->GetLoadedItemDescriptors().Num()) return 15;
    Registry->RegisterSchematic(TEXT("PartsLab"), Root->mSchematics[0]);
    TSet<UObject*> Registered;
    for (const auto& Entry : Registry->GetLoadedItemDescriptors()) Registered.Add(Entry.RegisteredObject.Get());
    const bool Complete = Registry->GetRegisteredSchematics().Num()==1 && Registry->GetRegisteredRecipes().Num()==2 &&
        Registered.Num()==3 && Registered.Contains(UFPMaterial_Iron::StaticClass()) &&
        Registered.Contains(UFPMaterial_Gear::StaticClass());
    Registry->Deinitialize();
    if (!Complete) return 16;
#if WITH_EDITOR
    FString Json;
    auto* Table = NewObject<UDataTable>();
    Table->RowStruct = FPartsLabFormula::StaticStruct();
    if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectDir() / TEXT("Mods/PartsLab/Formula.json"))) ||
        Table->CreateTableFromJSONString(Json).Num()) return 19;
    const auto* Formula = Table->FindRow<FPartsLabFormula>(TEXT("Gear"), TEXT("PartsLab"));
    TArray<FItemAmount> Inputs, Outputs;
    if (!Formula || !Api::ResolveAmounts(Formula->Ingredients, Inputs, Error, {}) ||
        !Api::ResolveAmounts(Formula->Products, Outputs, Error, {}) ||
        !CheckSide(TEXT("FactoryParts.Material.Iron"), 2, Inputs) ||
        !CheckSide(TEXT("FactoryParts.Material.Gear"), 1, Outputs) ||
        Formula->Seconds != UFGRecipe::GetManufacturingDuration(Recipes[1])) return 20;
#endif
    const FString Report = FString::Printf(TEXT("PASS items=%d aliases=%d schematics=1 recipes=2 registeredItems=%d"),
        Classes.Num(), Aliases, Registered.Num());
    if (!FFileHelper::SaveStringToFile(Report, *(FPaths::ProjectSavedDir() / TEXT("PartsLab.txt")))) return 18;
    UE_LOG(LogTemp, Display, TEXT("PartsLab SML registry PASS: one schematic, two recipes, three item classes"));
    UE_LOG(LogTemp, Display, TEXT("PartsLab PASS: %d descriptors, %d aliases, presentation, schematic, two recipes and rejection cases"), Classes.Num(), Aliases);
    return 0;
}
