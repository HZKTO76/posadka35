// Модуль игры не зависит от редактора и конкретной видеокарты.
using UnrealBuildTool;

public class Posadka35 : ModuleRules
{
    public Posadka35(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "PhysicsCore", "Json" });
        PrivateDependencyModuleNames.AddRange(new[] { "RHI", "RenderCore", "ProceduralMeshComponent", "Slate", "SlateCore" });
    }
}
