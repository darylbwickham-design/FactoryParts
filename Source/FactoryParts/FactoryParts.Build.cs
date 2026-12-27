using UnrealBuildTool;

public class FactoryParts : ModuleRules
{
    public FactoryParts(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryGame" });
        PrivateDependencyModuleNames.AddRange(new[] { "SML", "Json", "UMG", "Slate", "SlateCore", "InputCore", "ApplicationCore" });
    }
}
