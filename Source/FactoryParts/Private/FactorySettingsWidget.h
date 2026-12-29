#pragma once

#include "Blueprint/UserWidget.h"
#include "FGRemoteCallObject.h"
#include "FactoryProfileRules.h"
#include "FactorySettingsWidget.generated.h"

class UComboBoxString;
class UEditableTextBox;
class UMultiLineEditableTextBox;
class UTextBlock;

UCLASS()
class UFactorySettingsRemote : public UFGRemoteCallObject
{
    GENERATED_BODY()
public:
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UFUNCTION(Client, Reliable) void ClientOpen(const FString& Section);
    UFUNCTION(Server, Reliable) void ServerSnapshot(int32 Request);
    UFUNCTION(Server, Reliable) void ServerPreview(int32 Request, const FString& Profile);
    UFUNCTION(Server, Reliable) void ServerApply(int32 Request, const FString& Profile, const FString& Baseline);
    UFUNCTION(Client, Reliable) void ClientResult(int32 Request, const FString& Profile, const FString& Baseline, const FString& Status, bool bSuccess, bool bMore);
private:
    UPROPERTY(Replicated) bool NetField = false;
};

UCLASS()
class UFactorySettingsWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void InitializeSearch(const FString& Search);
    void RemoteResult(int32 Request, const FString& Profile, const FString& Baseline, const FString& Status, bool bSuccess, bool bMore);
    TSharedRef<SWidget> RebuildWidget() override;
    void NativeConstruct() override;
    void NativeDestruct() override;
    FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    UFUNCTION() void ScopeChanged(FString Selection, ESelectInfo::Type Method);
    UFUNCTION() void FilterChanged(const FText& Text);
    UFUNCTION() void FieldChanged(FString Selection, ESelectInfo::Type Method);
    UFUNCTION() void DraftChanged(const FText& Text);
    UFUNCTION() void ChangeField();
    UFUNCTION() void ResetField();
    UFUNCTION() void ResetSection();
    UFUNCTION() void ResetProfile();
    UFUNCTION() void Export();
    UFUNCTION() void Preview();
    UFUNCTION() void Apply();
    UFUNCTION() void Close();

    void LoadProfile();
    void ReadSnapshot(const TArray<FString>& Pages);
    void SetDraft(const FString& Text);
    void SetStatus(const FString& Text);
    void Reset(const FString* Section);
    class UFactorySettings* Settings() const;
    UFactorySettingsRemote* Transport() const;
    FName SelectedField() const;

    UPROPERTY(Transient) TObjectPtr<UEditableTextBox> SearchBox;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> ScopeBox;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> FieldBox;
    UPROPERTY(Transient) TObjectPtr<UMultiLineEditableTextBox> ValueBox;
    UPROPERTY(Transient) TObjectPtr<UMultiLineEditableTextBox> DraftBox;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FieldHelp;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
    TMap<FString, FName> Options;
    TMap<FString, FString> Current;
    TArray<FString> Snapshot;
    int32 CopyPage = 0;
    FString InitialSearch;
    FString Candidate;
    FString Prior;
    int32 ExpectedRequest = 0;
    using ERequest = FactoryProfileRules::ERequest;
    ERequest Pending = ERequest::Snapshot;
    bool bLocal = true;
    bool bHadCursor = false;
};
