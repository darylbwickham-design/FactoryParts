#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "FGRecipe.h"
#include "FGSchematic.h"
#include "Unlocks/FGUnlockRecipe.h"
#include "Module/GameWorldModule.h"
#include "Engine/DataTable.h"
#include "FactoryItemLibrary.h"
#include "Resources/FGItemDescriptor.h"
#include "PartsLab.generated.h"

// A consumer-owned extension fixture. No schematic or recipe grants this item.
UCLASS()
class UPartsLabTestPin : public UFGItemDescriptor
{
    GENERATED_BODY()
public:
    UPartsLabTestPin();
};

// A consumer-owned input format. Parts only resolves each side of the bill.
USTRUCT(BlueprintType)
struct FPartsLabFormula : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FFactoryItemQuantity> Ingredients;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FFactoryItemQuantity> Products;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Seconds = 0;
};

UCLASS()
class UPartsLabBillet : public UFGRecipe
{
    GENERATED_BODY()
public:
    UPartsLabBillet();
};

UCLASS()
class UPartsLabGear : public UFGRecipe
{
    GENERATED_BODY()
public:
    UPartsLabGear();
};

UCLASS()
class UPartsLabUnlock : public UFGUnlockRecipe
{
    GENERATED_BODY()
public:
    UPartsLabUnlock();
};

UCLASS()
class UPartsLabMilestone : public UFGSchematic
{
    GENERATED_BODY()
public:
    UPartsLabMilestone();
};

UCLASS()
class UPartsLabWorld : public UGameWorldModule
{
    GENERATED_BODY()
public:
    UPartsLabWorld();
};

UCLASS()
class UPartsLabCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    virtual int32 Main(const FString& Params) override;
};
