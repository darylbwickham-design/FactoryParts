#include "PartsLab.h"
#include "FactoryItems.h"
#include "FactoryItemLibrary.h"
#include "Modules/ModuleManager.h"
#include "Registry/ModContentRegistry.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Subsystems/SubsystemCollection.h"
#include "Misc/FileHelper.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, PartsLab)

namespace
{
    const TCHAR* RodPath = TEXT("/Game/FactoryGame/Resource/Parts/IronRod/Desc_IronRod.Desc_IronRod_C");
    const TCHAR* ConstructorPath = TEXT("/Game/FactoryGame/Buildable/Factory/ConstructorMk1/Build_ConstructorMk1.Build_ConstructorMk1_C");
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
