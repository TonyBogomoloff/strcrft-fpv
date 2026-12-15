using UnrealBuildTool;
public class StarcraftPOVEditorTarget : TargetRules {
 public StarcraftPOVEditorTarget(TargetInfo Target) : base(Target) {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.Latest;
  IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
  ExtraModuleNames.Add("StarcraftPOV");
 }
}
