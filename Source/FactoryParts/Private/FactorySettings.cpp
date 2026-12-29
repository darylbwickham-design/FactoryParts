#include "FactorySettings.h"
#include "FactoryProfileRules.h"
#include "FactorySettingsWidget.h"
#include "FactoryWorldPlan.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Dom/JsonObject.h"
#include "FGPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"
#include "Registry/RemoteCallObjectRegistry.h"
#include "Serialization/JsonSerializer.h"

bool UFactorySettings::Add(FFactorySetting Field)
{
    if (Field.Id.IsNone() || Field.Id.ToString().Len() > 128 || Field.Section.IsEmpty() || Field.Label.IsEmpty() || !Field.Read ||
        !Field.Write || (!Field.Restore && !Field.CaptureUndo) ||
        (Field.Type == EFactorySettingType::Structured && !Field.Normalize) ||
        Bindings.Contains(Field.Id)) return false;
    Bindings.Add(Field.Id, MoveTemp(Field));
    return true;
}

void UFactorySettings::AddStartupSelection()
{
    FFactorySetting Field;
    Field.Id = TEXT("FactoryParts.Startup.Campaign");
    Field.Section = TEXT("Startup");
    Field.Label = TEXT("Campaign for next start");
    Field.Help = TEXT("Restart in a matching isolated save profile. A private launch flag takes precedence.");
    Field.Default = TEXT("Vanilla");
    Field.Scope = EFactorySettingScope::NextStart;
    Field.Type = EFactorySettingType::Choice;
    Field.Choices = [this]
    {
        const auto* Plan = GetWorld()->GetSubsystem<UFactoryWorldPlan>();
        return Plan ? Plan->CampaignOptions() : TArray<FString>{TEXT("Vanilla")};
    };
    Field.Validate = [this](const FString& Value, FString& Error)
    {
        const auto* Plan = GetWorld()->GetSubsystem<UFactoryWorldPlan>();
        if (!Plan) { Error = TEXT("The provider catalogue is unavailable."); return false; }
        return Plan->CheckSelection(Value.Equals(TEXT("Vanilla")) ? NAME_None : FName(*Value, FNAME_Find), Error);
    };
    Field.Read = []
    {
        FString Value = TEXT("Vanilla");
        if (GConfig) GConfig->GetString(TEXT("FactoryParts.Startup"), TEXT("Campaign"), Value, GGameIni);
        return Value;
    };
    Field.Write = [](const FString& Value, FString& Error)
    {
        if (!GConfig) { Error = TEXT("The startup configuration is unavailable."); return false; }
        GConfig->SetString(TEXT("FactoryParts.Startup"), TEXT("Campaign"), *Value, GGameIni);
        GConfig->Flush(false, GGameIni);
        return true;
    };
    Field.Restore = [Write = Field.Write](const FString& Value) { FString Error; Write(Value, Error); };
    Add(MoveTemp(Field));
}

bool UFactorySettings::CanManageWorld(const APlayerController* Player)
{
    const auto* State = Player ? Player->GetPlayerState<AFGPlayerState>() : nullptr;
    return Player && Player->HasAuthority() && (Player->IsLocalController() || (State && State->IsServerAdmin()));
}

bool UFactorySettings::Authorize(const APlayerController* Player, bool bLocal, FString& Error) const
{
    if (IsValid(Player) && Player->GetWorld() == GetWorld() &&
        (bLocal ? Player->IsLocalController() : CanManageWorld(Player))) return true;
    Error = bLocal ? TEXT("Only the local player can edit this profile.") :
        TEXT("World and next-start settings require the host or a server administrator.");
    return false;
}

bool UFactorySettings::Decode(const FString& Profile, TMap<FString, FString>& Values, FString& Error)
{
    TSharedPtr<FJsonObject> Root;
    if (Profile.Len() > MaxProfileLength)
    {
        Error = FString::Printf(TEXT("A settings profile can contain up to %d characters."), MaxProfileLength);
        return false;
    }
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Profile), Root) ||
        !Root || Root->Values.Num() != 2 || !Root->HasTypedField<EJson::Number>(TEXT("version")) ||
        Root->GetNumberField(TEXT("version")) != 1 || !Root->HasTypedField<EJson::Array>(TEXT("settings")))
    {
        Error = TEXT("Expected a Factory settings JSON profile with version 1 and a settings array.");
        return false;
    }
    const auto& Entries = Root->GetArrayField(TEXT("settings"));
    TMap<FString, FString> Draft;
    if (Entries.Num() > MaxEntries)
    {
        Error = TEXT("A profile can contain up to 128 settings.");
        return false;
    }
    for (const auto& Entry : Entries)
    {
        const TSharedPtr<FJsonObject>* Item = nullptr;
        FString Id, Value;
        if (!Entry || !Entry->TryGetObject(Item) || !Item || !*Item || (*Item)->Values.Num() != 2 ||
            !(*Item)->HasTypedField<EJson::String>(TEXT("id")) || !(*Item)->HasTypedField<EJson::String>(TEXT("value")) ||
            !(*Item)->TryGetStringField(TEXT("id"), Id) || !(*Item)->TryGetStringField(TEXT("value"), Value) ||
            Id.IsEmpty() || Id.Len() > 128 || Value.Len() > MaxValueLength || Draft.Contains(Id))
        {
            Error = FString::Printf(TEXT("Malformed or duplicate setting %s."), *Id);
            return false;
        }
        Draft.Add(Id, Value);
    }
    Values = MoveTemp(Draft);
    return true;
}

FString UFactorySettings::Encode(const TMap<FString, FString>& Values)
{
    TArray<FString> Keys;
    Values.GetKeys(Keys);
    Keys.Sort();
    FString Profile;
    auto Writer = TJsonWriterFactory<>::Create(&Profile);
    Writer->WriteObjectStart();
    Writer->WriteValue(TEXT("version"), 1);
    Writer->WriteArrayStart(TEXT("settings"));
    for (const auto& Id : Keys)
    {
        Writer->WriteObjectStart();
        Writer->WriteValue(TEXT("id"), Id);
        Writer->WriteValue(TEXT("value"), Values.FindChecked(Id));
        Writer->WriteObjectEnd();
    }
    Writer->WriteArrayEnd();
    Writer->WriteObjectEnd();
    Writer->Close();
    return Profile;
}

bool UFactorySettings::EncodePages(const TMap<FString, FString>& Values, TArray<FString>& Pages, FString& Error)
{
    Pages.Reset();
    Error.Reset();
    TArray<FString> Keys;
    Values.GetKeys(Keys);
    Keys.Sort();
    TArray<FString> Result;
    TMap<FString, FString> Page;
    // Split by the actual escaped JSON size. Never split a setting across pages.
    using FactoryProfileRules::EPage;
    const auto AppendRange = [&](int32 Start, int32 Count) -> EPage
    {
        Page.Reset();
        for (int32 Index = Start; Index < Start + Count; ++Index)
        {
            const auto& Id = Keys[Index];
            const auto& Value = Values.FindChecked(Id);
            if (Id.IsEmpty() || Id.Len() > 128 || Value.Len() > MaxValueLength)
            {
                Error = FString::Printf(TEXT("Setting %s exceeds its ID or value limit."), *Id);
                return EPage::Invalid;
            }
            Page.Add(Id, Value);
        }
        FString Profile = Encode(Page);
        if (Profile.Len() <= MaxProfileLength)
        {
            Result.Add(MoveTemp(Profile));
            return EPage::Accepted;
        }
        if (Count <= 1)
        {
            Error = FString::Printf(TEXT("Setting %s exceeds the encoded profile limit."), *Keys[Start]);
            return EPage::Invalid;
        }
        return EPage::TooLarge;
    };
    if (!FactoryProfileRules::VisitPages(Keys.Num(), MaxEntries, AppendRange)) return false;
    Pages = MoveTemp(Result);
    return true;
}

bool UFactorySettings::ExportProfilePages(APlayerController* Player, bool bLocal, TArray<FString>& Pages, FString& Error) const
{
    Pages.Reset();
    if (!Authorize(Player, bLocal, Error)) return false;
    TMap<FString, FString> Values;
    for (const auto& Pair : Bindings)
        if ((Pair.Value.Scope == EFactorySettingScope::Local) == bLocal)
            Values.Add(Pair.Key.ToString(), Pair.Value.Read());
    return EncodePages(Values, Pages, Error);
}

FString UFactorySettings::ExportProfile(APlayerController* Player, bool bLocal) const
{
    TArray<FString> Pages;
    FString Error;
    if (!ExportProfilePages(Player, bLocal, Pages, Error)) return {};
    if (Pages.Num() == 1) return MoveTemp(Pages[0]);
    UE_LOG(LogTemp, Warning, TEXT("Factory settings span %d pages. Use ExportProfilePages."), Pages.Num());
    return {};
}

bool UFactorySettings::Inspect(bool bLocal, const FString& Profile, TMap<FString, FString>& Proposed,
    TMap<FString, FString>& Prior, FString& Result) const
{
    if (!Decode(Profile, Proposed, Result)) return false;
    TArray<FString> Keys, Changes;
    Proposed.GetKeys(Keys);
    Keys.Sort();
    TSet<FName> Seen;
    for (const auto& Key : Keys)
    {
        const FName Id(*Key, FNAME_Find);
        const auto* Field = Bindings.Find(Id);
        if (!Field || Seen.Contains(Id) || (Field->Scope == EFactorySettingScope::Local) != bLocal)
        {
            Result = FString::Printf(TEXT("%s is unknown, duplicated or in a different profile scope."), *Key);
            return false;
        }
        Seen.Add(Id);
        FString& Value = Proposed.FindChecked(Key);
        const FString Current = Field->Read();
        if (Current.Len() > MaxValueLength)
        {
            Result = Key + TEXT(" exceeds the saved value limit.");
            return false;
        }
        Prior.Add(Key, Current);
        Value.TrimStartAndEndInline();
        if (Field->Type == EFactorySettingType::Toggle)
        {
            Value.ToLowerInline();
            if (Value != TEXT("true") && Value != TEXT("false"))
            {
                Result = Key + TEXT(" expects true or false.");
                return false;
            }
        }
        else if (Field->Type == EFactorySettingType::Number)
        {
            double Parsed = 0;
            if (!LexTryParseString(Parsed, *Value) || !FMath::IsFinite(Parsed) ||
                Parsed < Field->Minimum || Parsed > Field->Maximum)
            {
                Result = FString::Printf(TEXT("%s expects a number from %g to %g."), *Key, Field->Minimum, Field->Maximum);
                return false;
            }
            Value = FString::SanitizeFloat(Parsed);
        }
        else if (Field->Type == EFactorySettingType::Choice)
        {
            const auto Choices = Field->Choices ? Field->Choices() : TArray<FString>();
            const auto* Choice = Choices.FindByPredicate([&](const FString& Candidate) { return Candidate.Equals(Value); });
            if (!Choice)
            {
                Result = Key + TEXT(" expects one of: ") + FString::Join(Choices, TEXT(", "));
                return false;
            }
            Value = *Choice;
        }
        FString Reason;
        if (Field->Normalize && !Field->Normalize(Value, Reason))
        {
            Result = Key + TEXT(" — ") + Reason;
            return false;
        }
        if (Value.Len() > MaxValueLength)
        {
            Result = FString::Printf(TEXT("%s can contain up to %d characters."), *Key, MaxValueLength);
            return false;
        }
        if (Current == Value) continue;
        if (Field->Validate && !Field->Validate(Value, Reason))
        {
            Result = Key + TEXT(" — ") + Reason;
            return false;
        }
        if (Field->Type == EFactorySettingType::Structured)
            Changes.Add(Field->Label + TEXT(" has validated changes."));
        else
            Changes.Add(FString::Printf(TEXT("%s: %s → %s%s"), *Field->Label, *Current, *Value,
                Field->Scope == EFactorySettingScope::NextStart ? TEXT(" (next start)") : TEXT("")));
    }
    Result = Changes.IsEmpty() ? TEXT("No changes.") : FString::Join(Changes, TEXT("\n"));
    return true;
}

bool UFactorySettings::PreviewProfile(APlayerController* Player, bool bLocal, const FString& Profile,
    FString& CanonicalProfile, FString& Baseline, FString& Result) const
{
    CanonicalProfile.Reset();
    Baseline.Reset();
    TMap<FString, FString> Proposed, Prior;
    if (!Authorize(Player, bLocal, Result) || !Inspect(bLocal, Profile, Proposed, Prior, Result)) return false;
    CanonicalProfile = Encode(Proposed);
    Baseline = Encode(Prior);
    if (CanonicalProfile.Len() > MaxProfileLength || Baseline.Len() > MaxProfileLength)
    {
        CanonicalProfile.Reset();
        Baseline.Reset();
        Result = TEXT("The serialized settings exceed the profile limit. Preview a smaller set of changes.");
        return false;
    }
    return true;
}

bool UFactorySettings::ApplyProfile(APlayerController* Player, bool bLocal, const FString& Profile,
    const FString& Baseline, FString& Result)
{
    FString Canonical, CurrentBaseline;
    if (!PreviewProfile(Player, bLocal, Profile, Canonical, CurrentBaseline, Result)) return false;
    if (Baseline != CurrentBaseline || Profile != Canonical)
    {
        Result = TEXT("The draft or its current values changed. Preview again.");
        return false;
    }
    TMap<FString, FString> Proposed, Prior;
    if (!Decode(Canonical, Proposed, Result) || !Decode(CurrentBaseline, Prior, Result)) return false;
    TArray<FString> Keys;
    TArray<TFunction<void()>> Undo;
    TArray<const FFactorySetting*> Committed;
    Proposed.GetKeys(Keys);
    Keys.Sort();
    for (const auto& Key : Keys)
    {
        const auto& Value = Proposed.FindChecked(Key);
        if (Value == Prior.FindChecked(Key)) continue;
        const auto& Field = Bindings.FindChecked(FName(*Key, FNAME_Find));
        if (Field.CaptureUndo)
        {
            auto Restore = Field.CaptureUndo();
            if (!Restore)
            {
                for (int32 Index = Undo.Num() - 1; Index >= 0; --Index) Undo[Index]();
                Result = Key + TEXT(" could not capture its prior state. Transaction rolled back.");
                return false;
            }
            Undo.Add(MoveTemp(Restore));
        }
        else
            Undo.Add([Binding = &Field, Previous = Prior.FindChecked(Key)] { Binding->Restore(Previous); });
        if (Field.Write(Value, Result))
        {
            if (Field.NotifyCommitted) Committed.Add(&Field);
            continue;
        }
        for (int32 Index = Undo.Num() - 1; Index >= 0; --Index)
            if (Undo[Index]) Undo[Index]();
        Result = Key + TEXT(" — transaction rolled back. ") + Result;
        return false;
    }
    for (const auto* Field : Committed) Field->NotifyCommitted();
    Result = TEXT("Settings applied. Next-start changes use the matching profile after restart.");
    return true;
}

FFactorySetting UFactorySettings::StartupToggle(FName Id, const FString& Section, const FString& Label,
    const FString& Help, const FString& IniSection, const FString& Key, bool Default)
{
    FFactorySetting Field;
    Field.Id = Id;
    Field.Section = Section;
    Field.Label = Label;
    Field.Help = Help;
    Field.Default = Default ? TEXT("true") : TEXT("false");
    Field.Scope = EFactorySettingScope::NextStart;
    Field.Read = [IniSection, Key, Default]
    {
        bool Value = Default;
        if (GConfig) GConfig->GetBool(*IniSection, *Key, Value, GGameIni);
        return Value ? FString(TEXT("true")) : FString(TEXT("false"));
    };
    Field.Write = [IniSection, Key](const FString& Value, FString& Error)
    {
        if (!GConfig) { Error = TEXT("The startup configuration is unavailable."); return false; }
        GConfig->SetBool(*IniSection, *Key, Value == TEXT("true"), GGameIni);
        GConfig->Flush(false, GGameIni);
        return true;
    };
    Field.Restore = [Write = Field.Write](const FString& Prior) { FString Error; Write(Prior, Error); };
    return Field;
}
