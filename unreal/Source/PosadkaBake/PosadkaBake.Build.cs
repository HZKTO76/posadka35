// Импорт моделей нужен только при подготовке проекта в редакторе.
using UnrealBuildTool;

public class PosadkaBake : ModuleRules
{
    public PosadkaBake(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Единый справочник геометрии PosadkaCabin.h, без линковки с игровым модулем.
        PrivateIncludePathModuleNames.Add("Posadka35");
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "AssetRegistry", "PhysicsCore",
            "MeshDescription", "StaticMeshDescription", "MaterialEditor"
        });
    }
}
