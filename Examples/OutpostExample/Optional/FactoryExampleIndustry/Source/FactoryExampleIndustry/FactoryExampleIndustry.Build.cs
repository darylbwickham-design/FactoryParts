using UnrealBuildTool;
public class FactoryExampleIndustry : ModuleRules
{
    public FactoryExampleIndustry(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryGame", "SML", "FactoryParts", "FactoryIndustry" });
    }
}
