#include "FactoryItemLibrary.h"
#include "FactoryItemDefinition.h"

namespace FactoryPartsItems
{
    struct FIndex
    {
        TArray<FFactoryItemInfo> Items;
        TMap<FName,int32> Keys;

        void Add(FFactoryItemInfo&& Row)
        {
            const int32 Index = Items.Add(MoveTemp(Row));
            Keys.Add(Items[Index].Id, Index);
            if (!Items[Index].Alias.IsNone()) Keys.Add(Items[Index].Alias, Index);
        }
    };

    const FIndex& Base()
    {
        static const FIndex Catalog = [] {
            FIndex Result;
            for (const auto& D : FactoryItemDefinitions())
            {
                FFactoryItemInfo Row;
                Row.Id = FName(D.Id);
                if (D.Alias) Row.Alias = FName(D.Alias);
                Row.Descriptor = D.Descriptor();
                Row.Title = FText::FromString(D.Title);
                Row.Description = FText::FromString(D.Details);
                Row.Form = D.Form;
                Row.Revision = 1;
                Result.Add(MoveTemp(Row));
            }
            return Result;
        }();
        return Catalog;
    }

    bool IsIdentifier(const FString& S)
    {
        if (S.IsEmpty() || S.Len() > 128 || S.StartsWith(TEXT(".")) || S.EndsWith(TEXT(".")) || S.Contains(TEXT(".."))) return false;
        for (TCHAR C : S)
            if (!((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || (C >= '0' && C <= '9') ||
                  C == '_' || C == '-' || C == '.')) return false;
        return true;
    }

    bool Owns(const FString& Plugin, const UObject* Object)
    {
        const FString Package = Object->GetOutermost()->GetName();
        return Package.Equals(TEXT("/Script/") + Plugin, ESearchCase::IgnoreCase) ||
            Package.StartsWith(TEXT("/") + Plugin + TEXT("/"), ESearchCase::IgnoreCase);
    }

    bool Collect(const TArray<UFactoryItemExtension*>& Extensions, FIndex& Extra, FString& Error)
    {
        Error.Reset();
        TSet<UFactoryItemExtension*> Seen;
        TSet<UClass*> Classes;
        for (auto* Asset : Extensions)
        {
            if (!IsValid(Asset)) { Error = TEXT("Missing item extension"); return false; }
            if (Seen.Contains(Asset)) continue;
            Seen.Add(Asset);
            const FString Plugin = Asset->Plugin.ToString();
            if (!UFactoryItemLibrary::Supports(Asset->ApiMajor, Asset->MinApiMinor, Asset->Schema) ||
                Asset->ContentRevision < 1 || Asset->Items.IsEmpty() || Asset->Plugin.IsNone() ||
                !IsIdentifier(Plugin) || Plugin.Contains(TEXT(".")) || Asset->Plugin == TEXT("FactoryParts") ||
                Asset->Plugin == TEXT("FactoryIndustry") || Asset->Plugin == TEXT("Game") || !Owns(Plugin, Asset))
            {
                Error = TEXT("Invalid item manifest or owner: ") + Asset->GetPathName();
                return false;
            }
            for (const auto& Entry : Asset->Items)
            {
                const FString Id = Entry.Id.ToString();
                UClass* Class = Entry.Descriptor.Get();
                if (!IsIdentifier(Id) || !Id.StartsWith(Plugin + TEXT(".")) ||
                    Base().Keys.Contains(Entry.Id) || Extra.Keys.Contains(Entry.Id) || Classes.Contains(Class))
                {
                    Error = TEXT("Invalid or duplicate item ID or class: ") + Id;
                    return false;
                }
                if (!IsValid(Class) || Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists) ||
                    !Owns(Plugin, Class))
                {
                    Error = TEXT("Missing, abstract or foreign descriptor: ") + Id;
                    return false;
                }
                FFactoryItemInfo Row;
                Row.Id = Entry.Id;
                Row.Descriptor = Class;
                Row.Title = UFGItemDescriptor::GetItemName(Class);
                Row.Description = UFGItemDescriptor::GetItemDescription(Class);
                Row.Form = UFGItemDescriptor::GetForm(Class);
                Row.Revision = Asset->ContentRevision;
                if (Row.Title.IsEmpty() || UFGItemDescriptor::GetStackSize(Class) <= 0 || (Row.Form != EResourceForm::RF_SOLID &&
                    Row.Form != EResourceForm::RF_LIQUID && Row.Form != EResourceForm::RF_GAS))
                {
                    Error = TEXT("Invalid item name, stack size or form: ") + Id;
                    return false;
                }
                Classes.Add(Class);
                Extra.Add(MoveTemp(Row));
            }
        }
        return true;
    }

    const FFactoryItemInfo* Lookup(FName Id, const FIndex& Extra, FString& Error)
    {
        if (const int32* Index = Base().Keys.Find(Id))
        {
            const auto& Row = Base().Items[*Index];
            if (Row.Descriptor && Row.Descriptor->GetDefaultObject<UFactoryItem>()->HasPresentation()) return &Row;
            Error = TEXT("Missing built-in descriptor or artwork: ") + Id.ToString();
            return nullptr;
        }
        if (const int32* Index = Extra.Keys.Find(Id)) return &Extra.Items[*Index];
        Error = TEXT("Unknown item: ") + Id.ToString();
        return nullptr;
    }
}

bool UFactoryItemLibrary::Supports(int32 Major, int32 MinMinor, int32 Schema)
{
    return Schema == 1 && Major == ApiMajor && MinMinor >= 0 && MinMinor <= ApiMinor;
}

bool UFactoryItemLibrary::FindItem(FName Id, FFactoryItemInfo& Item, FString& Error,
    const TArray<UFactoryItemExtension*>& Extensions)
{
    using namespace FactoryPartsItems;
    Item = {};
    FIndex Extra;
    if (!Collect(Extensions, Extra, Error)) return false;
    const auto* Row = Lookup(Id, Extra, Error);
    if (!Row) return false;
    Item = *Row;
    return true;
}

bool UFactoryItemLibrary::SearchItems(const FString& Query, TArray<FFactoryItemInfo>& Items, FString& Error,
    const TArray<UFactoryItemExtension*>& Extensions)
{
    using namespace FactoryPartsItems;
    Items.Reset();
    FIndex Extra;
    if (!Collect(Extensions, Extra, Error)) return false;
    for (const FIndex* Index : {&Base(), static_cast<const FIndex*>(&Extra)})
        for (const auto& Row : Index->Items)
            if (Query.IsEmpty() || Row.Id.ToString().Contains(Query) || Row.Title.ToString().Contains(Query) ||
                Row.Description.ToString().Contains(Query) || Row.Descriptor->GetPathName().Contains(Query) ||
                (!Row.Alias.IsNone() && Row.Alias.ToString().Contains(Query))) Items.Add(Row);
    Items.Sort([](const auto& A, const auto& B){ return A.Id.LexicalLess(B.Id); });
    return true;
}

bool UFactoryItemLibrary::ResolveAmounts(const TArray<FFactoryItemQuantity>& Requests, TArray<FItemAmount>& Amounts,
    FString& Error, const TArray<UFactoryItemExtension*>& Extensions)
{
    using namespace FactoryPartsItems;
    Amounts.Reset();
    FIndex Extra;
    if (!Collect(Extensions, Extra, Error)) return false;
    if (!Requests.Num()) { Error = TEXT("Empty item list"); return false; }
    TArray<FItemAmount> Pending;
    TSet<FName> Seen;
    for (const auto& Request : Requests)
    {
        const auto* Item = Lookup(Request.Id, Extra, Error);
        if (!Item) return false;
        if (Request.Amount <= 0 || Seen.Contains(Item->Id))
        {
            Error = TEXT("Non-positive quantity or duplicate item: ") + Request.Id.ToString();
            return false;
        }
        Seen.Add(Item->Id);
        Pending.Emplace(Item->Descriptor, Request.Amount);
    }
    Amounts = MoveTemp(Pending);
    return true;
}
