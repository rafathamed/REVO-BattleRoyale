using UnrealBuildTool;

public class RevoBREditorTarget : TargetRules
{
    public RevoBREditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("RevoBR");
    }
}
