#include "FactoryPartCatalogue.h"

bool UFactoryPartCatalogue::FindPart(const TArray<UFactoryPartCatalogue*>& Catalogues, FName Id,
                                     FName Variant, FFactoryPart& Part, FText& Failure)
{
    Part = {};
    Failure = FText::GetEmpty();
    const FFactoryPart* Match = nullptr;
    for (const UFactoryPartCatalogue* Catalogue : Catalogues)
    {
        if (!IsValid(Catalogue) || Catalogue->SchemaVersion != 1)
        {
            Failure = NSLOCTEXT("FactoryParts", "BadCatalogue", "Invalid or unsupported part catalogue.");
            return false;
        }
        for (const FFactoryPart& Entry : Catalogue->Parts)
        {
            if (Entry.Id != Id || Entry.Variant != Variant)
            {
                continue;
            }
            if (Match && Match != &Entry)
            {
                Failure = NSLOCTEXT("FactoryParts", "DuplicatePart", "More than one catalogue defines this part variant.");
                return false;
            }
            Match = &Entry;
        }
    }
    if (!Match || Match->Asset.IsNull())
    {
        Failure = NSLOCTEXT("FactoryParts", "MissingPart", "This part variant has no asset.");
        return false;
    }
    Part = *Match;
    return true;
}
