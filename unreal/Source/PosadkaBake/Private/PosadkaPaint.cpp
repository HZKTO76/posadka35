// Два стандартных входа модели Clear Coat. В игре редакторский модуль не загружается.
#include "PosadkaPaint.h"

#include "MaterialEditingLibrary.h"
#include "Materials/MaterialExpression.h"
#include "SceneTypes.h"

bool UPosadkaPaint::ConnectCoat(UMaterialExpression* Weight, UMaterialExpression* Roughness)
{
    return Weight && Roughness
        && UMaterialEditingLibrary::ConnectMaterialProperty(Weight, FString(), MP_CustomData0)
        && UMaterialEditingLibrary::ConnectMaterialProperty(Roughness, FString(), MP_CustomData1);
}
