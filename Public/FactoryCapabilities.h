#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "FactoryCapabilities.generated.h"

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryCapabilityRequirement
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MinVersion = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MaxVersion = 1;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryPack
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Plugin;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FString AssetRoot;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SchemaVersion = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 ContentRevision = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FFactoryCapabilityRequirement Contract;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FFactoryCapabilityRequirement> Requirements;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactorySeat
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FName Id;

    UPROPERTY(BlueprintReadOnly)
    FTransform WorldFrame = FTransform::Identity;

    UPROPERTY(BlueprintReadOnly)
    FBox LocalClearance = FBox(ForceInit);

    UPROPERTY(BlueprintReadOnly)
    TArray<FName> AcceptedTags;

    UPROPERTY(BlueprintReadOnly)
    TObjectPtr<AActor> Occupant;

    UPROPERTY(BlueprintReadOnly)
    bool bReserved = false;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryMountRequest
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName Seat;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AActor> EquipmentClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FBox RequiredClearance = FBox(ForceInit);

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FName> Tags;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<AActor> Requester;
};

UINTERFACE(BlueprintType)
class FACTORYPARTS_API UFactoryMountHost : public UInterface
{
    GENERATED_BODY()
};

class FACTORYPARTS_API IFactoryMountHost
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Factory Parts|Mounts")
    FGuid GetFactorySiteId() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Factory Parts|Mounts")
    TArray<FFactorySeat> QueryFactorySeats() const;

    // Holds belong to one site generation and expire on the authority.
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Factory Parts|Mounts")
    bool TryHoldFactorySeat(const FFactoryMountRequest& Request, FGuid& Hold, FText& Failure);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Factory Parts|Mounts")
    bool CommitFactorySeat(FGuid Hold, AActor* Equipment);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Factory Parts|Mounts")
    void CancelFactoryHold(FGuid Hold);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Factory Parts|Mounts")
    bool ReleaseFactorySeat(FName Seat, AActor* Equipment);
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryCommittedEvent
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FGuid Source;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FGuid Transaction;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 SchemaVersion = 1;
};

UINTERFACE(BlueprintType)
class FACTORYPARTS_API UFactoryEventListener : public UInterface
{
    GENERATED_BODY()
};

class FACTORYPARTS_API IFactoryEventListener
{
    GENERATED_BODY()

public:
    // Observe an authoritative success. A listener cannot veto the operation.
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Factory Parts|Events")
    void OnFactoryEventCommitted(const FFactoryCommittedEvent& Event);
};
