#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ItemAmount.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FactoryItemLibrary.generated.h"

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryItemInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName Id;
    UPROPERTY(BlueprintReadOnly) FName Alias;
    UPROPERTY(BlueprintReadOnly) TSubclassOf<UFGItemDescriptor> Descriptor;
    UPROPERTY(BlueprintReadOnly) FText Title;
    UPROPERTY(BlueprintReadOnly) FText Description;
    UPROPERTY(BlueprintReadOnly) EResourceForm Form = EResourceForm::RF_INVALID;
    UPROPERTY(BlueprintReadOnly) int32 Revision = 0;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryItemEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSubclassOf<UFGItemDescriptor> Descriptor;
};

// Explicit, consumer-scoped data. No global registration or last-writer wins.
UCLASS(BlueprintType)
class FACTORYPARTS_API UFactoryItemExtension : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Plugin;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Schema = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 ApiMajor = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 MinApiMinor = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 ContentRevision = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FFactoryItemEntry> Items;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryItemQuantity
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Amount = 1;
};

UCLASS()
class FACTORYPARTS_API UFactoryItemLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    static constexpr int32 ApiMajor = 1;
    static constexpr int32 ApiMinor = 1;

    UFUNCTION(BlueprintPure, Category="Factory Parts|Items")
    static bool Supports(int32 Major, int32 MinMinor, int32 Schema);

    UFUNCTION(BlueprintCallable, Category="Factory Parts|Items", meta=(AutoCreateRefTerm="Extensions"))
    static bool FindItem(FName Id, FFactoryItemInfo& Item, FString& Error,
        const TArray<UFactoryItemExtension*>& Extensions);

    UFUNCTION(BlueprintCallable, Category="Factory Parts|Items", meta=(AutoCreateRefTerm="Extensions"))
    static bool SearchItems(const FString& Query, TArray<FFactoryItemInfo>& Items, FString& Error,
        const TArray<UFactoryItemExtension*>& Extensions);

    UFUNCTION(BlueprintCallable, Category="Factory Parts|Items", meta=(AutoCreateRefTerm="Extensions"))
    static bool ResolveAmounts(const TArray<FFactoryItemQuantity>& Requests, TArray<FItemAmount>& Amounts,
        FString& Error, const TArray<UFactoryItemExtension*>& Extensions);
};
