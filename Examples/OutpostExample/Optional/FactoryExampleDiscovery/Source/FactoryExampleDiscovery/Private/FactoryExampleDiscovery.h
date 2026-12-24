#pragma once
#include "Module/GameWorldModule.h"
#include "FactoryExampleDiscovery.generated.h"

UCLASS()
class UFactoryExampleDiscovery : public UGameWorldModule
{
    GENERATED_BODY()

public:
    UFactoryExampleDiscovery() { bRootModule=true; }
    void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
    UFUNCTION(BlueprintCallable, Category="Factory Mods|Development")
    static FString VerifyDiscoveryRegistration();
};
