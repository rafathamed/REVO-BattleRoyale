using UnrealBuildTool;
public class RevoBR : ModuleRules {
    public RevoBR(ReadOnlyTargetRules Target) : base(Target) {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "NetCore",
            "HTTP", "Json", "JsonUtilities", "WebSockets", "UMG", "Slate", "SlateCore",
            "AIModule", "NavigationSystem", "ChaosVehicles"
        });
        PrivateDependencyModuleNames.AddRange(new string[] { "AudioMixer" });
    }
}
