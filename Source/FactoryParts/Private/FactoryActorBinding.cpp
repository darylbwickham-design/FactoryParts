#include "FactoryActorBinding.h"
#include "GameFramework/Actor.h"

bool FFactoryActorBinding::Matches(const AActor* Actor, const UWorld* World) const
{
    return IsBound() && World && IsValid(Actor) && Actor->GetWorld() == World &&
        ActorPath == FSoftObjectPath(Actor) && ActorClass == FSoftClassPath(Actor->GetClass());
}

bool FFactoryActorBinding::Bind(const AActor* Actor, UWorld* World)
{
    if (IsBound()) return Matches(Actor, World);
    if (!World || !IsValid(Actor) || Actor->GetWorld() != World || Actor->IsActorBeingDestroyed()) return false;
    ActorPath = FSoftObjectPath(Actor);
    ActorClass = FSoftClassPath(Actor->GetClass());
    Id = FGuid::NewGuid();
    return true;
}

AActor* FFactoryActorBinding::Resolve(UWorld* World, AActor* SavedReference) const
{
    if (!World || !IsBound()) return nullptr;
    if (IsValid(SavedReference)) return Matches(SavedReference, World) ? SavedReference : nullptr;
    auto* Loaded = Cast<AActor>(ActorPath.ResolveObject());
    return Matches(Loaded, World) ? Loaded : nullptr;
}
