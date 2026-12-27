// У каждого повреждённого кузова своё поле. Оба пути используют одинаковый
// формат пикселей и держат буфер передачи до окончания работы рендера.
#pragma once
class UTexture2D;
class AActor;
class UProceduralMeshComponent;
namespace PosadkaPanels { class Rack; }
namespace PosadkaDamage
{
struct Field;
UTexture2D* CreateTexture();
void Upload(UTexture2D* Texture,const Field& Grid);
void RenderSparks(AActor* Owner,UProceduralMeshComponent*& Mesh,const PosadkaPanels::Rack* Parts);
}
