#include "PosadkaCar.h"
#include "PosadkaDebrisWorld.h"
#include "Components/StaticMeshComponent.h"

void APosadkaCar::StepMirrors(const FVector& Position,const PosadkaPanels::Scene& Streets)
{
    FQuat Tip;
    FVector Pivot;
    const auto Placement=ChassisMount(Tip,Pivot);
    const auto Road=RoadRotation().Quaternion();
    const auto Pose=PosadkaPanels::StaticScene::Basis(Road*Placement.GetRotation(),
        Position+Road.RotateVector(Placement.GetLocation()));
    MirrorRig.Step(PosadkaDrive::StepTime,Pose,Bodies.Panels(),Bodies.Grid,Streets,
        Bodies.Damaged() ? &Bodies.Shell() : nullptr,bRackFitted);
}

void APosadkaCar::SyncMirrors()
{
    const auto Axis=[](PosadkaSoft::Vec V){return FVector(V.Z,-V.X,V.Y);};
    for (int32 I=0;I<2;++I)
    {
        auto* Head=MirrorHead[I];
        if (!Head) continue;
        const int S=I ? 1 : -1;
        const auto& M=MirrorRig.Side[I];
        Head->SetHiddenInGame(M.Lost);
        if (M.Lost) continue;
        // Кронштейн закреплён в одной точке поля двери. После разрыва
        // абсолютная поза не наследует перемещение двери, машины или гаража.
        const auto P=M.Render(S,M.Free ? PosadkaSoft::Vec{} : M.Deflection(S,Bodies.Panels(),Bodies.Grid));
        const FQuat Spin=FRotationMatrix::MakeFromXZ(Axis(P.Forward),Axis(P.Up)).ToQuat();
        const FVector Offset=Axis(P.Origin)*100.;
        if (Head->IsUsingAbsoluteLocation()!=bool(M.Free)) Head->SetAbsolute(bool(M.Free),bool(M.Free),false);
        if (M.Free) Head->SetWorldLocationAndRotation(Offset,Spin);
        else Head->SetRelativeLocationAndRotation(Offset,Spin);
    }
}
