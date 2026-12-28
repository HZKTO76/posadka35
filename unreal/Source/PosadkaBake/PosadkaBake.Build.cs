// Импорт моделей нужен только при подготовке проекта в редакторе.
using UnrealBuildTool;

public class PosadkaBake : ModuleRules
{
    public PosadkaBake(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // UPosadkaPanelData принадлежит игровому модулю и сохраняется с мешем.
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "Posadka35", "AssetRegistry", "PhysicsCore",
            "MeshDescription", "StaticMeshDescription", "MaterialEditor"
        });
    }
}
