// No Unreal dependencies. MSVC /std:c++20 /Zs performs these compile-time tests.
#include "../Source/FactoryParts/Private/FactoryProfileRules.h"

namespace
{
using namespace FactoryProfileRules;
constexpr bool CheckPages(int Total, int Cost, int ExpectedPages)
{
    int Seen = 0, Pages = 0;
    const bool Ok = VisitPages(Total, 128, [&](int Start, int Count)
    {
        if (Start != Seen || Count > 128) return EPage::Invalid;
        if (Count * Cost + 50 > 24000) return EPage::TooLarge;
        Seen += Count;
        ++Pages;
        return EPage::Accepted;
    });
    return Ok && Seen == Total && Pages == ExpectedPages;
}
static_assert(CheckPages(0, 0, 1));
static_assert(CheckPages(128, 30, 1));
static_assert(CheckPages(129, 30, 2));
static_assert(CheckPages(2, 12000, 2));
static_assert(CheckPages(257, 6000, 129));
static_assert(!CheckPages(1, 24000, 1));
static_assert(!VisitPages(5, 128, [](int, int) { return EPage::Invalid; }));
static_assert(Reply(1, 1, ERequest::Apply, false, false) == EReply::Error);
static_assert(Reply(1, 1, ERequest::Apply, true, false) == EReply::Reload);
static_assert(Reply(1, 1, ERequest::Preview, true, false) == EReply::SavePreview);
static_assert(Reply(1, 1, ERequest::Snapshot, true, true) == EReply::MorePages);
static_assert(Reply(1, 1, ERequest::Snapshot, true, false) == EReply::ReadPages);
static_assert(Reply(0, 0, ERequest::Apply, true, false) == EReply::Ignore);
static_assert(Reply(2, 1, ERequest::Apply, true, false) == EReply::Ignore);
constexpr bool CheckName(int Length)
{
    wchar_t Name[129] = {};
    for (auto& C : Name) C = L'a';
    return FitsCampaignField(Name, Length, 96);
}
static_assert(CheckName(96) && !CheckName(97) && !CheckName(128) && !CheckName(129));
static_assert(!FitsCampaignField(L"x|y", 3, 96) && !FitsCampaignField(L"", 0, 96));
}
