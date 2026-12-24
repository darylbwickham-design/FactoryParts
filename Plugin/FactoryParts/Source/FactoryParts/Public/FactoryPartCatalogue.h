#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FactoryPartCatalogue.generated.h"

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryPartSocket
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Id;

    // Local centimetres, +X forward. The rotation carries the mating frame.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FTransform Frame = FTransform::Identity;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryPart
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Variant;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TSoftObjectPtr<UObject> Asset;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FBox LocalBounds = FBox(ForceInit);

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector Pivot = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FFactoryPartSocket> Sockets;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FName> MaterialSlots;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FLinearColor> Swatches;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 LodCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName CollisionProfile;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FName> RequiredParts;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FString SourceSHA256;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Redistribution;
};

UCLASS(BlueprintType)
class FACTORYPARTS_API UFactoryPartCatalogue : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Provider;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SchemaVersion = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 ContentRevision = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FFactoryPart> Parts;

    // The caller supplies explicitly loaded catalogues. No discovery or synchronous asset load.
    UFUNCTION(BlueprintCallable, Category = "Factory Parts")
    static bool FindPart(const TArray<UFactoryPartCatalogue*>& Catalogues, FName Id, FName Variant,
                         FFactoryPart& Part, FText& Failure);
};
