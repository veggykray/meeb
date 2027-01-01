using UnrealBuildTool;
public class Slipring : ModuleRules
{
 public Slipring(ReadOnlyTargetRules target) : base(target)
 {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent"});
 }
}
