#pragma once
#include "Module/GameWorldModule.h"
#include "IndustryCatalogue.h"
#include "Unlocks/FGUnlockRecipe.h"
#include "FactoryExampleIndustry.generated.h"

UCLASS()
class UFactoryExampleIndustry : public UGameWorldModule
{
    GENERATED_BODY()

public:
    UFactoryExampleIndustry() { bRootModule=true; }
    void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
    UFUNCTION(BlueprintCallable,Category="Factory Mods|Development")
    static FString VerifyIndustryTransactions();
};

UCLASS()
class UExamplePressRecipe : public UIndustryProductionRecipe
{
    GENERATED_BODY()
};

UCLASS()
class UExampleConstructorRecipe : public UIndustryProductionRecipe { GENERATED_BODY() };
UCLASS()
class UExampleMultipleProducers : public UIndustryProductionRecipe { GENERATED_BODY() };
UCLASS()
class UExampleLockedRecipe : public UIndustryProductionRecipe { GENERATED_BODY() };
UCLASS()
class UExampleFluidRecipe : public UIndustryProductionRecipe { GENERATED_BODY() };
UCLASS()
class UExampleLockedGrant : public UFGUnlockRecipe
{
    GENERATED_BODY()
public:
    void Assign(TSubclassOf<UFGRecipe> Recipe) { mRecipes = {Recipe}; }
};

UCLASS()
class UExampleLockedMilestone : public UFGSchematic
{
    GENERATED_BODY()
public:
    void Bind(TSubclassOf<UFGRecipe> Recipe, TSubclassOf<UFGItemDescriptor> Cost)
    {
        auto* Grant = NewObject<UExampleLockedGrant>(this);
        Grant->Assign(Recipe);
        mType = ESchematicType::EST_Milestone;
        mTechTier = 4;
        mCost = {{Cost, 5}};
        mUnlocks = {Grant};
    }
};
