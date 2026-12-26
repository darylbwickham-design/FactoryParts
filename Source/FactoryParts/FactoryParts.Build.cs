using UnrealBuildTool;

public class FactoryParts : ModuleRules
{
    public FactoryParts(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "FactoryGame", "SML", "Json", "UMG", "Slate", "SlateCore", "InputCore", "ApplicationCore" });
    }
}
