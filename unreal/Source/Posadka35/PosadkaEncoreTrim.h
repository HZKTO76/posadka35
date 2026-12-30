// Вторая секция пелерины. Провода между двумя костями и бубенец на скобе.
// Кинематика по времени кадра позволяет начать дубль заново без накопленной фазы.
#pragma once
#include "PosadkaEncoreCape.h"
#include "PosadkaEncoreHead.h"
#include "PosadkaEncorePose.h"

namespace PosadkaEncore
{
struct Trimmings
{
    PosadkaStory::Handset::Mesh Bind;
    std::size_t WireCount;

    Trimmings()
    {
        CapeDetail::Shape Parts;
        for (int S:{-1,1}) Crown::Cable(Parts.M,S);
        Crown::Normals(Parts.M);
        WireCount=Parts.M.Vertices.size();
        Parts.Bell({17.18,0,142.46});
        Bind=std::move(Parts.M);
    }
};
inline const Trimmings& TrimRest()
{
    static const Trimmings Parts;
    return Parts;
}

// После кивка ось на скобе допускает боковое качание. Плечо подвеса 2 см.
inline double Swing(double T)
{
    const double Dt=T-PosadkaStory::Encore::Ring;
    if (Dt<0.) return -.25*CapeDetail::Ease((Dt+.15)/.15);
    return -.25*std::exp(-4.9*Dt)*(std::cos(21.6*Dt)+4.9/21.6*std::sin(21.6*Dt));
}

inline PosadkaStory::Handset::Mesh Trim(const float* Bones,double Time)
{
    using PosadkaRig::Vec;
    const auto Chest=Get(Bones,2),Head=Get(Bones,4);
    const auto X=Chest.Rotate({1,0,0}),Y=Chest.Rotate({0,1,0}),Z=Chest.Rotate({0,0,1});
    const auto From=Chest.Point({0,0,0});
    const auto& Source=TrimRest();
    auto Result=Source.Bind;
    const double Angle=Swing(Time);
    const float C=float(std::cos(Angle)),S=float(std::sin(Angle));
    for (std::size_t I=0;I<Result.Vertices.size();++I)
    {
        auto& V=Result.Vertices[I];
        if (I<Source.WireCount)
        {
            const float W=float(CapeDetail::Ease((V.Position[2]-152.)/8.16));
            auto Pin=[&](float* P,bool Position)
            {
                const Vec Original{P[0],P[1],P[2]},Local{-P[1],P[2],P[0]};
                const Vec Delta=Position ? (Head.Point(Local*.01f)+From*(-1.f))*100.f:Head.Rotate(Local);
                const Vec Moved=Vec{X.Dot(Delta),Y.Dot(Delta),Z.Dot(Delta)}.UE();
                Vec Q=Original*(1.f-W)+Moved*W;
                if (!Position) Q=Q.Unit();
                P[0]=Q.X; P[1]=Q.Y; P[2]=Q.Z;
            };
            Pin(V.Position,true);
            Pin(V.Normal,false);
        }
        else
        {
            auto Turn=[&](float* P,float Anchor)
            {
                const float Side=P[1],Up=P[2]-Anchor;
                P[1]=Side*C-Up*S;
                P[2]=Anchor+Up*C+Side*S;
            };
            Turn(V.Position,144.49f);
            Turn(V.Normal,0.f);
        }
    }
    return Result;
}
}
