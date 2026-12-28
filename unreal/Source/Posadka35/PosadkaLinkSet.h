// Позы в сантиметрах кузова. Исключаем вращение диска и общее движение машины.
#pragma once
#include "PosadkaHalfshaft.h"

namespace PosadkaHalfshaft
{
struct Pose
{
    bool Fitted=false;
    Frame Hub{};
    Vec ShaftShift{},HoseShift{};

    bool Same(const Pose& B) const
    {
        if (!Fitted || !B.Fitted) return Fitted==B.Fitted;
        // Допуски 0,05 мм на точках крепления и около 0,01° на базисе.
        const auto Near=[](Vec A,Vec D,double Tol=.005)
        {
            const auto V=A-D;
            return V.Dot(V)<Tol*Tol;
        };
        return Near(Hub.Origin,B.Hub.Origin) && Near(ShaftShift,B.ShaftShift) && Near(HoseShift,B.HoseShift) &&
            Near(Hub.X,B.Hub.X,.00015) && Near(Hub.Y,B.Hub.Y,.00015) && Near(Hub.Z,B.Hub.Z,.00015);
    }
};

struct LinkSet
{
    int Model=-1;
    unsigned Mask=0;
    std::array<Mesh,4> Parts;
    std::array<Pose,4> Last{};

    bool Update(int Id,const std::array<Pose,4>& Input)
    {
        bool Changed=false;
        for (int I=0;I<4;++I)
        {
            const auto& P=Input[I];
            if (Id==Model && Last[I].Same(P)) continue;
            const unsigned Bit=1u<<I;
            Changed|=(Mask&Bit)!=0;
            Mask&=~Bit;
            if (P.Fitted && Enabled(Id,I) && Build(Id,I,P.Hub,Parts[I],P.ShaftShift,P.HoseShift))
            {
                Mask|=Bit;
                Changed=true;
            }
            else Parts[I].Reset();
            Last[I]=P;
        }
        Model=Id;
        return Changed;
    }
};
}
