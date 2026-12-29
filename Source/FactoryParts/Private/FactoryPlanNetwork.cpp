#include "FactoryWorldPlan.h"
#include "Algo/AllOf.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Network/NetworkHandler.h"

namespace
{
const FMessageType StartupMessage{TEXT("FactoryParts"), 1};
const FMessageType PlanMessage{TEXT("FactoryParts"), 2};
struct FPendingSignature
{
    TWeakObjectPtr<UNetConnection> Connection;
    FFactoryPlanStamp Stamp;
};
TMap<TWeakObjectPtr<UGameInstance>, FPendingSignature> Pending;

UGameInstance* Instance(UNetConnection* Connection)
{
    return Connection && Connection->GetDriver() ?
        UModNetworkHandler::GetGameInstanceFromNetDriver(Connection->GetDriver()) : nullptr;
}

FString CampaignName(FName Value) { return Value.IsNone() ? FString(TEXT("Vanilla")) : Value.ToString(); }

void Reject(UNetConnection* Connection, const TCHAR* Reason)
{
    if (Connection) UModNetworkHandler::CloseWithFailureMessage(Connection, Reason);
}
}

void UFactoryWorldPlan::RegisterNetworkPreflight()
{
    static TWeakObjectPtr<UModNetworkHandler> Installed;
    auto* Network = GEngine ? GEngine->GetEngineSubsystem<UModNetworkHandler>() : nullptr;
    if (!Network || Installed.Get() == Network) return;
    Installed = Network;
    auto& Request = Network->RegisterMessageType(StartupMessage);
    Request.bClientHandled = false;
    Request.bServerHandled = true;
    Request.MessageReceived.BindLambda([](UNetConnection* Connection, FString Data)
    {
        const auto* World = Connection ? Connection->GetWorld() : nullptr;
        const auto* Coordinator = World ? World->GetSubsystem<UFactoryWorldPlan>() : nullptr;
        const auto* Plan = Coordinator ? Coordinator->GetPlan() : nullptr;
        if (!Plan || !Coordinator->HasApplied() || !UFactoryWorldPlan::IsCampaignNameValid(Data) ||
            !Data.Equals(CampaignName(Plan->Stamp.Campaign), ESearchCase::IgnoreCase))
            Reject(Connection, TEXT("Factory startup profile mismatch. Join from the matching campaign or vanilla launch profile."));
    });
    auto& Reply = Network->RegisterMessageType(PlanMessage);
    Reply.bClientHandled = true;
    Reply.bServerHandled = false;
    Reply.MessageReceived.BindLambda([](UNetConnection* Connection, FString Data)
    {
        FString Campaign, Remainder, Schema, Hash;
        auto* Game = Instance(Connection);
        if (!Game || Data.Len() > 192 || !Data.Split(TEXT("|"), &Campaign, &Remainder) ||
            !Remainder.Split(TEXT("|"), &Schema, &Hash) || Hash.Len() != 40 || !UFactoryWorldPlan::IsCampaignNameValid(Campaign) ||
            !Campaign.Equals(CampaignName(UFactoryWorldPlan::StartupSelection()), ESearchCase::IgnoreCase) ||
            !Algo::AllOf(Hash, [](TCHAR Character) { return FChar::IsHexDigit(Character); }))
        {
            Reject(Connection, TEXT("The server's Factory plan is incompatible with this startup profile."));
            return;
        }
        FFactoryPlanStamp Stamp;
        if (!LexTryParseString(Stamp.Schema, *Schema)) { Reject(Connection, TEXT("Unsupported Factory plan version.")); return; }
        Stamp.Campaign = UFactoryWorldPlan::StartupSelection();
        Stamp.Structure = MoveTemp(Hash);
        Pending.Add(Game, {Connection, MoveTemp(Stamp)});
    });
    Network->OnClientInitialJoin().AddLambda([](UNetConnection* Connection)
    {
        for (auto Entry = Pending.CreateIterator(); Entry; ++Entry)
            if (!Entry.Key().IsValid() || !Entry.Value().Connection.IsValid()) Entry.RemoveCurrent();
        if (auto* Game = Instance(Connection)) Pending.Remove(Game);
        const FString Selection = CampaignName(UFactoryWorldPlan::StartupSelection());
        if (!UFactoryWorldPlan::IsCampaignNameValid(Selection))
        {
            Reject(Connection, TEXT("Invalid Factory startup campaign. Check the launch profile."));
            return;
        }
        UModNetworkHandler::SendMessage(Connection, StartupMessage, Selection);
    });
    Network->OnWelcomePlayer().AddLambda([](UWorld* World, UNetConnection* Connection)
    {
        const auto* Coordinator = World ? World->GetSubsystem<UFactoryWorldPlan>() : nullptr;
        const auto* Plan = Coordinator ? Coordinator->GetPlan() : nullptr;
        if (!Plan || !Coordinator->HasApplied()) return;
        UModNetworkHandler::SendMessage(Connection, PlanMessage, FString::Printf(TEXT("%s|%d|%s"),
            *CampaignName(Plan->Stamp.Campaign), Plan->Stamp.Schema, *Plan->Stamp.Structure));
    });
}

bool UFactoryWorldPlan::ReadServerStamp(const UWorld* World, FFactoryPlanStamp& Stamp)
{
    const auto* Driver = World ? World->GetNetDriver() : nullptr;
    const auto* Saved = World ? Pending.Find(World->GetGameInstance()) : nullptr;
    if (!Saved || !Saved->Connection.IsValid() || (Driver && Driver->ServerConnection != Saved->Connection.Get())) return false;
    Stamp = Saved->Stamp;
    return true;
}
