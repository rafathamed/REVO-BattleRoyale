using UnrealBuildTool;

public class RevoBRServerTarget : TargetRules
{
    public RevoBRServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("RevoBR");
    }
}
