// Оптический центр не должен входить в габарит ни одного из трёх актёров.
// Для тела берём деформированные вершины. Для головы используем занятый
// лицом и волосами объём в локальных координатах, до изменения мимики.
#pragma once
#include "PosadkaStairsStage.h"
#include <cassert>

namespace StairsSight
{
struct Box
{
    using Vec=PosadkaRig::Vec;
    Vec Lo{10,10,10},Hi{-10,-10,-10};
    void Add(Vec P)
    {
        Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
        Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
    }
    float Gap(Vec P) const
    {
        assert(Lo.X<=Hi.X && Lo.Y<=Hi.Y && Lo.Z<=Hi.Z);
        return 100.f*std::max({Lo.X-P.X,P.X-Hi.X,Lo.Y-P.Y,P.Y-Hi.Y,Lo.Z-P.Z,P.Z-Hi.Z});
    }
};

struct Actor
{
    const PosadkaRig::Model& Rig;
    Box Skull;
    explicit Actor(const PosadkaRig::Model& Model):Rig(Model)
    {
        for (int I:{PosadkaRig::Hair,PosadkaRig::Face})
            for (const auto& P:Rig.Parts[I].Rest) Skull.Add(P.P);
    }
    // Общий параллелепипед захватывает и воздух между рукой и торсом.
    // На тесном плане проверяем оболочку каждого треугольника отдельно.
    float Near(const float* B,Box::Vec Eye) const
    {
        const auto& Body=Rig.Parts[PosadkaRig::Body];
        std::vector<Box::Vec> Skin;
        Skin.reserve(Body.Rest.size());
        for (const auto& P:Body.Rest) Skin.push_back(PosadkaRig::Bone(B,P).Point(P.P));
        float D=1.e6f;
        for (std::size_t I=0;I<Body.Index.size();I+=3)
        {
            Box Triangle;
            for (int J=0;J<3;++J) Triangle.Add(Skin[Body.Index[I+J]]);
            D=std::min(D,Triangle.Gap(Eye));
        }
        return D;
    }
    float Gap(const float* B,const PosadkaFirst::Mark& At,PosadkaFirst::Point Eye) const
    {
        Box Bounds;
        for (const auto& P:Rig.Parts[PosadkaRig::Body].Rest)
            Bounds.Add(PosadkaRig::Bone(B,P).Point(P.P));
        Box HeadBox;
        const auto Head=PosadkaFirst::Get(B,4);
        for (float X:{Skull.Lo.X,Skull.Hi.X}) for (float Y:{Skull.Lo.Y,Skull.Hi.Y})
            for (float Z:{Skull.Lo.Z,Skull.Hi.Z}) HeadBox.Add(Head.Point({X,Y,Z}));
        const auto E=PosadkaFirst::Local(At,{float(Eye.X),float(Eye.Y),float(Eye.Z)});
        const float Wide=Bounds.Gap(E);
        return std::min(HeadBox.Gap(E),Wide<40.f ? Near(B,E):Wide);
    }
};
}
