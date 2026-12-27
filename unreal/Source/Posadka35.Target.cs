// Unreal Engine 5.6
using UnrealBuildTool;

public class Posadka35Target : TargetRules
{
    public Posadka35Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
        ExtraModuleNames.AddRange(new[] { "Posadka35" });
    }
}
