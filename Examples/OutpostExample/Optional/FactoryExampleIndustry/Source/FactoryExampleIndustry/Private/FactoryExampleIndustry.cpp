#include "FactoryExampleIndustry.h"
#include "FactoryWorldPlan.h"
#include "Engine/World.h"
#include "FGRecipeManager.h"
#include "IndustryDriveService.h"
#include "IndustryMachinery.h"
#include "IndustryRecipeDefinitions.h"
#include "IndustryProducerCompatibility.h"
#include "IndustryWorkshop.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "Registry/ModContentRegistry.h"

namespace
{
FString VerifyExternalProducers(UWorld* World)
{
    auto* Constructor=LoadClass<AFGBuildableManufacturer>(nullptr,
        TEXT("/Game/FactoryGame/Buildable/Factory/ConstructorMk1/Build_ConstructorMk1.Build_ConstructorMk1_C"));
    auto* Plate=LoadClass<UFGItemDescriptor>(nullptr,
        TEXT("/Game/FactoryGame/Resource/Parts/IronPlate/Desc_IronPlate.Desc_IronPlate_C"));
    auto* Water=LoadClass<UFGItemDescriptor>(nullptr,
        TEXT("/Game/FactoryGame/Resource/RawResources/Water/Desc_Water.Desc_Water_C"));
    auto* Registry=NewObject<UModContentRegistry>(World);
    auto* Manager=World->SpawnActor<AFGRecipeManager>();
    if(!Constructor||!Plate||!Water||!Manager)return TEXT("Missing native classes for the external producer fixture");
    auto* Only=GetMutableDefault<UExampleConstructorRecipe>();
    auto* Multi=GetMutableDefault<UExampleMultipleProducers>();
    auto* Locked=GetMutableDefault<UExampleLockedRecipe>();
    auto* Fluid=GetMutableDefault<UExampleFluidRecipe>();
    const TArray<UIndustryProductionRecipe*> Recipes{Only,Multi,Locked,Fluid};
    for(auto* Recipe:Recipes){
        TArray<TSubclassOf<UObject>> Producers{Constructor};
        if(Recipe==Multi)Producers.Add(AIndustryCrucible::StaticClass());
        const FString Id=TEXT("FactoryExampleIndustry.Audit.")+Recipe->GetClass()->GetName();
        if(!Recipe->Define(FName(*Id),
            FText::FromString(TEXT("External producer fixture")),{{Recipe==Fluid?Water:Plate,1}},{{Plate,1}},5.f,Producers))
            return TEXT("Unable to define the external recipe fixture");
        Registry->RegisterRecipe(TEXT("FixtureRegistrar"),Recipe->GetClass());
    }
    auto* Gate=GetMutableDefault<UExampleLockedMilestone>();
    Gate->Bind(Locked->GetClass(),Plate);
    Registry->RegisterSchematic(TEXT("FixtureRegistrar"),Gate->GetClass());
    const auto Available=Manager->GetAllAvailableRecipes();
    const auto Unlocks=UFGSchematic::GetUnlocks(Gate->GetClass());
    auto* Compatibility=NewObject<UIndustryProducerCompatibility>(World);
    FIndustryProducerRule Rule;
    Rule.Retired=Constructor;
    Rule.Substitute=AIndustrySampleCrusher::StaticClass();
    FText Error;
    if(!Compatibility->Start(Registry,TEXT("FixtureCampaign"),{Rule},Error))return Error.ToString();
    const auto Mapped=UFGRecipe::GetProducedIn(Only->GetClass());
    const auto Dual=UFGRecipe::GetProducedIn(Multi->GetClass());
    const auto Gated=UFGRecipe::GetProducedIn(Locked->GetClass());
    const auto Incompatible=UFGRecipe::GetProducedIn(Fluid->GetClass());
    const bool Valid=Mapped==TArray<TSubclassOf<UObject>>{Constructor,Rule.Substitute.Get()}&&
        Dual==TArray<TSubclassOf<UObject>>{Constructor,AIndustryCrucible::StaticClass()}&&
        Gated==Mapped&&Incompatible==TArray<TSubclassOf<UObject>>{Constructor}&&
        Manager->GetAllAvailableRecipes()==Available&&UFGSchematic::GetUnlocks(Gate->GetClass())==Unlocks&&
        Only->GetManufacturingDuration()==5.f&&Only->GetIngredients().Num()==1&&Only->GetProducts().Num()==1;
    Compatibility->Stop();
    Compatibility->Stop();
    if(!Valid||UFGRecipe::GetProducedIn(Only->GetClass())!=TArray<TSubclassOf<UObject>>{Constructor}||
        UFGRecipe::GetProducedIn(Locked->GetClass())!=TArray<TSubclassOf<UObject>>{Constructor})
        return TEXT("Producer substitution changed a route, lock, recipe or rollback outside its scope");
    TArray<FString> Pins;
    FString Reason;
    if(!AIndustryHandMachine::IsJobSetCompatible({Locked->GetClass()},{3},{},true,Pins,Reason)||
        !AIndustryHandMachine::IsJobSetCompatible({Locked->GetClass()},{3},Pins,false,Pins,Reason)||
        AIndustryHandMachine::IsJobSetCompatible({Locked->GetClass()},{3},{TEXT("wrong")},false,Pins,Reason))
        return TEXT("Saved job pin migration or rejection failed");
    return {};
}
}

void UFactoryExampleIndustry::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    Super::DispatchLifecycleEvent(Phase);
    const auto* WorldPlan=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
    if (!FParse::Param(FCommandLine::Get(),TEXT("OutpostExample"))||!WorldPlan||!WorldPlan->HasApplied()) return;
    if (Phase==ELifecyclePhase::INITIALIZATION)
    {
        auto* Ingot=LoadClass<UFGItemDescriptor>(nullptr,TEXT("/Game/FactoryGame/Resource/Parts/IronIngot/Desc_IronIngot.Desc_IronIngot_C"));
        auto* Rod=LoadClass<UFGItemDescriptor>(nullptr,TEXT("/Game/FactoryGame/Resource/Parts/IronRod/Desc_IronRod.Desc_IronRod_C"));
        auto* Recipe=GetMutableDefault<UExamplePressRecipe>();
        if (Recipe->Define(TEXT("FactoryExampleIndustry.Recipe.DrawRod"),FText::FromString(TEXT("Example Drawn Rod")),
            {{Ingot,2}},{{Rod,2}},5.f,{AIndustryPress::StaticClass()}))
            UModContentRegistry::Get(GetWorld())->RegisterRecipe(GetOwnerModReference(),Recipe->GetClass());
    }
    if (Phase==ELifecyclePhase::POST_INITIALIZATION && !GetDefault<UExamplePressRecipe>()->DefinitionId.IsNone())
        if (auto* Recipes=AFGRecipeManager::Get(GetWorld());Recipes&&Recipes->HasAuthority())
            Recipes->AddAvailableRecipes({UExamplePressRecipe::StaticClass()});
}

FString UFactoryExampleIndustry::VerifyIndustryTransactions()
{
    // An empty editor-preview world supports authority and actors without opening any game map.
    auto* World=UWorld::CreateWorld(EWorldType::EditorPreview,false,FName(TEXT("FactoryResolverDriveAudit")));
    if (!World) return TEXT("Unable to allocate a transient preview world");
    const FString Result=[&]() -> FString
    {
        auto* Drives=NewObject<UIndustryDriveService>(World);
        auto* First=World->SpawnActor<AActor>();
        auto* Second=World->SpawnActor<AActor>();
        auto* Built=World->SpawnActor<AActor>();
        if (!First||!Second||!Built) return TEXT("Unable to allocate transient actors");
        TArray<FString> Owners={TEXT("saved-drive"),TEXT("")};
        const auto Initial=Drives->Hold(First,AActor::StaticClass(),Owners,2);
        if (!Initial.IsValid()||Drives->Hold(Second,AActor::StaticClass(),Owners,2).IsValid())
            return TEXT("The same final drive was held by two placements");
        Drives->Cancel(Initial);
        Drives->Cancel(Initial);
        const auto Token=Drives->Hold(Second,AActor::StaticClass(),Owners,2);
        if (!Token.IsValid()||!Drives->BeginConstruction(Token)||!Drives->HasPendingConstruction(Built))
            return TEXT("A cancelled hold did not free the drive");
        if (Drives->Commit(Token,Built,Owners,2,TEXT("new-drive"))!=1||
            Drives->Commit(Token,Built,Owners,2,TEXT("new-drive"))!=INDEX_NONE)
            return TEXT("The drive commit did not consume its reservation exactly once");
        if (!Drives->ReleaseSavedOwner(Owners,TEXT("new-drive"))||
            Drives->ReleaseSavedOwner(Owners,TEXT("new-drive"))||Owners[0]!=TEXT("saved-drive"))
            return TEXT("Repeated dismantling changed a separate saved drive");
        const FIndustryRecipeDefinition TestRecipe{TEXT("AuditIndustry.Process"),TEXT("Example"),
            {{TEXT("AuditIndustry.Input"),2}},{{TEXT("AuditIndustry.Output"),1}},5.f,{TEXT("AuditIndustry.Press")}};
        FIndustryClassBindings Bindings;
        Bindings.Add(TEXT("AuditIndustry.Input"),UFGItemDescriptor::StaticClass());
        Bindings.Add(TEXT("AuditIndustry.Output"),UFGItemDescriptor::StaticClass());
        FIndustryResolvedRecipe Resolved;
        FString Error;
        if (ResolveIndustryRecipe(TestRecipe,Bindings,Resolved,Error)||Error.IsEmpty())
            return TEXT("A recipe accepted an unresolved producer");
        Bindings.Add(TEXT("AuditIndustry.Press"),AIndustryPress::StaticClass());
        if (!ResolveIndustryRecipe(TestRecipe,Bindings,Resolved,Error)||Resolved.Inputs[0].Amount!=2||Resolved.Seconds!=5.f)
            return TEXT("The resolved recipe changed its inputs or duration");
        if(const FString Problem=VerifyExternalProducers(World);!Problem.IsEmpty())return Problem;
        return TEXT("Industry drive reservations, saved job pins and external producer transactions passed");
    }();
    World->DestroyWorld(false);
    return Result;
}
IMPLEMENT_MODULE(FDefaultModuleImpl,FactoryExampleIndustry)
