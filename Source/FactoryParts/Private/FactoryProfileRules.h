#pragma once

// Independent of the widget and JSON codec so boundary behavior can be checked
// without constructing a player or running an Unreal world.
namespace FactoryProfileRules
{
enum class EPage { Accepted, TooLarge, Invalid };

template<typename TryPage>
constexpr bool VisitRange(int Start, int Count, const TryPage& Write)
{
    const EPage Result = Write(Start, Count);
    if (Result != EPage::TooLarge) return Result == EPage::Accepted;
    if (Count <= 1) return false;
    const int Half = Count / 2;
    return VisitRange(Start, Half, Write) && VisitRange(Start + Half, Count - Half, Write);
}

template<typename TryPage>
constexpr bool VisitPages(int Total, int Limit, const TryPage& Write)
{
    if (Limit <= 0 || Total < 0) return false;
    int Start = 0;
    do
    {
        const int Count = Total - Start < Limit ? Total - Start : Limit;
        if (!VisitRange(Start, Count, Write)) return false;
        Start += Count;
    } while (Start < Total);
    return true;
}

enum class ERequest { Snapshot, Preview, Apply };
enum class EReply { Ignore, Error, MorePages, ReadPages, SavePreview, Reload };

constexpr EReply Reply(int Expected, int Incoming, ERequest Pending, bool Success, bool More)
{
    if (!Expected || Expected != Incoming) return EReply::Ignore;
    if (!Success) return EReply::Error;
    if (Pending == ERequest::Snapshot) return More ? EReply::MorePages : EReply::ReadPages;
    return Pending == ERequest::Preview ? EReply::SavePreview : EReply::Reload;
}

template<typename Char>
constexpr bool FitsCampaignField(const Char* Name, int Length, int Limit)
{
    if (Length <= 0 || Length > Limit) return false;
    for (int Index = 0; Index < Length; ++Index)
        if (Name[Index] == '|' || !Name[Index]) return false;
    return true;
}
}
