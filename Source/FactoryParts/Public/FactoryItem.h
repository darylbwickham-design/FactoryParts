#pragma once

#include "CoreMinimal.h"
#include "Resources/FGItemDescriptor.h"
#include "FactoryItem.generated.h"

struct FFactoryItemDefinition;

// Recipe classes use the concrete, exported subclasses in FactoryItems.h.
UCLASS(Abstract, BlueprintType, NotBlueprintable)
class FACTORYPARTS_API UFactoryItem : public UFGItemDescriptor
{
    GENERATED_BODY()

protected:
    void InitializeItem(const FFactoryItemDefinition& Definition);

public:
    bool HasPresentation() const;
};
