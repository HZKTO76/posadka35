// Unreal Engine 5.6
using UnrealBuildTool;

public class Posadka35EditorTarget : TargetRules
{
    public Posadka35EditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
        ExtraModuleNames.AddRange(new[] { "Posadka35", "PosadkaBake" });
    }
}
