// Ограничиваем число локальных источников независимо от количества видимых кварталов.
#pragma once
#include "PosadkaWeather.h"
#include <vector>

namespace PosadkaWeather
{
struct LightSite
{
    double X,Y,Z; // мировые сантиметры
};
struct StreetSlot
{
    int Id=-1;
    float Lumens=0;
    bool Shadow=false;
};

struct StreetPool
{
    static constexpr int Capacity=72, Shadows=6;
    std::vector<LightSite> Sites;
    std::array<StreetSlot,Capacity> Slots{};

    // Оставляем ближние источники в тех же компонентах, даже когда их порядок меняется.
    // Переносится только освободившийся дальний свет, а не вся цепочка вдоль улицы.
    void Update(double X,double Y,double Power)
    {
        if (!(Power>0.)) { Slots.fill({}); return; }
        struct Candidate { int Id, Index; double Distance; bool Shadow; };
        std::vector<Candidate> Visible;
        Visible.reserve(Capacity*2);
        for (int I=0;I<int(Sites.size());++I)
        {
            const double A=Sites[I].X-X,B=Sites[I].Y-Y,D2=A*A+B*B;
            if (D2<17000.*17000.) Visible.push_back({I,-1,std::sqrt(D2),false});
        }
        for (int I=0;I<Capacity;++I)
        {
            const auto S=Slots[I];
            if (S.Id<0) continue;
            const auto It=std::lower_bound(Visible.begin(),Visible.end(),S.Id,
                [](const auto& P,int Id){return P.Id<Id;});
            if (It!=Visible.end() && It->Id==S.Id) { It->Index=I; It->Shadow=S.Shadow; }
        }
        auto Rank=[](const Candidate& A){return A.Distance-(A.Index>=0 ? 240. : 0.);};
        std::sort(Visible.begin(),Visible.end(),[Rank](const auto& A,const auto& B)
            {return Rank(A)!=Rank(B) ? Rank(A)<Rank(B) : A.Id<B.Id;});
        // В плотном квартале начинаем гасить до границы лимита, а не в момент замены.
        const double Outer=Visible.size()>=Capacity ? std::max(300.,Rank(Visible[Capacity-1])) : 17000.;
        if (Visible.size()>Capacity) Visible.resize(Capacity);
        std::sort(Visible.begin(),Visible.end(),[](const auto& A,const auto& B)
            {return A.Distance-(A.Shadow ? 400. : 0.)<B.Distance-(B.Shadow ? 400. : 0.);});
        Slots.fill({});
        int Free=0, ShadowCount=0;
        for (const bool Retained : {true,false}) for (const auto& V : Visible)
        {
            if ((V.Index>=0)!=Retained) continue;
            if (!Retained) while (Free<Capacity && Slots[Free].Id>=0) ++Free;
            const double Fade=1.-Smooth(.72*Outer,Outer,V.Distance);
            Slots[Retained ? V.Index : Free]={V.Id,float(4650.*Power*Fade),false};
        }
        for (const auto& V : Visible)
        {
            if (ShadowCount>=Shadows) break;
            if (V.Distance>=(V.Shadow ? 4800. : 4300.)) continue;
            for (auto& Slot : Slots) if (Slot.Id==V.Id) { Slot.Shadow=true; ++ShadowCount; break; }
        }
    }
};
}
