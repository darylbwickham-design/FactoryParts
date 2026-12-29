#pragma once

#include "FactoryCapabilities.h"
#include "Subsystems/WorldSubsystem.h"
#include "FactoryWorldPlan.generated.h"

UENUM(BlueprintType)
enum class EFactoryShipmentAction : uint8
{
    None,
    NativePhase,
    TrialPhase,
    Order
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryRoute
{
    GENERATED_BODY()

    // One alternative for producing or unlocking the enclosing definition.
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Requires;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryOrderItem
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<class UFGItemDescriptor> Item;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Amount = 0;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Handler;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 HandlerVersion = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StructuralRevision = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Requires;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FFactoryRoute> Routes;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bEntry = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRequired = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Layout;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> RequiredPorts;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> PhysicalPorts;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FBox Bounds = FBox(ForceInit);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Target;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Field;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Track;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Before;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> After;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bEndsTrack = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EFactoryShipmentAction Shipment = EFactoryShipmentAction::None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 NativePhase = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Order;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Movement;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<class UFGSchematic> Schematic;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<class UFGGamePhase> TrialPhaseClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TrialAfterNative = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float TrialPriorityOffset = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FFactoryOrderItem> ShipmentCost;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Title;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryProvider
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FFactoryPack Pack;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Campaign;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ExtendsCampaign;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName, int32> Capabilities;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FFactoryDefinition> Definitions;
};

USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryPlanStamp
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly) FName Campaign;
    UPROPERTY(SaveGame, BlueprintReadOnly) FString Structure;
    UPROPERTY(SaveGame, BlueprintReadOnly) int32 Schema = 2;

    bool IsBound() const { return !Structure.IsEmpty(); }
    bool Matches(const FFactoryPlanStamp& Other) const;
};

struct FACTORYPARTS_API FFactoryResolvedPlan
{
    FFactoryPlanStamp Stamp;
    TArray<FName> Providers;
    TArray<FFactoryDefinition> Definitions;
    TSet<FName> Reachable;
    const FFactoryDefinition* Find(FName Id) const;
    TArray<const FFactoryDefinition*> Track(FName Id) const;
};

struct FACTORYPARTS_API FFactoryHandler
{
    FName Id;
    FName Owner;
    int32 Version = 1;
    // Preparation must be read-only. Apply and Undo own only this definition's effects.
    TFunction<bool(const FFactoryDefinition&, FString&)> Prepare;
    TFunction<bool(const FFactoryDefinition&, FString&)> Apply;
    TFunction<void(const FFactoryDefinition&)> Undo;
};

// The subsystem is inactive until a participating world module collects a provider.
UCLASS()
class FACTORYPARTS_API UFactoryWorldPlan : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    static constexpr int32 ContractVersion = 1;
    static constexpr int32 MaxCampaignLength = 96;
    static bool IsCampaignNameValid(const FString& Name);
    static FName StartupSelection();
    static void RegisterNetworkPreflight();
    static bool ReadServerStamp(const UWorld* World, FFactoryPlanStamp& Stamp);
    static FFactoryProvider NativeProvider(FName Plugin, FName Capability);

    UFUNCTION(BlueprintCallable, Category = "Factory Parts|Plan")
    bool RegisterProvider(const FFactoryProvider& Provider, FString& Error);

    bool RegisterHandler(FFactoryHandler Handler, FString& Error);
    const FFactoryResolvedPlan* Freeze(FName Campaign, FString& Error);
    bool Apply(const FFactoryPlanStamp* Saved, FString& Error);
    const FFactoryResolvedPlan* GetPlan() const { return bValid ? &Plan : nullptr; }
    bool HasApplied() const { return bValid && bApplied; }
    void RejectAppliedWorld(const FString& Reason);
    bool KnowsCampaign(FName Id) const;
    TArray<FString> CampaignOptions() const;
    bool CheckSelection(FName Campaign, FString& Error) const;
    FString DescribeProviders() const;
    DECLARE_MULTICAST_DELEGATE_OneParam(FCommitted, const FFactoryCommittedEvent&);
    FCommitted OnCommitted;
    bool PublishCommitted(const FFactoryCommittedEvent& Event);
    void Deinitialize() override;

private:
    TMap<FName, FFactoryProvider> Providers;
    TMap<FName, FFactoryHandler> Handlers;
    TArray<int32> Applied;
    FFactoryResolvedPlan Plan;
    FString Failure;
    bool bFrozen = false;
    bool bValid = false;
    bool bApplied = false;
    void Rollback();
};
