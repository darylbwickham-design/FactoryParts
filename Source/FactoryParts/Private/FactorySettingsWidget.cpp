#include "FactorySettingsWidget.h"
#include "FactorySettings.h"
#include "FactoryWorldPlan.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "FGPlayerController.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Net/UnrealNetwork.h"
#include "Registry/RemoteCallObjectRegistry.h"

namespace
{
int32 NextSettingsRequest()
{
    // Replies resolve the currently open widget. Do not reuse the previous
    // widget's request numbers when the user closes and immediately reopens it.
    static int32 Serial = 0;
    Serial = Serial == MAX_int32 ? 1 : Serial + 1;
    return Serial;
}

UFactorySettingsWidget* ActiveSettings(APlayerController* Player)
{
    TArray<UUserWidget*> Widgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(Player, Widgets, UFactorySettingsWidget::StaticClass(), true);
    for (auto* Widget : Widgets)
        if (Widget->GetOwningPlayer() == Player) return CastChecked<UFactorySettingsWidget>(Widget);
    return nullptr;
}

UFactorySettings* FindSettings(APlayerController* Player)
{
    return Player && Player->GetWorld() ? Player->GetWorld()->GetSubsystem<UFactorySettings>() : nullptr;
}
}

void UFactorySettings::RegisterTransport(UGameInstance* GameInstance)
{
    UFactoryWorldPlan::RegisterNetworkPreflight();
    if (GameInstance)
        if (auto* Registry = GameInstance->GetSubsystem<URemoteCallObjectRegistry>())
            Registry->RegisterRemoteCallObject(UFactorySettingsRemote::StaticClass());
}

void UFactorySettings::Open(APlayerController* Player, const FString& InitialSearch)
{
    if (!IsValid(Player)) return;
    if (!Player->IsLocalController())
    {
        if (auto* FactoryPlayer = Cast<AFGPlayerController>(Player))
            if (auto* Remote = FactoryPlayer->GetRemoteCallObjectOfClass<UFactorySettingsRemote>())
                Remote->ClientOpen(InitialSearch);
        return;
    }
    if (ActiveSettings(Player)) return;
    if (auto* Widget = CreateWidget<UFactorySettingsWidget>(Player, UFactorySettingsWidget::StaticClass()))
    {
        Widget->InitializeSearch(InitialSearch);
        Widget->AddToViewport(120);
    }
}

void UFactorySettingsRemote::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UFactorySettingsRemote, NetField);
}

void UFactorySettingsRemote::ClientOpen_Implementation(const FString& Section)
{
    UFactorySettings::Open(GetOwnerPlayerController(), Section);
}

void UFactorySettingsRemote::ServerSnapshot_Implementation(int32 Request)
{
    auto* Player = GetOwnerPlayerController();
    auto* Settings = FindSettings(Player);
    TArray<FString> Pages;
    FString Error = TEXT("World settings are unavailable.");
    if (!Settings || !Settings->ExportProfilePages(Player, false, Pages, Error))
    {
        ClientResult(Request, {}, {}, Error, false, false);
        return;
    }
    for (int32 Index = 0; Index < Pages.Num(); ++Index)
        ClientResult(Request, Pages[Index], {}, {}, true, Index + 1 < Pages.Num());
}

void UFactorySettingsRemote::ServerPreview_Implementation(int32 Request, const FString& Profile)
{
    auto* Player = GetOwnerPlayerController();
    auto* Settings = FindSettings(Player);
    FString Canonical, Baseline, Result = TEXT("World settings are unavailable.");
    const bool bSuccess = Settings && Settings->PreviewProfile(Player, false, Profile, Canonical, Baseline, Result);
    ClientResult(Request, Canonical, Baseline, Result, bSuccess, false);
}

void UFactorySettingsRemote::ServerApply_Implementation(int32 Request, const FString& Profile, const FString& Baseline)
{
    auto* Player = GetOwnerPlayerController();
    auto* Settings = FindSettings(Player);
    FString Result = TEXT("World settings are unavailable.");
    bool bSuccess = false;
    if (Profile.Len() > UFactorySettings::MaxProfileLength || Baseline.Len() > UFactorySettings::MaxProfileLength)
        Result = TEXT("Settings exceed the profile limit. Preview a smaller draft.");
    else if (Settings)
        bSuccess = Settings->ApplyProfile(Player, false, Profile, Baseline, Result);
    ClientResult(Request, {}, {}, Result, bSuccess, false);
}

void UFactorySettingsRemote::ClientResult_Implementation(int32 Request, const FString& Profile,
    const FString& Baseline, const FString& Status, bool bSuccess, bool bMore)
{
    if (auto* Widget = ActiveSettings(GetOwnerPlayerController()))
        Widget->RemoteResult(Request, Profile, Baseline, Status, bSuccess, bMore);
}

void UFactorySettingsWidget::InitializeSearch(const FString& Search)
{
    InitialSearch = Search;
    bLocal = Search.Equals(TEXT("Sounds"));
}

TSharedRef<SWidget> UFactorySettingsWidget::RebuildWidget()
{
    if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
    SetIsFocusable(true);
    auto* Border = WidgetTree->ConstructWidget<UBorder>();
    Border->SetBrushColor(FLinearColor(.027f, .038f, .045f, .99f));
    Border->SetPadding(FMargin(24.f));
    WidgetTree->RootWidget = Border;
    auto* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
    Border->SetContent(Scroll);
    auto* Body = WidgetTree->ConstructWidget<UVerticalBox>();
    Scroll->AddChild(Body);
    const auto Label = [&](const FString& Copy)
    {
        auto* Widget = WidgetTree->ConstructWidget<UTextBlock>();
        Widget->SetAutoWrapText(true);
        Widget->SetText(FText::FromString(Copy));
        Body->AddChild(Widget);
        return Widget;
    };
    const auto Button = [&](UPanelWidget* Parent, const TCHAR* Copy)
    {
        auto* Widget = WidgetTree->ConstructWidget<UButton>();
        auto* Text = WidgetTree->ConstructWidget<UTextBlock>();
        Text->SetText(FText::FromString(Copy));
        Widget->SetContent(Text);
        Parent->AddChild(Widget);
        return Widget;
    };
    Label(TEXT("Factory settings"));
    const auto* Coordinator = GetWorld() ? GetWorld()->GetSubsystem<UFactoryWorldPlan>() : nullptr;
    const auto* Plan = Coordinator ? Coordinator->GetPlan() : nullptr;
    if (Plan)
    {
        const FString Mode = Plan->Stamp.Campaign.IsNone() ? FString(TEXT("Vanilla")) : Plan->Stamp.Campaign.ToString();
        Label(FString::Printf(TEXT("Active profile %s · Plan schema %d\n%s"),
            *Mode, Plan->Stamp.Schema, *Coordinator->DescribeProviders()));
    }
    ScopeBox = WidgetTree->ConstructWidget<UComboBoxString>();
    ScopeBox->AddOption(TEXT("Local preferences"));
    ScopeBox->AddOption(TEXT("World and next-start settings"));
    ScopeBox->SetSelectedIndex(bLocal ? 0 : 1);
    Body->AddChild(ScopeBox);
    ScopeBox->OnSelectionChanged.AddDynamic(this, &UFactorySettingsWidget::ScopeChanged);
    SearchBox = WidgetTree->ConstructWidget<UEditableTextBox>();
    SearchBox->SetHintText(FText::FromString(TEXT("Search settings")));
    SearchBox->SetText(FText::FromString(InitialSearch));
    SearchBox->OnTextChanged.AddDynamic(this, &UFactorySettingsWidget::FilterChanged);
    Body->AddChild(SearchBox);
    FieldBox = WidgetTree->ConstructWidget<UComboBoxString>();
    Body->AddChild(FieldBox);
    FieldBox->OnSelectionChanged.AddDynamic(this, &UFactorySettingsWidget::FieldChanged);
    FieldHelp = Label({});
    ValueBox = WidgetTree->ConstructWidget<UMultiLineEditableTextBox>();
    ValueBox->SetHintText(FText::FromString(TEXT("Setting value")));
    ValueBox->SetAutoWrapText(true);
    Body->AddChild(ValueBox);
    auto* FieldButtons = WidgetTree->ConstructWidget<UHorizontalBox>();
    Body->AddChild(FieldButtons);
    Button(FieldButtons, TEXT("Stage value"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::ChangeField);
    Button(FieldButtons, TEXT("Reset field"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::ResetField);
    Button(FieldButtons, TEXT("Reset section"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::ResetSection);
    Button(FieldButtons, TEXT("Reset profile"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::ResetProfile);
    Label(TEXT("Draft profile · Paste JSON to import, then preview."));
    DraftBox = WidgetTree->ConstructWidget<UMultiLineEditableTextBox>();
    DraftBox->SetAutoWrapText(true);
    DraftBox->OnTextChanged.AddDynamic(this, &UFactorySettingsWidget::DraftChanged);
    Body->AddChild(DraftBox);
    auto* ProfileButtons = WidgetTree->ConstructWidget<UHorizontalBox>();
    Body->AddChild(ProfileButtons);
    Button(ProfileButtons, TEXT("Copy profile page"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::Export);
    Button(ProfileButtons, TEXT("Preview"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::Preview);
    Button(ProfileButtons, TEXT("Apply preview"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::Apply);
    Button(ProfileButtons, TEXT("Close"))->OnClicked.AddDynamic(this, &UFactorySettingsWidget::Close);
    StatusText = Label({});
    return Super::RebuildWidget();
}

void UFactorySettingsWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (auto* Player = GetOwningPlayer())
    {
        bHadCursor = Player->bShowMouseCursor;
        Player->bShowMouseCursor = true;
        FInputModeUIOnly Mode;
        Mode.SetWidgetToFocus(SearchBox->TakeWidget());
        Player->SetInputMode(Mode);
    }
    LoadProfile();
}

void UFactorySettingsWidget::NativeDestruct()
{
    if (auto* Player = GetOwningPlayer())
    {
        Player->bShowMouseCursor = bHadCursor;
        Player->SetInputMode(FInputModeGameOnly());
    }
    Super::NativeDestruct();
}

FReply UFactorySettingsWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Event.GetKey() != EKeys::Escape) return Super::NativeOnKeyDown(Geometry, Event);
    Close();
    return FReply::Handled();
}

UFactorySettings* UFactorySettingsWidget::Settings() const { return FindSettings(GetOwningPlayer()); }

UFactorySettingsRemote* UFactorySettingsWidget::Transport() const
{
    auto* Player = Cast<AFGPlayerController>(GetOwningPlayer());
    return Player ? Player->GetRemoteCallObjectOfClass<UFactorySettingsRemote>() : nullptr;
}

void UFactorySettingsWidget::ScopeChanged(FString Selection, ESelectInfo::Type Method)
{
    bLocal = Selection == TEXT("Local preferences");
    SetStatus({});
    LoadProfile();
}

FName UFactorySettingsWidget::SelectedField() const { return Options.FindRef(FieldBox->GetSelectedOption()); }

void UFactorySettingsWidget::FilterChanged(const FText& Text)
{
    const FName Previous = SelectedField();
    Options.Reset();
    FieldBox->ClearOptions();
    const FString Query = Text.ToString();
    if (const auto* Service = Settings())
        for (const auto& Pair : Service->Fields())
        {
            const auto& Field = Pair.Value;
            if ((Field.Scope == EFactorySettingScope::Local) != bLocal) continue;
            const FString Display = Field.Section + TEXT(" / ") + Field.Label + TEXT(" [") + Pair.Key.ToString() + TEXT("]");
            if (!Query.IsEmpty() && !Display.Contains(Query) && !Field.Help.Contains(Query)) continue;
            Options.Add(Display, Pair.Key);
        }
    TArray<FString> Labels;
    Options.GetKeys(Labels);
    Labels.Sort();
    for (const auto& Option : Labels) FieldBox->AddOption(Option);
    if (const auto* Selected = Options.FindKey(Previous)) FieldBox->SetSelectedOption(*Selected);
    else if (Labels.Num()) FieldBox->SetSelectedIndex(0);
    FieldChanged(FieldBox->GetSelectedOption(), ESelectInfo::Direct);
}

void UFactorySettingsWidget::FieldChanged(FString Selection, ESelectInfo::Type Method)
{
    const auto* Service = Settings();
    const FName Id = SelectedField();
    const auto* Field = Service ? Service->Fields().Find(Id) : nullptr;
    if (!Field)
    {
        FieldHelp->SetText(FText::FromString(TEXT("No settings match this search.")));
        ValueBox->SetText(FText::GetEmpty());
        return;
    }
    const FString Saved = Current.FindRef(Id.ToString());
    TMap<FString, FString> Draft;
    FString Error;
    UFactorySettings::Decode(DraftBox->GetText().ToString(), Draft, Error);
    ValueBox->SetText(FText::FromString(Draft.Contains(Id.ToString()) ? Draft.FindChecked(Id.ToString()) : Saved));
    const FString Choices = Field->Choices ? TEXT("\nOptions: ") + FString::Join(Field->Choices(), TEXT(", ")) : FString();
    FieldHelp->SetText(FText::FromString(Field->Help + TEXT("\nCurrent: ") + Saved + TEXT(" · Default: ") + Field->Default + Choices));
}

void UFactorySettingsWidget::SetStatus(const FString& Text) { StatusText->SetText(FText::FromString(Text)); }
void UFactorySettingsWidget::SetDraft(const FString& Text)
{
    DraftBox->SetText(FText::FromString(Text));
    DraftChanged(DraftBox->GetText());
}
void UFactorySettingsWidget::DraftChanged(const FText& Text)
{
    Candidate.Reset();
    Prior.Reset();
    if (Pending != ERequest::Snapshot) ExpectedRequest = 0;
}

void UFactorySettingsWidget::LoadProfile()
{
    ExpectedRequest = 0;
    Snapshot.Reset();
    CopyPage = 0;
    Current.Reset();
    SetDraft(UFactorySettings::Encode({}));
    FilterChanged(SearchBox->GetText());
    const auto* Service = Settings();
    if (!Service) return;
    if (bLocal || UFactorySettings::CanManageWorld(GetOwningPlayer()))
    {
        FString Error;
        if (Service->ExportProfilePages(GetOwningPlayer(), bLocal, Snapshot, Error)) ReadSnapshot(Snapshot);
        else SetStatus(Error);
    }
    else if (auto* Remote = Transport())
    {
        Pending = ERequest::Snapshot;
        ExpectedRequest = NextSettingsRequest();
        Remote->ServerSnapshot(ExpectedRequest);
    }
    else SetStatus(TEXT("World settings are unavailable from this client."));
}

void UFactorySettingsWidget::ReadSnapshot(const TArray<FString>& Pages)
{
    TMap<FString, FString> Combined;
    for (const auto& Page : Pages)
    {
        TMap<FString, FString> Values;
        FString Error;
        if (!UFactorySettings::Decode(Page, Values, Error)) { SetStatus(Error); return; }
        Combined.Append(MoveTemp(Values));
    }
    Current = MoveTemp(Combined);
    FieldChanged(FieldBox->GetSelectedOption(), ESelectInfo::Direct);
    if (Pages.Num() > 1)
        SetStatus(FString::Printf(TEXT("Current settings span %d pages. Copy pages in sequence and preview each separately."), Pages.Num()));
}

void UFactorySettingsWidget::RemoteResult(int32 Request, const FString& Profile, const FString& Baseline,
    const FString& Status, bool bSuccess, bool bMore)
{
    using FactoryProfileRules::EReply;
    const auto Action = FactoryProfileRules::Reply(ExpectedRequest, Request, Pending, bSuccess, bMore);
    if (Action == EReply::Ignore) return;
    if (Action == EReply::MorePages || Action == EReply::ReadPages)
    {
        Snapshot.Add(Profile);
        if (Action == EReply::MorePages) return;
        ExpectedRequest = 0;
        ReadSnapshot(Snapshot);
        return;
    }
    ExpectedRequest = 0;
    SetStatus(Status);
    Candidate.Reset();
    Prior.Reset();
    if (Action == EReply::Error) return;
    if (Action == EReply::SavePreview)
    {
        Candidate = Profile;
        Prior = Baseline;
        return;
    }
    if (Action == EReply::Reload) LoadProfile();
}

void UFactorySettingsWidget::ChangeField()
{
    const FName Id = SelectedField();
    if (Id.IsNone() || !Current.Contains(Id.ToString())) return;
    TMap<FString, FString> Draft;
    FString Error;
    if (!UFactorySettings::Decode(DraftBox->GetText().ToString(), Draft, Error)) { SetStatus(Error); return; }
    const FString Value = ValueBox->GetText().ToString();
    if (Value.Len() > UFactorySettings::MaxValueLength) { SetStatus(TEXT("Value exceeds the setting limit.")); return; }
    Draft.Add(Id.ToString(), Value);
    const FString Encoded = UFactorySettings::Encode(Draft);
    if (Draft.Num() > UFactorySettings::MaxEntries || Encoded.Len() > UFactorySettings::MaxProfileLength)
    { SetStatus(TEXT("Apply the existing draft first, then stage this field.")); return; }
    SetDraft(Encoded);
    SetStatus(TEXT("Value staged. Preview the draft before applying it."));
}

void UFactorySettingsWidget::ResetField()
{
    const auto* Service = Settings();
    const auto* Field = Service ? Service->Fields().Find(SelectedField()) : nullptr;
    if (!Field) return;
    ValueBox->SetText(FText::FromString(Field->Default));
    ChangeField();
}

void UFactorySettingsWidget::ResetSection()
{
    const auto* Service = Settings();
    const auto* Field = Service ? Service->Fields().Find(SelectedField()) : nullptr;
    if (Field) Reset(&Field->Section);
}

void UFactorySettingsWidget::ResetProfile() { Reset(nullptr); }

void UFactorySettingsWidget::Reset(const FString* Section)
{
    const auto* Service = Settings();
    if (!Service) return;
    TMap<FString, FString> Draft;
    FString Error;
    if (Section && !UFactorySettings::Decode(DraftBox->GetText().ToString(), Draft, Error)) { SetStatus(Error); return; }
    for (const auto& Pair : Service->Fields())
        if (Current.Contains(Pair.Key.ToString()) && (!Section || Pair.Value.Section == *Section))
            Draft.Add(Pair.Key.ToString(), Pair.Value.Default);
    TArray<FString> Pages;
    if (!UFactorySettings::EncodePages(Draft, Pages, Error)) { SetStatus(Error); return; }
    if (Pages.Num() != 1) { SetStatus(TEXT("Defaults span multiple pages. Reset a smaller section or field.")); return; }
    SetDraft(Pages[0]);
    FieldChanged(FieldBox->GetSelectedOption(), ESelectInfo::Direct);
    SetStatus(TEXT("Defaults staged. Preview the draft before applying it."));
}

void UFactorySettingsWidget::Export()
{
    if (Current.IsEmpty()) { SetStatus(TEXT("No current settings are available in this scope.")); return; }
    if (!Snapshot.IsValidIndex(CopyPage)) return;
    FPlatformApplicationMisc::ClipboardCopy(*Snapshot[CopyPage]);
    SetStatus(FString::Printf(TEXT("Copied page %d of %d. Paste before copying the next page."), CopyPage + 1, Snapshot.Num()));
    CopyPage = (CopyPage + 1) % Snapshot.Num();
}

void UFactorySettingsWidget::Preview()
{
    if (ExpectedRequest) return;
    const FString Draft = DraftBox->GetText().ToString();
    if (Draft.Len() > UFactorySettings::MaxProfileLength)
    { SetStatus(TEXT("Draft exceeds the profile limit. Preview a smaller set of changes.")); return; }
    if (auto* Service = Settings(); Service && (bLocal || UFactorySettings::CanManageWorld(GetOwningPlayer())))
    {
        FString Message;
        Service->PreviewProfile(GetOwningPlayer(), bLocal, Draft, Candidate, Prior, Message);
        SetStatus(Message);
    }
    else if (auto* Remote = Transport())
    {
        Pending = ERequest::Preview;
        ExpectedRequest = NextSettingsRequest();
        Remote->ServerPreview(ExpectedRequest, Draft);
    }
}

void UFactorySettingsWidget::Apply()
{
    if (ExpectedRequest) return;
    if (Candidate.IsEmpty()) { SetStatus(TEXT("Preview the current draft before applying it.")); return; }
    if (auto* Service = Settings(); Service && (bLocal || UFactorySettings::CanManageWorld(GetOwningPlayer())))
    {
        FString Result;
        if (Service->ApplyProfile(GetOwningPlayer(), bLocal, Candidate, Prior, Result)) LoadProfile();
        else { Candidate.Reset(); Prior.Reset(); }
        SetStatus(Result);
    }
    else if (auto* Remote = Transport())
    {
        Pending = ERequest::Apply;
        ExpectedRequest = NextSettingsRequest();
        Remote->ServerApply(ExpectedRequest, Candidate, Prior);
    }
}

void UFactorySettingsWidget::Close() { RemoveFromParent(); }
