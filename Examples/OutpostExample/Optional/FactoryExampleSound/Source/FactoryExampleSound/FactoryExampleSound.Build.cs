using UnrealBuildTool;
public class FactoryExampleSound : ModuleRules
{
    public FactoryExampleSound(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryGame", "SML", "FactoryParts", "FactorySounds" });
    }
}
