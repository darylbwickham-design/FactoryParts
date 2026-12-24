#include "ExampleProvider.h"
#include "OutpostCampaignSite.h"
#include "OutpostWorldState.h"
#include "OutpostProfile.h"
#include "Resources/FGItemDescriptor.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Modules/ModuleManager.h"
#include "FactoryPartCatalogue.h"
#include "FactoryWorldPlan.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FName SampleTrack(TEXT("OutpostExample.OrderTrack"));
const FName PlateOrder(TEXT("sample.plate"));
const FName MotionOrder(TEXT("sample.motion"));
}

IMPLEMENT_MODULE(FDefaultModuleImpl,OutpostExample)
AExampleMount::AExampleMount()
{
 auto* Marker=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SampleFixture"));
 SetRootComponent(Marker);
 Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Visible(
  TEXT("/FactoryParts/Works/SM_Port5Collar.SM_Port5Collar"));
 Marker->SetStaticMesh(Visible.Object);
}
void UExampleProvider::OnWorldBeginPlay(UWorld& World)
{
 Super::OnWorldBeginPlay(World);
 const auto* Plan=World.GetSubsystem<UFactoryWorldPlan>();
 if(Plan&&Plan->HasApplied()&&Plan->GetPlan()->Providers.Contains(TEXT("OutpostExample"))&&World.IsGameWorld()&&
    World.GetNetMode()!=NM_Client && !UOutpostCampaignSite::HasRecipeProvider(&World))
  World.GetTimerManager().SetTimer(Registration,this,&UExampleProvider::RegisterOrder,1.f,true);
}

void UExampleWorldModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
 if(Phase==ELifecyclePhase::CONSTRUCTION){
  const FName Selection=UFactoryWorldPlan::StartupSelection();
  {
   auto Provider=UFactoryWorldPlan::NativeProvider(GetOwnerModReference(),TEXT("OutpostExample.Workshop"));
   Provider.Campaign=Selection.IsNone()&&FParse::Param(FCommandLine::Get(),TEXT("OutpostExample"))?
    NAME_None:FName(TEXT("OutpostExample"));
   auto& Need=Provider.Pack.Requirements.AddDefaulted_GetRef();
   Need.Id=TEXT("FactoryOutpost.Sites");
   auto& Plates=Provider.Definitions.AddDefaulted_GetRef();
   Plates.Id=TEXT("OutpostExample.Order.Plate");
   Plates.bEntry=true;
   Plates.Track=SampleTrack;
   Plates.Shipment=EFactoryShipmentAction::Order;
   Plates.Order=PlateOrder;
   Plates.Movement=TEXT("FactoryOutpost.Rift.Hold");
   auto& Movement=Provider.Definitions.AddDefaulted_GetRef();
   Movement.Id=TEXT("OutpostExample.Order.Motion");
   Movement.Requires.Add(TEXT("OutpostExample.Order.Plate"));
   Movement.Track=SampleTrack;
   Movement.Shipment=EFactoryShipmentAction::Order;
   Movement.Order=MotionOrder;
   Movement.Movement=TEXT("FactoryOutpost.Rift.Motion.1");
   Movement.bEndsTrack=true;
   FString Error;
   GetWorld()->GetSubsystem<UFactoryWorldPlan>()->RegisterProvider(Provider,Error);
   if(!Error.IsEmpty())UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
  }
 }
 Super::DispatchLifecycleEvent(Phase);
}
void UExampleProvider::RegisterOrder()
{
 auto* State=AOutpostWorldState::Get(this);
 if(!State || !State->HasAuthority())return;
 GetWorld()->GetTimerManager().ClearTimer(Registration);
 auto* Plate=LoadClass<UFGItemDescriptor>(nullptr,TEXT("/Game/FactoryGame/Resource/Parts/IronPlate/Desc_IronPlate.Desc_IronPlate_C"));
 if(!Plate)return;
 TArray<FString> Errors;
 auto* Profile=NewObject<UOutpostProfile>(this);
 Profile->Id=TEXT("sample.workshop");
 const auto* Coordinator=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
 const auto* Plan=Coordinator?Coordinator->GetPlan():nullptr;
 if(!Plan)return;
 for(const auto* Definition:Plan->Track(SampleTrack)){
  if(Definition->Shipment!=EFactoryShipmentAction::Order)continue;
  auto& Order=Profile->Orders.AddDefaulted_GetRef();
  Order.Id=Definition->Order;
  Order.DeliverAtHub=Order.Id==PlateOrder;
  Order.Cost.Emplace(Plate,Order.DeliverAtHub?1:2);
  if(Definition->Movement==TEXT("FactoryOutpost.Rift.Motion.1"))Order.Movements.Add(1);
  for(FName Prerequisite:Definition->Requires)
   if(const auto* Prior=Plan->Find(Prerequisite);Prior&&Prior->Shipment==EFactoryShipmentAction::Order)
    Order.Prerequisites.Add(Prior->Order);
 }
 if(Profile->Orders.IsEmpty())return;
 auto& Pad=Profile->Pads.AddDefaulted_GetRef();
 Pad.PadId=TEXT("factoryoutpost.pad.01");
 Pad.OccupantClass=AExampleMount::StaticClass();
 if(auto* Shared=LoadObject<UFactoryPartCatalogue>(nullptr,TEXT("/FactoryParts/Catalogue.Catalogue")))
 {
  FFactoryPart Collar;
  FText Failure;
  if(UFactoryPartCatalogue::FindPart({Shared},TEXT("FactoryParts.Port.Collar"),TEXT("standard"),Collar,Failure))
  {
   Examples=NewObject<UFactoryPartCatalogue>(this);
   Examples->Provider=TEXT("sample");
   Collar.Variant=TEXT("sample.Copper");
   Collar.Swatches.Add(FLinearColor(.62f,.25f,.1f));
   Examples->Parts.Add(MoveTemp(Collar));
  }
 }
 if(State->RegisterProvider(TEXT("sample"),1,Errors) && State->RegisterProfile(TEXT("sample"),Profile,Errors))
  State->OnOrderCommitted.AddUniqueDynamic(this,&UExampleProvider::Delivered);
 for(const auto& Error:Errors) UE_LOG(LogTemp,Warning,TEXT("%s"),*Error);
}
void UExampleProvider::Delivered(FName OrderId,FGuid SiteId)
{
 if(OrderId!=FName(TEXT("sample.plate")))return;
 TArray<FOutpostAnchor> Pads;
 auto* State=AOutpostWorldState::Get(this);
 if(State && State->GetSockets(SiteId,Pads) && !Pads.IsEmpty())
 {
  UE_LOG(LogTemp,Display,TEXT("Plate received at %s. First pad %s at %s"),*SiteId.ToString(),
   *Pads[0].Id.ToString(),*Pads[0].LocalTransform.GetLocation().ToString());
  if(!Examples || Examples->Parts.IsEmpty())return;
  FActorSpawnParameters Args;
  Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Fixture=GetWorld()->SpawnActor<AExampleMount>(AExampleMount::StaticClass(),Pads[0].LocalTransform,Args);
  if(!Fixture)return;
  FTransform Mount;
  TArray<FString> Errors;
  if(!State->ReserveSocket(SiteId,Pads[0].Id,TEXT("sample"),Fixture,Mount,Errors))
  {
   Fixture->Destroy();
   return;
  }
  if(auto* Marker=Cast<UStaticMeshComponent>(Fixture->GetRootComponent()))
   Marker->SetStaticMesh(Cast<UStaticMesh>(Examples->Parts[0].Asset.LoadSynchronous()));
 }
}
void UExampleProvider::Deinitialize()
{
 if(auto* World=GetWorld())World->GetTimerManager().ClearTimer(Registration);
 if(auto* State=AOutpostWorldState::Get(this))State->OnOrderCommitted.RemoveDynamic(this,&UExampleProvider::Delivered);
 Super::Deinitialize();
}
