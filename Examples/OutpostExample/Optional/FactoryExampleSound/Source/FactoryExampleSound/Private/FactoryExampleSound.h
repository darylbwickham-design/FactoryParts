#pragma once
#include "Module/GameWorldModule.h"
#include "FactoryExampleSound.generated.h"

UCLASS()
class UFactoryExampleSound : public UGameWorldModule
{
    GENERATED_BODY()

public:
    UFactoryExampleSound() { bRootModule=true; }
    void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
    UFUNCTION(BlueprintCallable, Category="Factory Mods|Development")
    static FString VerifyCueRegistration();
};
