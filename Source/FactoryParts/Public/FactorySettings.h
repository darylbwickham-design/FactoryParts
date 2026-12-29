#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FactorySettings.generated.h"

class APlayerController;

enum class EFactorySettingScope : uint8 { Local, World, NextStart };
enum class EFactorySettingType : uint8 { Toggle, Number, Choice, Structured };

struct FACTORYPARTS_API FFactorySetting
{
    FName Id;
    FString Section;
    FString Label;
    FString Help;
    FString Default;
    EFactorySettingScope Scope = EFactorySettingScope::World;
    EFactorySettingType Type = EFactorySettingType::Toggle;
    double Minimum = 0.0;
    double Maximum = 1.0;
    TFunction<TArray<FString>()> Choices;
    TFunction<FString()> Read;
    TFunction<bool(FString&, FString&)> Normalize;
    TFunction<bool(const FString&, FString&)> Validate;
    TFunction<bool(const FString&, FString&)> Write;
    // A world binding must restore its exact prior value even during transaction rollback.
    TFunction<void(const FString&)> Restore;
    TFunction<TFunction<void()>()> CaptureUndo;
    TFunction<void()> NotifyCommitted;
};

UCLASS()
class FACTORYPARTS_API UFactorySettings final : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    static constexpr int32 MaxProfileLength = 24000;
    static constexpr int32 MaxValueLength = 16384;
    static constexpr int32 MaxEntries = 128;
    bool Add(FFactorySetting Field);
    const TMap<FName, FFactorySetting>& Fields() const { return Bindings; }

    static bool CanManageWorld(const APlayerController* Player);
    static void Open(APlayerController* Player, const FString& InitialSearch = {});
    static void RegisterTransport(UGameInstance* GameInstance);
    void AddStartupSelection();

    UFUNCTION(BlueprintCallable, Category="Factory settings")
    FString ExportProfile(APlayerController* Player, bool bLocal) const;

    // Each page is a complete version 1 partial profile, suitable for separate preview.
    UFUNCTION(BlueprintCallable, Category="Factory settings")
    bool ExportProfilePages(APlayerController* Player, bool bLocal, TArray<FString>& Pages, FString& Error) const;

    UFUNCTION(BlueprintCallable, Category="Factory settings")
    bool PreviewProfile(APlayerController* Player, bool bLocal, const FString& Profile,
        FString& CanonicalProfile, FString& Baseline, FString& Result) const;

    UFUNCTION(BlueprintCallable, Category="Factory settings")
    bool ApplyProfile(APlayerController* Player, bool bLocal, const FString& Profile,
        const FString& Baseline, FString& Result);

    static bool Decode(const FString& Profile, TMap<FString, FString>& Values, FString& Error);
    static FString Encode(const TMap<FString, FString>& Values);
    static bool EncodePages(const TMap<FString, FString>& Values, TArray<FString>& Pages, FString& Error);
    static FFactorySetting StartupToggle(FName Id, const FString& Section, const FString& Label,
        const FString& Help, const FString& IniSection, const FString& Key, bool Default);

private:
    bool Authorize(const APlayerController* Player, bool bLocal, FString& Error) const;
    bool Inspect(bool bLocal, const FString& Profile, TMap<FString, FString>& Proposed,
        TMap<FString, FString>& Prior, FString& Result) const;
    TMap<FName, FFactorySetting> Bindings;
};
