#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameFramework/Actor.h"
#include "FGSaveInterface.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Module/GameWorldModule.h"
#include "ExampleProvider.generated.h"

UCLASS()
class AExampleMount : public AActor, public IFGSaveInterface
{
 GENERATED_BODY()
public:
 AExampleMount();
 virtual bool ShouldSave_Implementation() const override { return true; }
 virtual bool NeedTransform_Implementation() override { return true; }
};

UCLASS()
class UExampleProvider : public UWorldSubsystem
{
 GENERATED_BODY()
public:
 virtual void OnWorldBeginPlay(UWorld& World) override;
 virtual void Deinitialize() override;
private:
 FTimerHandle Registration;
 UPROPERTY(Transient) TObjectPtr<class UFactoryPartCatalogue> Examples;
 void RegisterOrder();
 UFUNCTION() void Delivered(FName OrderId,FGuid SiteId);
};

UCLASS()
class UExampleWorldModule : public UGameWorldModule
{
 GENERATED_BODY()
public:
 UExampleWorldModule() {bRootModule=true;}
 void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
};

UCLASS()
class UFactoryExampleAudit : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Factory Mods|Development")
 static FString VerifyResolver();
 UFUNCTION(BlueprintCallable,Category="Factory Mods|Development")
 static FString VerifySettingsAndBindings();
 UFUNCTION(BlueprintCallable, Category="Factory|Development")
 static FString VerifyOutpostSettings();
};
