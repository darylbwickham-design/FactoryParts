#include "FactoryExampleSound.h"
#include "FactorySoundPlayback.h"
#include "FactoryWorldPlan.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundBase.h"

namespace
{
FFactorySoundCue SampleCue()
{
    FFactorySoundCue Cue;
    Cue.EventId=TEXT("sample.plate");
    Cue.Variants.Add({TEXT(""),TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/FactorySounds/Audio/ConstructorStop.ConstructorStop")))});
    Cue.CooldownSeconds=2.f;
    return Cue;
}
}

void UFactoryExampleSound::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    Super::DispatchLifecycleEvent(Phase);
    const auto* Plan=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
    if (Phase!=ELifecyclePhase::POST_INITIALIZATION||!Plan||!Plan->HasApplied()||
        !FParse::Param(FCommandLine::Get(),TEXT("OutpostExample"))) return;
    auto* Playback=GetWorld()->GetSubsystem<UFactorySoundPlayback>();
    if (!Playback) return;
    Playback->AddCue(SampleCue());
}

FString UFactoryExampleSound::VerifyCueRegistration()
{
    auto* World=NewObject<UWorld>();
    auto* Playback=NewObject<UFactorySoundPlayback>(World);
    auto Cue=SampleCue();
    if (!Cue.Variants[0].Sound.LoadSynchronous() || !Playback->AddCue(Cue) || Playback->AddCue(Cue))
        return TEXT("Cue publication, asset load or duplicate check failed");
    Cue.EventId=TEXT("sample.invalid");
    const FFactorySoundVariant Duplicate=Cue.Variants[0];
    Cue.Variants.Add(Duplicate);
    if (Playback->AddCue(Cue)) return TEXT("A duplicate locale was accepted");
    return TEXT("Cue assets, registration and locale validation passed");
}
IMPLEMENT_MODULE(FDefaultModuleImpl,FactoryExampleSound)
