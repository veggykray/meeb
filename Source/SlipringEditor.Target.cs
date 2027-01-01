using UnrealBuildTool;
public class SlipringEditorTarget : TargetRules
{
 public SlipringEditorTarget(TargetInfo target) : base(target)
 {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("Slipring");
 }
}
