#pragma once

#include "CoreMinimal.h"
#include "FactoryActorBinding.generated.h"

// Retain the saved object identity through streaming. Resolve never loads a cell,
// matches by location or accepts an actor from another world.
USTRUCT(BlueprintType)
struct FACTORYPARTS_API FFactoryActorBinding
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly) FGuid Id;
    UPROPERTY(SaveGame) FSoftObjectPath ActorPath;
    UPROPERTY(SaveGame) FSoftClassPath ActorClass;

    bool IsBound() const { return Id.IsValid(); }
    bool Bind(const AActor* Actor, UWorld* World);
    AActor* Resolve(UWorld* World, AActor* SavedReference = nullptr) const;
    bool Matches(const AActor* Actor, const UWorld* World) const;
};
