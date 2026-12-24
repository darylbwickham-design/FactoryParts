#include "FactoryExampleDiscovery.h"
#include "AnomalyDiscovery.h"
#include "FactoryWorldPlan.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"

namespace
{
FAnomalyDefinition SampleDiscovery()
{
    FAnomalyDefinition Example;
    Example.Id=TEXT("FactoryExampleDiscovery.Discovery.Somersloop");
    Example.Pickup=LoadClass<AFGItemPickup>(nullptr,TEXT("/Game/FactoryGame/Prototype/WAT/BP_WAT1.BP_WAT1_C"));
    Example.Reward=LoadClass<UFGItemDescriptor>(nullptr,TEXT("/Game/FactoryGame/Resource/Parts/Wire/Desc_Wire.Desc_Wire_C"));
    Example.RewardCount=4;
    return Example;
}
}

void UFactoryExampleDiscovery::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    Super::DispatchLifecycleEvent(Phase);
    const auto* Plan=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
    if (Phase!=ELifecyclePhase::POST_INITIALIZATION||!Plan||!Plan->HasApplied()||
        !FParse::Param(FCommandLine::Get(),TEXT("OutpostExample"))) return;
    auto* Anomalies=AAnomalyDiscoveryState::Get(GetWorld());
    if (!Anomalies||!Anomalies->HasAuthority()) return;
    Anomalies->RegisterDiscovery(SampleDiscovery());
}

FString UFactoryExampleDiscovery::VerifyDiscoveryRegistration()
{
    auto* World=UWorld::CreateWorld(EWorldType::EditorPreview,false,FName(TEXT("FactoryDiscoveryAudit")));
    if(!World)return TEXT("Unable to create transient discovery fixture");
    auto* State=World->SpawnActor<AAnomalyDiscoveryState>();
    auto Sample=SampleDiscovery();
    bool Valid=State&&State->RegisterDiscovery(Sample)&&State->SetDiscoveryRewards(true)&&
        State->SetAppearance(true)&&State->SetAppearance(false);
    Sample.Id=TEXT("FactoryExampleDiscovery.Conflict");
    Valid=Valid&&!State->RegisterDiscovery(Sample);
    World->DestroyWorld(false);
    return Valid?TEXT("Discovery registration, conflict checks and appearance switching passed"):
        TEXT("Discovery definition, conflict or appearance check failed");
}
IMPLEMENT_MODULE(FDefaultModuleImpl,FactoryExampleDiscovery)
