using UnrealBuildTool;
public class SlipringTarget : TargetRules
{
 public SlipringTarget(TargetInfo target) : base(target)
 {
  Type = TargetType.Game;
  DefaultBuildSettings = BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("Slipring");
 }
}
