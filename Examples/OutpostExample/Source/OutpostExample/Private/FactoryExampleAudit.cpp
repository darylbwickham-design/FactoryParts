#include "ExampleProvider.h"
#include "Algo/Reverse.h"
#include "Engine/World.h"
#include "FactoryWorldPlan.h"
#include "FactoryActorBinding.h"
#include "FactorySettings.h"
#include "FGGamePhase.h"
#include "FGGamePhaseManager.h"
#include "FGGameState.h"
#include "FGRecipe.h"
#include "FGSchematic.h"
#include "FGSchematicManager.h"
#include "GameFramework/PlayerController.h"
#include "JsonObjectConverter.h"
#include "OutpostProfileLibrary.h"
#include "OutpostLayoutLibrary.h"
#include "OutpostWorldState.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UnrealType.h"

FString UFactoryExampleAudit::VerifyResolver()
{
    // No map is loaded or begun. These transient objects invoke the shipping resolver.
    auto* Outer=NewObject<UWorld>();
    const auto Coordinator=[&]() {return NewObject<UFactoryWorldPlan>(Outer);};
    const auto Build=[](bool Cosmetic,int32 Revision)
    {
        auto Provider=UFactoryWorldPlan::NativeProvider(TEXT("Audit"),TEXT("Audit.Orders"));
        for(int32 Index=0;Index<9;++Index){
            auto& Row=Provider.Definitions.AddDefaulted_GetRef();
            Row.Id=FName(*FString::Printf(TEXT("Audit.Shipment.%02d"),Index));
            Row.bEntry=Index==0;
            if(Index)Row.Requires.Add(Provider.Definitions[Index-1].Id);
            Row.Title=FText::FromString(Cosmetic?TEXT("Updated artwork label"):TEXT("Original label"));
            Row.StructuralRevision=Revision;
            Row.Track=TEXT("Audit.Expedition");
            if(Index==8)Row.bEndsTrack=true;
            if(Index==2||Index==3||Index==5||Index==7){
                Row.Shipment=EFactoryShipmentAction::Order;
                Row.Order=Row.Id;
            }else{
                Row.Shipment=EFactoryShipmentAction::NativePhase;
                Row.NativePhase=Index==8?5:Index==6?4:Index==4?3:Index+1;
            }
            Row.Movement=FName(*FString::Printf(TEXT("FactoryOutpost.Rift.Motion.%d"),Index==7?7:Index==8?8:Index+1));
        }
        return Provider;
    };
    FString Error;
    auto* Forward=Coordinator();
    auto* Reverse=Coordinator();
    auto* Changed=Coordinator();
    auto Extra=UFactoryWorldPlan::NativeProvider(TEXT("Other"),TEXT("Other.Capability"));
    auto A=Build(false,1);
    auto B=Build(true,1);
    Algo::Reverse(B.Definitions);
    Forward->RegisterProvider(A,Error);
    Forward->RegisterProvider(Extra,Error);
    Reverse->RegisterProvider(Extra,Error);
    Reverse->RegisterProvider(B,Error);
    Changed->RegisterProvider(Build(false,2),Error);
    Changed->RegisterProvider(Extra,Error);
    const auto* One=Forward->Freeze(NAME_None,Error);
    const auto* Two=Reverse->Freeze(NAME_None,Error);
    if(!One||!Two||One->Reachable.Num()!=9||!One->Stamp.Matches(Two->Stamp))return TEXT("Ordering, cosmetic or ninth order check failed");
    const auto Track=One->Track(TEXT("Audit.Expedition"));
    TSet<FName> Movements;
    TArray<int32> Native;
    int32 Endings=0;
    for(const auto* Shipment:Track){
        Movements.Add(Shipment->Movement);
        if(Shipment->NativePhase)Native.Add(Shipment->NativePhase);
        Endings+=Shipment->bEndsTrack?1:0;
    }
    if(Track.Num()!=9||Movements.Num()!=8||Endings!=1||!Track.Last()->bEndsTrack||Native!=TArray<int32>{1,2,3,4,5})
        return TEXT("The additional order changed movement, native phase mapping or the explicit ending");
    auto* Profile=UOutpostProfileLibrary::MakeVanillaProfile(Outer);
    auto* Plate=LoadClass<UFGItemDescriptor>(nullptr,
        TEXT("/Game/FactoryGame/Resource/Parts/IronPlate/Desc_IronPlate.Desc_IronPlate_C"));
    if(!Profile||!Plate)return TEXT("Could not resolve the Outpost shipment fixture");
    for(int32 Index=0;Index<Track.Num();++Index){
        auto& Order=Profile->Orders.AddDefaulted_GetRef();
        Order.Id=Track[Index]->Id;
        if(Index)Order.Prerequisites={Track[Index-1]->Id};
        Order.Cost={{Plate,1}};
        Order.Movements={FMath::Min(Index+1,UOutpostLayoutLibrary::GetMotionStageCount())};
    }
    TArray<FString> OrderErrors;
    if(!Profile->Validate(OrderErrors))return TEXT("Outpost rejected the nine-order track: ")+FString::Join(OrderErrors,TEXT(", "));
    if(!Changed->Freeze(NAME_None,Error)||Changed->Apply(&One->Stamp,Error))return TEXT("Structural mismatch was accepted");
    const auto Reject=[&](const FFactoryProvider& Provider)
    {
        auto* Plan=Coordinator();
        return Plan->RegisterProvider(Provider,Error)&&!Plan->Freeze(Provider.Campaign,Error)&&!Error.IsEmpty();
    };
    A.Definitions[1].Requires={A.Definitions.Last().Id};
    if(!Reject(A))return TEXT("Unreachable cycle was accepted");
    A=Build(false,1);
    A.Definitions[1].After={A.Definitions.Last().Id};
    if(!Reject(A))return TEXT("Track ordering cycle was accepted");
    A=Build(false,1);
    A.Definitions[1].Handler=TEXT("Audit.Missing");
    if(!Reject(A))return TEXT("Missing handler was accepted");
    A=Build(false,1);
    A.Definitions[0].Bounds=FBox(FVector(-100),FVector(100));
    A.Definitions[0].PhysicalPorts={TEXT("Input.1")};
    A.Definitions[1].Layout=A.Definitions[0].Id;
    A.Definitions[1].RequiredPorts={TEXT("Input.7")};
    if(!Reject(A))return TEXT("Phantom connector was accepted");
    A=Build(false,1);
    A.Campaign=TEXT("AuditCampaign");
    for(int32 I=0;I<2;++I){
        A.Definitions[I].Handler=TEXT("Audit.Hook");
        A.Definitions[I].Target=TEXT("Game.Native.Hub");
        A.Definitions[I].Field=TEXT("Cost");
    }
    auto* Conflicts=Coordinator();
    FFactoryHandler Handler;
    Handler.Id=TEXT("Audit.Hook");
    Handler.Owner=TEXT("Audit");
    Conflicts->RegisterHandler(MoveTemp(Handler),Error);
    Conflicts->RegisterProvider(A,Error);
    if(Conflicts->Freeze(A.Campaign,Error)||!Error.Contains(TEXT("both write")))return TEXT("Conflicting writer was accepted");
    auto* Transaction=Coordinator();
    int32 Applied=0;
    A=Build(false,1);
    for(auto& Row:A.Definitions)Row.Handler=TEXT("Audit.Hook");
    Handler={};
    Handler.Id=TEXT("Audit.Hook");
    Handler.Owner=TEXT("Audit");
    Handler.Apply=[&](const FFactoryDefinition&,FString& Reason){
        ++Applied;
        if(Applied<3)return true;
        Reason=TEXT("Injected transaction failure");
        return false;
    };
    Handler.Undo=[&](const FFactoryDefinition&){--Applied;};
    Transaction->RegisterHandler(MoveTemp(Handler),Error);
    Transaction->RegisterProvider(A,Error);
    if(!Transaction->Freeze(NAME_None,Error)||Transaction->Apply(nullptr,Error)||Applied!=0)
        return TEXT("Partial activation did not roll back");
    Transaction->Deinitialize();
    if(Applied!=0)return TEXT("Repeated cleanup changed state");
    return TEXT("Resolver ordering, structural compatibility, conflicts, route validation and rollback passed");
}

FString UFactoryExampleAudit::VerifySettingsAndBindings()
{
    auto* World=UWorld::CreateWorld(EWorldType::EditorPreview,false,FName(TEXT("FactoryOfflineSettings")));
    if(!World)return TEXT("Unable to create the transient settings fixture");
    const auto Result=[&]() -> FString
    {
        auto* Player=World->SpawnActor<APlayerController>();
        auto* First=World->SpawnActor<AActor>();
        auto* Other=World->SpawnActor<AActor>();
        if(!Player||!First||!Other)return TEXT("Unable to create transient objects");
        FFactoryActorBinding Stored;
        if(!Stored.Bind(First,World)||Stored.Resolve(World)!=First||Stored.Resolve(World,Other))
            return TEXT("Saved actor identity matched a different actor");
        const FName PathName=First->GetFName();
        if(!First->Rename(TEXT("UnloadedBinding"),nullptr,REN_DoNotDirty|REN_NonTransactional)||
            Stored.Resolve(World)||Stored.Bind(Other,World)||
            !First->Rename(*PathName.ToString(),nullptr,REN_DoNotDirty|REN_NonTransactional)||Stored.Resolve(World)!=First)
            return TEXT("Unloaded identity did not retain its exact reservation");
        auto* Settings=NewObject<UFactorySettings>(World);
        bool bFirst=false,bSecond=false;
        const auto Add=[&](FName Id,bool& Destination,bool bDeliberateFailure)
        {
            FFactorySetting Field;
            Field.Id=Id;
            Field.Label=Id.ToString();
            Field.Section=TEXT("Offline fixture");
            Field.Default=TEXT("false");
            Field.Scope=EFactorySettingScope::Local;
            Field.Read=[&Destination]{return Destination?FString(TEXT("true")):FString(TEXT("false"));};
            Field.Write=[&Destination,bDeliberateFailure](const FString& Value,FString& Error)
            {
                Destination=Value==TEXT("true");
                if(bDeliberateFailure){Error=TEXT("Injected apply failure");return false;}
                return true;
            };
            Field.Restore=[&Destination](const FString& Value){Destination=Value==TEXT("true");};
            return Settings->Add(MoveTemp(Field));
        };
        if(!Add(TEXT("Audit.A"),bFirst,false)||!Add(TEXT("Audit.B"),bSecond,true))
            return TEXT("Could not register fixture settings");
        const FString Input=UFactorySettings::Encode({{TEXT("Audit.A"),TEXT("true")},{TEXT("Audit.B"),TEXT("true")}});
        FString Canonical,Prior,Error;
        if(!Settings->PreviewProfile(Player,true,Input,Canonical,Prior,Error)||bFirst||bSecond)
            return TEXT("Preview wrote a setting or failed: ")+Error;
        if(Settings->ApplyProfile(Player,true,Canonical,Prior,Error)||bFirst||bSecond)
            return TEXT("Setting transaction failed to restore both values");
        const FString One=UFactorySettings::Encode({{TEXT("Audit.A"),TEXT("true")}});
        if(!Settings->PreviewProfile(Player,true,One,Canonical,Prior,Error)||
            !Settings->ApplyProfile(Player,true,Canonical,Prior,Error)||!bFirst||
            Settings->ApplyProfile(Player,true,Canonical,Prior,Error))
            return TEXT("Settings failed commit or stale preview rejection: ")+Error;
        if(Settings->PreviewProfile(Player,true,UFactorySettings::Encode({{TEXT("Audit.Unknown"),TEXT("true")}}),
            Canonical,Prior,Error))return TEXT("An unknown profile field was accepted");
        return TEXT("Settings transactions and saved actor rebinding passed");
    }();
    World->DestroyWorld(false);
    return Result;
}

FString UFactoryExampleAudit::VerifyOutpostSettings()
{
    auto* World=UWorld::CreateWorld(EWorldType::EditorPreview,false,FName(TEXT("FactoryOfflineOutpostSettings")));
    if(!World)return TEXT("Unable to create the Outpost settings fixture");
    const FString Result=[&]() -> FString
    {
        auto* Player=World->SpawnActor<APlayerController>();
        auto* State=World->SpawnActor<AFGGameState>();
        auto* PhaseClass=LoadClass<AFGGamePhaseManager>(nullptr,
            TEXT("/Game/FactoryGame/Schematics/Progression/BP_GamePhaseManager.BP_GamePhaseManager_C"));
        auto* SchematicClass=LoadClass<AFGSchematicManager>(nullptr,
            TEXT("/Game/FactoryGame/Schematics/Progression/BP_SchematicManager.BP_SchematicManager_C"));
        auto* Phases=PhaseClass?World->SpawnActor<AFGGamePhaseManager>(PhaseClass):nullptr;
        auto* Schematics=SchematicClass?World->SpawnActor<AFGSchematicManager>(SchematicClass):nullptr;
        auto* Outpost=World->SpawnActor<AOutpostWorldState>();
        if(!Player||!State||!Phases||!Schematics||!Outpost)return TEXT("Unable to spawn settings authorities");
        World->SetGameState(State);
        const auto* PhaseManager=FindFProperty<FObjectPropertyBase>(State->GetClass(),TEXT("mGamePhaseManager"));
        const auto* SchematicManager=FindFProperty<FObjectPropertyBase>(State->GetClass(),TEXT("mSchematicManager"));
        const auto* PhaseList=FindFProperty<FArrayProperty>(Phases->GetClass(),TEXT("mCachedGamePhases"));
        const auto* Target=FindFProperty<FObjectPropertyBase>(Phases->GetClass(),TEXT("mTargetGamePhase"));
        const auto* Ledger=FindFProperty<FArrayProperty>(Phases->GetClass(),TEXT("mTargetGamePhasePaidOffCosts"));
        const auto* Milestones=FindFProperty<FArrayProperty>(Schematics->GetClass(),TEXT("mAllSchematics"));
        if(!PhaseManager||!SchematicManager||!PhaseList||!Target||!Ledger||!Milestones)
            return TEXT("The native manager fixture properties are unavailable");
        PhaseManager->SetObjectPropertyValue_InContainer(State,Phases);
        SchematicManager->SetObjectPropertyValue_InContainer(State,Schematics);
        auto* Assembly=LoadObject<UFGGamePhase>(nullptr,
            TEXT("/Game/FactoryGame/GamePhases/GP_Project_Assembly_Phase_1.GP_Project_Assembly_Phase_1"));
        auto* Milestone=LoadClass<UFGSchematic>(nullptr,
            TEXT("/Game/FactoryGame/Schematics/Progression/Schematic_1-1.Schematic_1-1_C"));
        auto* Recipe=LoadClass<UFGRecipe>(nullptr,
            TEXT("/FactoryOutpost/Buildings/Recipe_Outpost.Recipe_Outpost_C"));
        if(!Assembly||Assembly->mCosts.IsEmpty()||!Milestone||!Recipe)
            return TEXT("Native phase, milestone or recovered Outpost build assets are unavailable");
        PhaseList->ContainerPtrToValuePtr<TArray<TObjectPtr<UFGGamePhase>>>(Phases)->Add(Assembly);
        Target->SetObjectPropertyValue_InContainer(Phases,Assembly);
        Milestones->ContainerPtrToValuePtr<TArray<TSubclassOf<UFGSchematic>>>(Schematics)->Add(Milestone);
        const auto OriginalPhase=Assembly->mCosts;
        const auto OriginalCost=Recipe->GetDefaultObject<UFGRecipe>()->GetIngredients();
        const int32 OriginalTier=UFGSchematic::GetTechTier(Milestone);
        auto* Settings=NewObject<UFactorySettings>(World);
        AOutpostWorldState::BindSettings(*Settings,[Outpost]{return Outpost;});
        FFactorySetting Failure;
        Failure.Id=TEXT("ZZFixture.Failure");
        Failure.Label=TEXT("Test rollback");
        Failure.Section=TEXT("Offline");
        Failure.Read=[]{return TEXT("false");};
        Failure.Write=[](const FString&,FString& Error){Error=TEXT("Injected failure after applying Outpost settings.");return false;};
        Failure.Restore=[](const FString&){};
        if(!Settings->Add(MoveTemp(Failure)))return TEXT("Failed to register transaction failure check");

        FOutpostProfileSelection Rules;
        auto& Port=Rules.Inputs.AddDefaulted_GetRef();
        Port.InputId=UOutpostLayoutLibrary::GetConveyorAnchors(100.f)[0].Id;
        Port.Override=EOutpostOverride::Disabled;
        auto& Pad=Rules.Pads.AddDefaulted_GetRef();
        Pad.PadId=UOutpostLayoutLibrary::GetEquipmentAnchors()[0].Id;
        Pad.Enabled=false;
        auto& Construction=Rules.ConstructionBills.AddDefaulted_GetRef();
        Construction.Hub=true;
        Construction.Cost={FItemAmount(OriginalPhase[0].ItemClass,2)};
        auto& Phase=Rules.NativeBills.AddDefaulted_GetRef();
        Phase.Phase=Assembly;
        Phase.Cost=OriginalPhase;
        ++Phase.Cost[0].Amount;
        auto& Tier=Rules.Tiers.AddDefaulted_GetRef();
        Tier.Schematic=Milestone;
        Tier.Tier=OriginalTier+1;

        const auto Export=[&](std::initializer_list<const TCHAR*> Fields)
        {
            auto Full=MakeShared<FJsonObject>();
            FJsonObjectConverter::UStructToJsonObject(FOutpostProfileSelection::StaticStruct(),&Rules,Full,0,0);
            auto Section=MakeShared<FJsonObject>();
            for(const TCHAR* Field:Fields)Section->SetField(Field,Full->Values.FindChecked(Field));
            FString Json;
            FJsonSerializer::Serialize(Section,TJsonWriterFactory<>::Create(&Json));
            return Json;
        };
        const FString BuildingId=TEXT("FactoryOutpost.Buildings.Rules");
        const FString ProgressId=TEXT("FactoryOutpost.Progression.Rules");
        const auto BuildingJson=[&]{return Export({TEXT("features"),TEXT("inputs"),TEXT("pads"),TEXT("constructionBills")});};
        const auto ProgressJson=[&]{return Export({TEXT("tiers"),TEXT("orders"),TEXT("nativeBills")});};
        const FString Before=Settings->ExportProfile(Player,false);
        FString Canonical,Baseline,Error;
        TMap<FString,FString> Draft{{BuildingId,BuildingJson()},{ProgressId,ProgressJson()}};
        auto& Paid=*Ledger->ContainerPtrToValuePtr<TArray<FItemAmount>>(Phases);
        Paid.Emplace(Phase.Cost[0].ItemClass,Phase.Cost[0].Amount+1);
        if(Settings->PreviewProfile(Player,false,UFactorySettings::Encode(Draft),Canonical,Baseline,Error)||
           Settings->ExportProfile(Player,false)!=Before)
            return TEXT("Preview accepted a bill below the recorded payment or changed saved settings");
        Paid.Reset();
        Draft.Add(TEXT("ZZFixture.Failure"),TEXT("true"));
        if(!Settings->PreviewProfile(Player,false,UFactorySettings::Encode(Draft),Canonical,Baseline,Error))
            return TEXT("Unable to preview actual Outpost fields: ")+Error;
        if(Settings->ApplyProfile(Player,false,Canonical,Baseline,Error)||Settings->ExportProfile(Player,false)!=Before||
           UFGSchematic::GetTechTier(Milestone)!=OriginalTier||Assembly->mCosts[0].Amount!=OriginalPhase[0].Amount||
           Recipe->GetDefaultObject<UFGRecipe>()->GetIngredients().Num()!=OriginalCost.Num())
            return TEXT("Rollback failed to restore saved rules, tier, native phase or construction bill");
        Draft.Remove(TEXT("ZZFixture.Failure"));
        if(!Settings->PreviewProfile(Player,false,UFactorySettings::Encode(Draft),Canonical,Baseline,Error)||
           !Settings->ApplyProfile(Player,false,Canonical,Baseline,Error))
            return TEXT("Unable to commit imported Outpost rules: ")+Error;
        const auto* Building=Outpost->GetBuildingProfile();
        if(!Building||Building->IsPadEnabled(Pad.PadId)||Building->IsInputEnabled(Port.InputId)||
           UFGSchematic::GetTechTier(Milestone)!=Tier.Tier||Assembly->mCosts[0].Amount!=Phase.Cost[0].Amount||
           Recipe->GetDefaultObject<UFGRecipe>()->GetIngredients().Num()!=1||
           Recipe->GetDefaultObject<UFGRecipe>()->GetIngredients()[0].Amount!=2)
            return TEXT("Imported rules failed to reach the active world and native definitions");
        const FString After=Settings->ExportProfile(Player,false);
        if(!Settings->PreviewProfile(Player,false,After,Canonical,Baseline,Error)||Canonical!=After||
           !Settings->PreviewProfile(Player,false,Before,Canonical,Baseline,Error)||
           !Settings->ApplyProfile(Player,false,Canonical,Baseline,Error)||
           Settings->ExportProfile(Player,false)!=Before||UFGSchematic::GetTechTier(Milestone)!=OriginalTier)
            return TEXT("Outpost profile export or restored import did not round trip: ")+Error;
        return TEXT("Outpost pads, inlets, native bills, tiers, saved payments, import, export and rollback passed");
    }();
    World->DestroyWorld(false);
    return Result;
}
