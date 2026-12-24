using UnrealBuildTool;
public class FactoryExampleDiscovery : ModuleRules
{
    public FactoryExampleDiscovery(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryGame", "SML", "FactoryParts", "FactoryAnomalies" });
    }
}
