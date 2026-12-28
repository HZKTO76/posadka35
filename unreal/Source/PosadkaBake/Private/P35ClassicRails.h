// ВАЗ-2103/05/06/07. Положение площадки задаётся после выбора бруса.
// Иначе замена переднего бампера оставляет держатель на фартуке кузова.
#pragma once
#include "P35ClassicSedans.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::ClassicRails
{
inline void Mount(int Id,FRefinedSection& Trim,FRefinedSection& Number)
{
    using namespace ClassicSedans;
    const bool Low=Id==10;
    const double X=Id==PosadkaLineup::Troyka ? 205.6 : Id==PosadkaLineup::Klassik ? 215. : Low ? 214.5 : 214.7;
    const double Z=Id==PosadkaLineup::Troyka ? 44.5 : Id==PosadkaLineup::Klassik ? 43.5 : Low ? 35.5 : 45.36;
    const auto At=[&](double Y,double H,double D,Finish F){return Metal({X+D,Y,H},F);};
    Case(Trim,At,0.,Z,26.64,6.17,.67,-.72,-.07,Graphite,Black,1);
    for (int K:{-1,1})
    {
        // На 2105 две лапки поднимаются к нижней полке балки.
        Case(Trim,At,15.8*K,Z+(Low ? 4.6 : 0.),1.64,Low ? 4.8 : 3.31,.42,-3.7,-.61,Smoked,Nickel,1);
        Screw(Trim,At,20.1*K,Z,.18,1);
    }
    Grid(Number,16,4,[&](double U,double V)
    {
        return FVertex{{float(X),float(26.-52.*U),float(Z+5.6-11.2*V)},
                       {1,0,0},{float(U),float(V)},{255,255,255,255}};
    });
}

inline bool Fit(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=-1 && Panel!=0 && Panel!=2 && Panel!=4) return true;
    if (Parts.size()!=Storage.size()) return false;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto Mat=Parts[I].Material;
        auto& Mesh=Storage[I];
        if (Panel<=0 && Mat==18)
        {
            if (!Vintage::Remove(Mesh,[](const FVertex& V){return V.Position[0]>0.f;})) return false;
            if (Mesh.Indices.empty())
            {
                Parts.erase(Parts.begin()+I);
                Storage.erase(Storage.begin()+I);
                break;
            }
        }
        const bool Apron=Panel<=0 && Mat==17;
        const bool Cradle=Panel==4 && Mat==1;
        if (!Apron && !Cradle) continue;
        // Убираем нижнюю поперечину радиатора и штамповку под балку.
        // Пересчёт нормалей по якобиану сохраняет блики на переходах.
        for (auto& V:Mesh.Vertices)
        {
            if (V.Position[0]<158.f || V.Position[2]>70.f) continue;
            if (!Vintage::Transform(V,[&](Coachwork::V3 P)
            {
                using Coachwork::Step;
                if (Cradle)
                    P.X-=(Id==PosadkaLineup::Klassik ? 6. : 10.)*Step(158.,205.,P.X)*(1.-Step(49.,70.,P.Z));
                else
                    P.X-=5.*Step(174.,205.,P.X)*Step(24.,38.,P.Z)*(1.-Step(52.,57.,P.Z))*
                        (1.-Step(69.,75.,std::abs(P.Y)));
                return P;
            })) return false;
        }
    }
    // Нижний загиб сменной юбки у переднего колеса. Оставляем
    // зазор до щитка на полном вылете, сохраняя верхнюю линию арки.
    if (Panel==2 && (Id==PosadkaLineup::Troyka || Id==PosadkaLineup::Klassik))
        for (auto& Mesh:Storage) for (auto& V:Mesh.Vertices)
        {
            if (V.Position[0]>180.f || V.Position[2]>27.f) continue;
            if (!Vintage::Transform(V,[](Coachwork::V3 P)
            {
                P.Z+=1.3*(1.-Coachwork::Step(167.,180.,P.X))*(1.-Coachwork::Step(20.,27.,P.Z));
                return P;
            })) return false;
        }
    if (Panel==-1 || Panel==2)
    {
        std::size_t Trim=Parts.size(),Number=Parts.size();
        for (std::size_t I=0;I<Parts.size();++I)
        {
            if (Parts[I].Material==1) Trim=I;
            if (Parts[I].Material==18) Number=I;
        }
        if (Trim==Parts.size()) return false;
        if (Number==Parts.size())
        {
            Storage.emplace_back();
            Parts.emplace_back().Material=18;
        }
        Mount(Id,Storage[Trim],Storage[Number]);
    }
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
