using UnrealBuildTool;
public class OutpostExample : ModuleRules {
 public OutpostExample(ReadOnlyTargetRules target) : base(target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","FactoryGame","SML","FactoryParts","FactoryOutpost","Json","JsonUtilities"});
 }
}
