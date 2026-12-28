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
// CPU-буфер служит всем панелям одной машины последовательно. Текстуры
// удерживают UPROPERTY полей машины. true означает новую привязку к MID.
struct PanelCache
{
    unsigned Revision=0;
    bool Frozen=false;
    bool Sync(int I,const PosadkaPanels::Rack& Rack,const Field& Shared,Field& Buffer,
              bool Changed,UTexture2D*& Texture);
};
UTexture2D* CreateTexture();
void Upload(UTexture2D* Texture,const Field& Grid);
void RenderClips(AActor* Owner,UProceduralMeshComponent*& Mesh,unsigned& Uploaded,const PosadkaPanels::Rack* Parts);
void RenderSparks(AActor* Owner,UProceduralMeshComponent*& Mesh,const PosadkaPanels::Rack* Parts);
}
